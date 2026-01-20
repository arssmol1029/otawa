/*
 *	WCETComputation class implementation
 *
 *	This file is part of OTAWA
 *	Copyright (c) 2005-08, IRIT UPS.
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

#include <otawa/etime/features.h>
#include <otawa/hard/Processor.h>
#include <otawa/ilp/features.h>
#include <otawa/ilp.h>
#include <otawa/ipet/features.h>
#include <otawa/cfg/features.h>
#include <otawa/stats/BBStatCollector.h>
#include <otawa/stats/StatInfo.h>

#include <otawa/ipet/WCETComputation.h>

using namespace otawa::ilp;

namespace otawa { namespace ipet {

// Registration
p::declare WCETComputation::reg = p::init("otawa::ipet::WCETComputation", Version(1, 1, 1))
	.require(CONTROL_CONSTRAINTS_FEATURE)
	.require(OBJECT_FUNCTION_FEATURE)
	.require(FLOW_FACTS_CONSTRAINTS_FEATURE)
	.require(FLOW_FACTS_CONFLICT_CONSTRAINTS_FEATURE)//MDM
	.require(TASK_INFO_FEATURE)
	.provide(WCET_FEATURE)
	.provide(RESULT_FEATURE)
	.maker<WCETComputation>();


/**
 * Configuration item for WCETComputation. Default to false, if set to true,
 * the processor will output the WCET at the end of computation.
 */
p::id<bool> WCETComputation::DO_DISPLAY("otawa::ipet::WCETComputation::DO_DISPLAY", false);


// AbstractTotalTimeStat class
class AbstractTotalTimeStat: public BBStatCollector {
public:
	const static cstring id_;

	AbstractTotalTimeStat(WorkSpace *ws): BBStatCollector(ws) {
		system = SYSTEM(ws);
		ASSERT(system);
	}

	cstring id() const override { return id_; }
	cstring name() const override { return "Total Execution Time"; }
	cstring unit() const override { return "cycle"; }
	int total() override { return WCET(ws()); }
	cstring description() const override
		{ return "Represents the total number of cycles the code takes during the execution of the worst case execution path."; }
	void definitions(ListMap<cstring, string> & defs) const override {
		auto w = WCET(ws());
		defs.put("WCET", _ << w << " cycles");
		if(ws()->provides(hard::PROCESSOR_FEATURE)) {
			auto proc = hard::PROCESSOR_FEATURE.get(ws());
			if(proc != nullptr && proc->getFrequency() != 0) {
				auto t = double(w) / proc->getFrequency();
				cstring u = " s";
				static cstring units[] = { " ms", " us", " ns", "" };
				for(int i = 0; units[i] != "" && t < 1; i++) {
					u = units[i];
					t = t * 1000;
				}
				defs.put("Time", _ << t << u);
			}
		}
	}

protected:
	ilp::System *system;
};

const cstring AbstractTotalTimeStat::id_ = "ipet/total_time";


// total time statistics
class TotalTimeStat: public AbstractTotalTimeStat {
public:
	TotalTimeStat(WorkSpace *ws): AbstractTotalTimeStat(ws) {
	}

	int getStat(BasicBlock *bb) override {
		ot::time time = TIME(bb);
		if(time < 0)
			return 0;
		ilp::Var *var = VAR(bb);
		ASSERTP(var != nullptr, "no variable for " << bb);
		int cnt = int(system->valueOf(var));
		if(cnt < 0)
			return 0;
		return cnt * time;
	}

};


/**
 * Total time statistics in the frame of etime module.
 * @ingroup ipet
 */
class EdgeTotalTimeStat: public AbstractTotalTimeStat {
public:
	EdgeTotalTimeStat(WorkSpace *ws):
		AbstractTotalTimeStat(ws),
		sys(nullptr),
		LTS_TIME(p::get_id<ot::time>("otawa::etime::LTS_TIME")),
		HTS_CONFIG(p::get_id<Pair<ot::time, ilp::Var *>>("otawa::etime::HTS_CONFIG"))
	{ }

protected:

