/*
 *	$Id$
 *	HiGHS-backed ILP plugin implementation
 *
 *	This file is part of OTAWA
 *	Copyright (c) 2007, IRIT UPS.
 *
 *	OTAWA is free software; you can redistribute it and/or modify
 *	it under the terms of the GNU General Public License as published by
 *	the Free Software Foundation; either version 2 of the License, or
 *	(at your option) any later version.
 *
 *	OTAWA is distributed in the hope that it will be useful,
 *	but WITHOUT ANY WARRANTY; without even the implied warranty of
 *	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *	GNU General Public License for more details.
 *
 *	You should have received a copy of the GNU General Public License
 *	along with OTAWA; if not, write to the Free Software
 *	Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
 */

#include <elm/assert.h>
#include <elm/data/HashMap.h>
#include <elm/data/Vector.h>
#include <elm/io.h>

#include <otawa/ilp.h>
#include <otawa/ilp/ILPPlugin.h>
#include <otawa/prog/Manager.h>
#include <otawa/prog/WorkSpace.h>

#include <elm/io/FileOutput.h>

#include <math.h>

#include <cerrno>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#if defined(__unix) || defined(__APPLE__)
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <stdlib.h>
#endif

using namespace elm;

namespace elm
{
	template <>
	class HashKey<otawa::ilp::Var *>
	{
	public:
		unsigned long computeHash(otawa::ilp::Var *v) const
		{
			return t::intptr(v);
		}
		bool isEqual(otawa::ilp::Var *key1, otawa::ilp::Var *key2) const
		{
			return key1 == key2;
		}
	};
} // elm

namespace otawa
{
	namespace highs
	{

		class Constraint;
		class System;
		class Var;

		class Constraint : public ilp::Constraint
		{
			friend class System;

		public:
			inline Constraint(System *sys, comparator_t comp, double constant);
			inline Constraint(System *sys, const string &label, comparator_t comp, double constant);
			~Constraint(void) { reset(); }

			inline double constant(void) const;
			virtual const string &label(void) const { return _label; }
			void fillRow(double *row);
			void resetRow(double *row);
			void dump(elm::io::Output &out);

			double coefficient(ilp::Var *var = 0) const override;
			comparator_t comparator(void) const override;
			void add(double coef, ilp::Var *var = 0) override;
			void sub(double coef, ilp::Var *var = 0) override;
			dyndata::AbstractIter<ilp::Constraint::Term> *terms(void);
			void setComparator(comparator_t comp) override { cmp = comp; }
			void setLabel(const string &label) override { _label = label; }
			void reset(void) override;

		private:
			class Factor
			{
			public:
				virtual ~Factor(void);
				inline Factor(double coefficient, Var *variable, Factor *next, ilp::Var *_ilpvar);
				inline Var *variable(void) const;
				virtual ilp::Var *getVar(void) const;
				inline double coefficient(void) const;
				inline Factor *next(void) const;
				inline void add(double value);
				inline Factor &operator+=(double value);
				inline Factor &operator-=(double value);

			private:
				Factor *nxt;
				Var *var;
				ilp::Var *ilpvar;
				double coef;
			};

			Factor *getFacts();
			class TermIterInst : public dyndata::AbstractIter<ilp::Constraint::Term>
			{
			public:
				TermIterInst(Constraint *_cons) : cur(_cons->getFacts()) {}
				bool ended(void) const override { return (!cur); }
				ilp::Constraint::Term item(void) const override { return Term(cur->getVar(), cur->coefficient()); }
				void next(void) override { cur = cur->next(); }

			private:
				Factor *cur;
			};

			System *sys;
			Factor *facts;
			double cst;
			comparator_t cmp;
			string _label;
		};

		class Var
		{
		public:
			inline Var(ilp::Var *variable, int column) : var(variable), col(column), val(0) {}
			inline ilp::Var *variable(void) const { return var; }
			inline int column(void) const { return col; }
			inline double value(void) const { return val; }
			inline void setValue(double value) { val = value; }

			string makeVarName(void) const
			{
				return _ << "x" << col;
			}

		private:
			ilp::Var *var;
			int col;
			double val;
		};

		static std::string quote_arg(const std::string &x)
		{
			// Quote a shell argument.
			std::string r;
			r.reserve(x.size() + 2);
			r.push_back('\'');
			for (char c : x)
			{
				if (c == '\'')
					r += "'\\\\''";
				else
					r.push_back(c);
			}
			r.push_back('\'');
			return r;
		}

		static std::string slurp_last_lines(const std::string &path, int max_lines = 50)
		{
			FILE *f = std::fopen(path.c_str(), "r");
			if (!f)
				return std::string();
			std::vector<std::string> lines;
			lines.reserve((size_t)max_lines);
			char buf[4096];
			while (std::fgets(buf, (int)sizeof(buf), f))
			{
				std::string s(buf);
				while (!s.empty() && (s.back() == '\n' || s.back() == '\r'))
					s.pop_back();
				lines.push_back(s);
				if ((int)lines.size() > max_lines)
					lines.erase(lines.begin());
			}
			std::fclose(f);
			std::string out;
			for (const auto &l : lines)
				out += l + "\n";
			return out;
		}

		class System : public ilp::System
		{
		public:
			System(ilp::ILPPlugin *plugin, bool max = true);

			~System(void)
			{
				delete ofun;
				for (auto c : conss)
					delete c;
			}

			Var *findVar(ilp::Var *var);
			Var *getVar(ilp::Var *var);

			ilp::Constraint *newConstraint(ilp::Constraint::comparator_t comp, double constant = 0) override;
			ilp::Constraint *newConstraint(const string &label, ilp::Constraint::comparator_t comp, double constant = 0) override;
			bool solve(WorkSpace *ws) override { return solve(ws, Monitor::null); }
			void addObjectFunction(double coef, ilp::Var *var = 0) override;
			double valueOf(ilp::Var *var) override;
			double value(void) override;
			int countVars(void) override;
			int countConstraints(void) override;
			void exportLP(io::Output &out = elm::cout) override;
			void dumpSolution(io::Output &out = elm::cout) override;
			dyndata::AbstractIter<ilp::Constraint *> *constraints(void);
			dyndata::AbstractIter<ilp::Constraint::Term> *objTerms(void);

			void resetObjectFunction(void) override
			{
				ofun->reset();
			}

			void remove(ilp::Constraint *c) override
			{
				conss.remove(static_cast<Constraint *>(c));
				delete c;
			}

			class LocalVar : public ilp::Var
			{
			public:
				inline LocalVar(Var::type_t type, const string &name) : ilp::Var(name, type) {}
			};

			virtual ilp::Var *newVar(const string &name) { return newVar(ilp::Var::INT, name); }
			virtual ilp::Var *newVar(ilp::Var::type_t type, const string &name) { return new LocalVar(type, name); }

			void writeSolverLP(io::Output &out)
			{
				out << "\\* ILP problem for HiGHS *\\" << io::endl;
				out << (ofun->comparator() >= 0 ? "Maximize" : "Minimize") << io::endl;
				out << " obj:";
				bool any = true;
				for (ilp::Constraint::TermIterator t(ofun); t(); t++)
				{
					double coef = (*t).snd;
					if (coef == 0)
						continue;
					Var *var = getVar((*t).fst);
					out << " " << (coef >= 0 ? "+" : "-") << " " << fabs(coef) << " " << var->makeVarName();
					any = false;
				}
				if (any)
					out << " 0";
				out << io::endl
					<< io::endl;

				out << "Subject To" << io::endl;
				int cidx = 0;
				for (auto cons : conss)
				{
					out << " c" << cidx++ << ":";
					bool any = false;
					for (ilp::Constraint::TermIterator t(cons); t(); t++)
					{
						double coef = (*t).snd;
						if (coef == 0)
							continue;
						Var *var = getVar((*t).fst);
						out << " " << (coef >= 0 ? "+" : "-") << " " << fabs(coef) << " " << var->makeVarName();
						any = true;
					}
					if (!any)
						out << " 0";

					Constraint::comparator_t comp = cons->comparator();
					double rhs = cons->constant();
					const char *op = "=";
					switch (comp)
					{
					case Constraint::LT:
						op = "<=";
						rhs -= 1;
						break;
					case Constraint::LE:
						op = "<=";
						break;
					case Constraint::EQ:
						op = "=";
						break;
					case Constraint::GE:
						op = ">=";
						break;
					case Constraint::GT:
						op = ">=";
						rhs += 1;
						break;
					default:
						break;
					}
					out << " " << op << " " << rhs << io::endl;
				}
				out << io::endl;

				out << "Bounds" << io::endl;
				for (auto v : vars)
					out << " 0 <= " << v->makeVarName() << io::endl;
				out << io::endl;

				bool has_gen = false, has_bin = false;
				for (auto v : vars)
				{
					if (v->variable()->type() == ilp::Var::INT)
						has_gen = true;
					else if (v->variable()->type() == ilp::Var::BIN)
						has_bin = true;
				}

				if (has_gen)
				{
					out << "General" << io::endl;
					for (auto v : vars)
						if (v->variable()->type() == ilp::Var::INT)
							out << " " << v->makeVarName() << io::endl;
					out << io::endl;
				}

				if (has_bin)
				{
					out << "Binary" << io::endl;
					for (auto v : vars)
						if (v->variable()->type() == ilp::Var::BIN)
							out << " " << v->makeVarName() << io::endl;
					out << io::endl;
				}

				out << "End" << io::endl;
			}