	int getStat(BasicBlock *bb) override {
		int t = 0;

		// ensure ILP system
		if(sys == nullptr) {
			sys = ipet::SYSTEM(ws());
			if(sys == nullptr)
				return 0;
		}

		// compute time
		BasicBlock::basic_preds_t ps;
		bb->basicPreds(ps);
		for(auto p: ps)
			if(p.snd->hasProp(LTS_TIME)) {

				// compute low time
				int lt = LTS_TIME(p.snd);
				int lc = sys->valueOf(ipet::VAR(p.snd));
				t += lc * lt;

				// compute high times
				for(auto c: HTS_CONFIG.all(p.snd)) {
					int ht = c.fst;
					int hc = sys->valueOf(c.snd);
					t += hc * ht;
				}
			}

		// return time
		return t;
	}

private:
	ilp::System *sys;
	p::id<ot::time>& LTS_TIME;
	p::id<Pair<ot::time, ilp::Var *>>& HTS_CONFIG;
};



/**
 * Total time statistics for @ref PIPELINE_TIME_FEATURE .
 * @ingroup ipet
 */
class TotalPipelineTimeStat: public AbstractTotalTimeStat {
public:
	TotalPipelineTimeStat(WorkSpace *ws)
		: AbstractTotalTimeStat(ws), sys(nullptr) { }

protected:

	int getStat(BasicBlock *bb) override {
		int t = 0;

		// ensure ILP system
		if(sys == nullptr) {
			sys = ipet::SYSTEM(ws());
			if(sys == nullptr)
				return 0;
		}

		// compute time
		for(auto e: bb->inEdges())
			for(auto pt: ipet::PIPELINE_TIME.all(e)) {
				auto x = sys->valueOf(pt.snd);
				t += pt.fst * x;
			}

		// return time
		return t;
	}

private:
	ilp::System *sys;
};


// total block execution count
class TotalCountStat: public BBStatCollector {
public:
	TotalCountStat(WorkSpace *ws): BBStatCollector(ws) {
		system = SYSTEM(ws);
		ASSERT(system);
	}

	cstring id() const override { return "ipet/total_count"; }
	cstring name() const override { return "Total Execution Count"; }
	cstring description() const override {
		return "Represents the number of execution of the code along the worst-case execution path.";
	}

	int getStat(BasicBlock *bb) override {
		ilp::Var *var = VAR(bb);
		ASSERTP(var != nullptr, "no variable for " << bb);
		int cnt = int(system->valueOf(var));
		if(cnt < 0)
			return 0;
		return cnt;
	}

private:
	ilp::System *system;
};


/**
 * @class WCETComputation
 * This class is used for computing the WCET from the system found in the root
 * CFG.
 *
 * @par Configuration
 * @li @ref WCETComputation::DO_DISPLAY
 *
 * @par Required Features
 * @li @ref ipet::CONTROL_CONSTRAINTS_FEATURE
 * @li @ref ipet::OBJECT_FUNCTION_FEATURE
 * @li @ref ipet::FLOW_FACTS_CONSTRAINTS_FEATURE
 *
 * @par Provided Features
 * @li @ref ipet::WCET_FEATURE
 *
 * @par Statistics
 * @li BB time
 */


/**
 * Build a new WCET computer.
 */
WCETComputation::WCETComputation(): Processor(reg), system(0), do_display(false) {
}


/**
 */
void WCETComputation::configure(const PropList& props) {
	Processor::configure(props);
	do_display = DO_DISPLAY(props);
	dump_ilp = DUMP_ILP(props);
	dump_ilp_before = DUMP_ILP_BEFORE(props);
	format = DUMP_FORMAT(props);
}


void *WCETComputation::interfaceFor(const AbstractFeature &feature) {
	if(&feature == &RESULT_FEATURE)
		return static_cast<Result *>(this);
	else
		return nullptr;
}

///
bool WCETComputation::failed() {
	return _wcet == -1;
}

///
string WCETComputation::label() {
	return "WCET";
}

t::int64 WCETComputation::result() {
	return _wcet;
}

string WCETComputation::unit() {
	return "cycles";
}


/**
 */