			virtual bool solve(WorkSpace *ws, otawa::Monitor &mon)
			{
				last_error = "";

				std::string workdir;
				if (::mkdir("./highs", 0755) != 0 && errno != EEXIST)
				{
					last_error = _ << "cannot create ./highs: errno=" << errno;
					return false;
				}
				char tmpl[] = "./highs/otawa_highsXXXXXX";
				char *d = ::mkdtemp(tmpl);
				if (!d)
				{
					last_error = _ << "cannot create temp dir: errno=" << errno;
					return false;
				}
				workdir = d;

				const std::string lp_path = workdir + "/problem.lp";
				const std::string options_path = workdir + "/highs.options";
				const std::string sol_path = workdir + "/solution.sol";
				const std::string log_path = workdir + "/highs.log";

				// Request a raw HiGHS solution file.
				{
					io::FileOutput fos(options_path.c_str());
					io::Output out(fos);
					out << "write_solution_to_file = true" << io::endl;
					out << "solution_file = " << sol_path.c_str() << io::endl;
					out << "write_solution_style = 0" << io::endl;
				}

				{
					io::FileOutput fos(lp_path.c_str());
					io::Output out(fos);
					writeSolverLP(out);
				}

				const std::string cmd =
					"highs --model_file " + quote_arg(lp_path) +
					" --options_file " + quote_arg(options_path) +
					" > " + quote_arg(log_path) + " 2>&1";


				int rc = std::system(cmd.c_str());

				if (ws && ws->isCancelled())
				{
					last_error = "cancelled";
					return false;
				}

				HashMap<string, Var *> name2var;
				for (auto var : vars)
				{
					name2var.put(var->makeVarName(), var);
					var->setValue(0);
				}

				FILE *sf = std::fopen(sol_path.c_str(), "r");
				if (!sf)
				{
					std::string tail = slurp_last_lines(log_path, 40);
					last_error = _ << "HiGHS did not produce solution file: " << sol_path.c_str() << "\n"
								   << tail.c_str();
					return false;
				}

				double obj = 0;
				bool have_obj = false;
				int parsed_vars = 0;
				char line[8192];
				while (std::fgets(line, (int)sizeof(line), sf))
				{
					char *p = std::strstr(line, "objective value:");
					if (!p)
						p = std::strstr(line, "Objective value:");
					if (p)
					{
						p = std::strchr(p, ':');
						if (!p)
							continue;
						p++;
						char *end = nullptr;
						double v = std::strtod(p, &end);
						if (end && end != p)
						{
							obj = v;
							have_obj = true;
						}
						continue;
					}

					const char *s = line;
					while (*s == ' ' || *s == '\t')
						s++;
					if (std::strncmp(s, "Objective", 9) == 0 || std::strncmp(s, "objective", 9) == 0)
					{
						const char *p = s + 9;
						while (*p && !((*p >= '0' && *p <= '9') || *p == '-' || *p == '+' || *p == '.'))
							p++;
						char *end = nullptr;
						double objective = std::strtod(p, &end);
						if (end && end != p)
						{
							obj = objective;
							have_obj = true;
						}
						continue;
					}
					if (*s == 0 || *s == '\n' || *s == '\r' || *s == '[' || *s == '#')
						continue;
					char name[256];
					double v = 0;
					if (std::sscanf(s, "%255s %lf", name, &v) != 2)
						continue;
					Var *pv = name2var.get(string(name), (Var *)0);
					if (pv)
					{
						pv->setValue(v);
						parsed_vars++;
					}
				}
				std::fclose(sf);

				if (!have_obj && parsed_vars == 0 && cols > 0)
				{
					std::string tail = slurp_last_lines(log_path, 40);
					last_error = _ << "cannot parse HiGHS solution: " << sol_path.c_str() << "\n"
								   << tail.c_str();
					return false;
				}

				obj = 0;
				for (ilp::Constraint::TermIterator t(ofun); t(); t++)
				{
					Var *var = getVar((*t).fst);
					obj += (*t).snd * var->value();
				}
				val = rint(obj);

				if (rc != 0 && !have_obj)
				{
					std::string tail = slurp_last_lines(log_path, 40);
					last_error = _ << "HiGHS exited with status " << rc << "\n"
								   << tail.c_str();
					return false;
				}

				return true;
			}

			virtual string lastErrorMessage(void)
			{
				return last_error;
			}

			virtual ilp::ILPPlugin *plugin(void)
			{
				return _plugin;
			}

		private:
			friend class Constraint;

			const List<Constraint *> &getConss(void) const { return conss; }
			void removeConstraint(Constraint *cons);

			class ConstIterInst : public dyndata::AbstractIter<ilp::Constraint *>
			{
			public:
				ConstIterInst(System *_sys) : cur(_sys->getConss()) {}
				bool ended(void) const { return cur.ended(); }
				ilp::Constraint *item(void) const { return *cur; }
				void next(void) { cur.next(); }

			private:
				List<Constraint *>::Iter cur;
			};

			typedef HashMap<ilp::Var *, Var *> var_map_t;
			var_map_t vars;
			List<Constraint *> conss;
			Constraint *ofun;
			int cols, rows;
			double val;
			string last_error;
			ilp::ILPPlugin *_plugin;
		};

		ilp::Var *Constraint::Factor::getVar(void) const
		{
			return ilpvar;
		}

		Constraint::Factor::~Factor(void)
		{
		}

		inline Constraint::Factor::Factor(double coefficient, Var *variable,
										  Factor *next, ilp::Var *_ilpvar) : nxt(next), var(variable), ilpvar(_ilpvar), coef(coefficient)
		{
		}

		inline Var *Constraint::Factor::variable(void) const
		{
			return var;
		}

		inline double Constraint::Factor::coefficient(void) const
		{
			return coef;
		}

		inline void Constraint::Factor::add(double value)
		{
			coef += value;
		}

		inline Constraint::Factor &Constraint::Factor::operator+=(double value)
		{
			add(value);
			return *this;
		}

		inline Constraint::Factor &Constraint::Factor::operator-=(double value)
		{
			add(-value);
			return *this;
		}

		inline Constraint::Constraint(System *system, ilp::Constraint::comparator_t comp,
									  double constant) : sys(system), facts(0), cst(constant), cmp(comp)
		{
			ASSERT(sys);
		}

		inline Constraint::Constraint(
			System *system,
			const string &label,
			ilp::Constraint::comparator_t comp,
			double constant)
			: sys(system),
			  facts(0),
			  cst(constant),
			  cmp(comp),
			  _label(label)
		{
			ASSERT(sys);
		}

		inline Constraint::Factor *Constraint::getFacts(void)
		{
			return facts;
		}

		inline double Constraint::constant(void) const
		{
			return cst;
		}

		inline Constraint::Factor *Constraint::Factor::next(void) const
		{
			return nxt;
		}

		dyndata::AbstractIter<ilp::Constraint::Term> *Constraint::terms(void)
		{
			return (new TermIterInst(this));
		}

		double Constraint::coefficient(ilp::Var *var) const
		{
			ASSERT(var);
			Var *lvar = sys->getVar(var);
			ASSERT(lvar);
			for (Factor *fact = facts; fact; fact = fact->next())
				if (fact->variable() == lvar)
					return fact->coefficient();
			ASSERT(false);
			return 0;
		}

		Constraint::comparator_t Constraint::comparator(void) const
		{
			return cmp;
		}

		void Constraint::add(double coef, ilp::Var *var)
		{
			if (var == 0)
				cst -= coef;
			else
			{
				Var *lvar = sys->getVar(var);
				ASSERT(lvar);
				for (Factor *fact = facts; fact; fact = fact->next())
					if (fact->variable() == lvar)
					{
						fact->add(coef);
						return;
					}
				facts = new Factor(coef, lvar, facts, var);
			}
		}