void WCETComputation::processWorkSpace(WorkSpace *ws) {
	ASSERT(ws);
	System *system = SYSTEM(ws);
	ASSERT(system);

	if(dump_ilp_before)
		dumpILP("ilp-system");

	if(system->solve(ws, *this)) {
		if(logFor(LOG_FILE))
			log << "\tobjective function = " << system->value() << io::endl;
		_wcet = ot::time(system->value());
		if(logFor(LOG_FILE))
			log << "\tWCET = " << _wcet << io::endl;
	}
	else
		log << "ERROR: " << system->lastErrorMessage() << io::endl;

	WCET(ws) = _wcet;
	if(do_display)
		cout << "wcet[" << otawa::ENTRY_CFG(ws)->label() << "] = " << _wcet << " cycles\n";
	if(dump_ilp)
		dumpILP("ilp-system-before");
}


/**
 */
void WCETComputation::collectStats(WorkSpace *ws) {

	// total count statsentry
	record(new TotalCountStat(ws));

	// total time stats
	for(auto stat: StatInfo::get(ws))
		if(stat->id() == AbstractTotalTimeStat::id_)
			return;
	if(ws->provides(ipet::PIPELINE_TIME_FEATURE))
		record(new TotalPipelineTimeStat(ws));
	else if(ws->provides("otawa::etime::EDGE_TIME_FEATURE"))
		record(new EdgeTotalTimeStat(ws));
	else
		record(new TotalTimeStat(ws));
}


///
void WCETComputation::dump(otawa::WorkSpace *ws, elm::io::Output & out) {
	System *system = SYSTEM(ws);
	system->dumpSolution(out);
}


/**
 * Dump the ILP system.
 * @param name	File name to save with.
 */
void WCETComputation::dumpILP(string name) {
	auto task = TASK_INFO_FEATURE.get(workspace());
	auto sys = SYSTEM(workspace());
	auto path = task->workDirectory() / (name + sys->formatExt(format));
	try {
		auto file = path.write();
		sys->dump(format, *file);
		delete file;
		info(_ << "ILP dumped to '" << path << "'");
	}
	catch(sys::SystemException& exn) {
		warn(_ << "cannot open '" << path << "': " << exn.message());
	}
}


/**
 * @class TimeStat
 * Statistics producing the execution of each basic block.
 * @ingroup ipet
 */

/** */
TimeStat::TimeStat(WorkSpace *ws): BBStatCollector(ws) { }

/** */
cstring TimeStat::id() const { return "ipet/time"; }

/** */
void TimeStat::keywords(Vector<cstring>& kws) { kws.add("time"); kws.add("block"); kws.add("cfg"); }

/** */
cstring TimeStat::name() const { return "Block Execution Time"; }

/** */
cstring TimeStat::unit() const { return "cycle"; }

/** */
int TimeStat::getStat(BasicBlock *bb) { return TIME(bb); }


/**
 * This feature ensures that the WCET has been computed using IPET approach.
 *
 * @par Properties
 * @li @ref otawa::ipet::WCET (FrameWork)
 */
p::feature WCET_FEATURE("otawa::ipet::WCET_FEATURE", new Maker<WCETComputation>());

/**
 * Enable dumping the ILP system before resolution to a file name ENTRY-before.EXT.
 * Feature: @ref ipet::WCET_FEATURE
 * @ingroup ipet
 */
p::id<bool> DUMP_ILP_BEFORE("otawa::ipet::DUMP_ILP_BEFORE");


/**
 * Enable dumping the ILP system after resolution to a file name ENTRY.EXT.
 * Feature: @ref ipet::WCET_FEATURE
 * @ingroup ipet
 */
p::id<bool> DUMP_ILP("otawa::ipet::DUMP_ILP");



/**
 * Select dump format for ILP system for options @ref DUMP_ILP and
 * @ref DUMP_FILE_BEFORE.
 * Feature: @ref ipet::WCET_FEATURE
 * @ingroup ipet
 */
p::id<ilp::format_t> DUMP_FORMAT("otawa::ipet::DUMP_FORMAT", ilp::DEFAULT);

} } // otawa::ipet