		void Constraint::fillRow(double *row)
		{
			ASSERT(row);
			for (Factor *fact = facts; fact; fact = fact->next())
				row[fact->variable()->column()] = fact->coefficient();
		}

		void Constraint::resetRow(double *row)
		{
			ASSERT(row);
			for (Factor *fact = facts; fact; fact = fact->next())
				row[fact->variable()->column()] = 0;
		}

		void Constraint::sub(double coef, ilp::Var *var)
		{
			add(-coef, var);
		}

		void Constraint::dump(elm::io::Output &out)
		{
			bool first = true;
			for (Factor *fact = facts; fact; fact = fact->next())
			{
				if (first)
					first = false;
				else
					out << " + ";
				out << (int)fact->coefficient() << " ";
				if (fact->variable()->variable()->name())
					out << fact->variable()->variable()->name();
				else
					out << "_" << fact->variable()->column();
			}
		}

		void Constraint::reset(void)
		{
			cst = 0;
			Factor *fact = facts;
			while (fact)
			{
				Factor *next = fact->next();
				delete fact;
				fact = next;
			}
			facts = nullptr;
		}

		System::System(ilp::ILPPlugin *plugin, bool max) : cols(0), rows(0), val(0), _plugin(plugin)
		{
			ofun = new Constraint(this, max ? Constraint::GT : Constraint::LT, 0);
		}

		Var *System::findVar(ilp::Var *var)
		{
			ASSERT(var);
			return vars.get(var, 0);
		}

		Var *System::getVar(ilp::Var *var)
		{
			Var *lvar = findVar(var);
			if (lvar == 0)
			{
				lvar = new Var(var, ++cols);
				vars.put(var, lvar);
			}
			return lvar;
		}

		dyndata::AbstractIter<ilp::Constraint *> *System::constraints(void)
		{
			return (new ConstIterInst(this));
		}

		dyndata::AbstractIter<ilp::Constraint::Term> *System::objTerms(void)
		{
			return (new Constraint::TermIterInst(ofun));
		}

		void System::removeConstraint(Constraint *cons)
		{
			conss.remove(cons);
		}

		ilp::Constraint *System::newConstraint(ilp::Constraint::comparator_t comp,
											   double constant)
		{
			Constraint *c = new Constraint(this, comp, constant);
			conss.add(c);
			rows++;
			return c;
		}

		ilp::Constraint *System::newConstraint(
			const string &label,
			ilp::Constraint::comparator_t comp,
			double constant)
		{
			Constraint *c = new Constraint(this, label, comp, constant);
			conss.add(c);
			rows++;
			return c;
		}

		void System::addObjectFunction(double coef, ilp::Var *var)
		{
			ofun->add(coef, var);
		}

		double System::valueOf(ilp::Var *var)
		{
			ASSERT(var);
			Var *lvar = getVar(var);
			ASSERT(lvar);
			return lvar->value();
		}

		double System::value(void)
		{
			return val;
		}

		int System::countVars(void)
		{
			return cols;
		}

		int System::countConstraints(void)
		{
			return rows;
		}

		void System::exportLP(io::Output &out)
		{
			static CString texts[] = {"<", "<=", "=", ">=", ">"};
			out << "/* IPET system */\n";

			if (ofun->comparator() >= 0)
				out << "max: ";
			else
				out << "min: ";
			ofun->dump(out);
			out << ";\n";

			for (auto cons : conss)
			{
				cons->dump(out);
				out << " " << texts[cons->comparator() + 2]
					<< " " << (int)cons->constant() << ";";
				const string &label = cons->label();
				if (label)
					out << "\t/* " << label << "*/";
				out << io::endl;
			}

			for (auto var : vars)
				out << "int " << var->makeVarName() << ";\n";
		}

		void System::dumpSolution(io::Output &out)
		{
			out << "/* IPET solution */\n";
			for (auto var : vars)
				out << var->makeVarName() << " = "
					<< (int)var->value() << io::endl;
		}

		class Plugin : public ilp::ILPPlugin
		{
		public:
			Plugin(void) : ILPPlugin(make("highs", OTAWA_ILP_VERSION)
										 .version(Version(1, 1, 0))
										 .description("ILP plugin based on HiGHS")
										 .license(Manager::copyright)) {}

			System *newSystem(bool max) override { return new System(this, max); }
		};

	}
} // otawa::highs

otawa::highs::Plugin highs_plugin;
ELM_PLUGIN(highs_plugin, OTAWA_ILP_HOOK);
