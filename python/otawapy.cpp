/*
 *	Python interface
 *
 *	This file is part of OTAWA
 *	Copyright (c) 2025, IRIT UPS.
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

// https://docs.python.org/3/extending/extending.html

#include <elm/types.h>
#include <otawa/otawa.h>
#include <otawa/proc/DynFeature.h>
#include <otawa/prop/DynIdentifier.h>
#include <otawa/cfg/features.h>
#include <otawa/cfg/Loop.h>
#include <otawa/prog/Inst.h>
#include <otawa/sem.h>
using namespace otawa;
using namespace elm;

#define PY_SSIZE_T_CLEAN
#include <Python.h>


static PyObject *Error;

#define MAKE_PTR(t, p)		PyLong_FromUnsignedLongLong(reinterpret_cast<unsigned long long>(static_cast<t *>(p)))
#define PTR(t, h)			reinterpret_cast<t *>(PyLong_AsUnsignedLong(h))
#define MAKE_PROPS(t, p)	MAKE_PTR(otawa::PropList, p)
#define PROPS(t, h)			static_cast<t *>(PTR(otawa::PropList, (h)))


/****** PropList Management *****/

static PyObject *
new_prop_list(PyObject *self, PyObject *args) {
	auto props = new PropList();
	return MAKE_PTR(otawa::PropList, props);
}


static PyObject *
get_bool_prop(PyObject *self, PyObject *args) {
	PyObject *props_;
	PyObject *id_;
	if(!PyArg_ParseTuple(args, "OO", &props_, &id_))
		return NULL;
	auto props = PTR(otawa::PropList, props_);
	auto id = static_cast<p::id<bool> *>(PROPS(AbstractIdentifier, id_));
	if((*id)(props))
		Py_RETURN_TRUE;
	else
		Py_RETURN_FALSE;
}


static PyObject *
set_bool_prop(PyObject *self, PyObject *args) {
	PyObject *props_;
	PyObject *id_;
	int val;
	if(!PyArg_ParseTuple(args, "OOp", &props_, &id_, &val))
		return NULL;
	auto props = PTR(otawa::PropList, props_);
	auto id = static_cast<p::id<bool> *>(PROPS(AbstractIdentifier, id_));
	(*id)(props) = val;
	Py_RETURN_NONE;
}



/***** CFGCollection ******/

static PyObject *
get_cfg_collection(PyObject *self, PyObject *args) {
	PyObject *ws_;
	if(!PyArg_ParseTuple(args, "O", &ws_))
		return NULL;
	auto ws = PROPS(otawa::WorkSpace, ws_);
	auto cfgs = COLLECTED_CFG_FEATURE.get(ws);
	return MAKE_PTR(otawa::CFGCollection, const_cast<CFGCollection *>(cfgs));
}

static PyObject *
get_cfgs(PyObject *self, PyObject *args) {
	PyObject *coll_;
	if(!PyArg_ParseTuple(args, "O", &coll_))
		return NULL;
	auto coll = PTR(otawa::CFGCollection, coll_);

	PyObject *list = PyList_New(coll->count());
	int i = 0;
	for(auto g: *coll) {
		PyList_SetItem(list, i, MAKE_PROPS(otawa::CFG, g));
		cerr << "DEBUG: ptr = " << (void *)g << io::endl;
		i++;
	}
	return list;
}


/****** CFG ******/

static PyObject *
get_cfg(PyObject *self, PyObject *args) {
	static string buf;
	PyObject *cfg_;
	if(!PyArg_ParseTuple(args, "O", &cfg_))
		return NULL;
	auto g = PROPS(otawa::CFG, cfg_);

	// build block list
	PyObject *blocks = PyList_New(g->count());
	unsigned edge_count = 0;
	int i = 0;
	for(auto v: *g) {
		PyList_SetItem(blocks, i, MAKE_PROPS(otawa::Block, v));
		i++;
		edge_count += v->countOuts();
	}

	// return result
	buf = g->label();
	return Py_BuildValue(
				"(iskiiO)",
				g->index(),
				buf.asNullTerminated(),
				g->address().offset(),
				g->entry()->index(),
				g->exit()->index(),
				blocks
			);
}


/****** Block ******/

static PyObject *
get_block(PyObject *self, PyObject *args) {
	PyObject *block_;
	if(!PyArg_ParseTuple(args, "O", &block_))
		return NULL;
	auto block = PROPS(otawa::Block, block_);

	PyObject *ins = PyList_New(block->countIns());
	int i = 0;
	for(auto e: block->inEdges()) {
		PyList_SetItem(ins, i, MAKE_PROPS(Edge, e));
		i++;
	}

	PyObject *outs = PyList_New(block->countOuts());
	i = 0;
	for(auto e: block->outEdges()) {
		PyList_SetItem(outs, i, MAKE_PROPS(Edge, e));
		i++;
	}

	return Py_BuildValue("ikiiOO",
				block->index(),
				block->address().offset(),
				block->type(),
				block->id(),
				ins,
				outs
			);
}

static PyObject *
get_block_insts(PyObject *self, PyObject *args) {
	PyObject *block_;
	if(!PyArg_ParseTuple(args, "O", &block_))
		return NULL;
	auto block = PROPS(otawa::BasicBlock, block_);

	PyObject *insts = PyList_New(block->count());
	int i = 0;
	for(auto inst: *block) {
		PyList_SetItem(insts, i, MAKE_PROPS(otawa::Inst, inst));
		i++;
	}
	return insts;
}

static PyObject *
get_block_callee(PyObject *self, PyObject *args) {
	PyObject *block_;
	if(!PyArg_ParseTuple(args, "O", &block_))
		return NULL;
	auto block = PROPS(otawa::SynthBlock, block_);

	auto num = block->callee()->index() ? block->callee() != nullptr : -1;
	return Py_BuildValue("i", num);
}


/****** Edge ******/

static PyObject *
get_edge(PyObject *self, PyObject *args) {
	PyObject *edge_;
	if(!PyArg_ParseTuple(args, "O", &edge_))
		return NULL;
	auto edge = PROPS(otawa::Edge, edge_);

	return Py_BuildValue("iOO",
				edge->flags(),
				MAKE_PROPS(Block, edge->source()),
				MAKE_PROPS(Block, edge->sink()));
}


/****** Inst ******/

static PyObject *
get_inst(PyObject *self, PyObject *args) {
	PyObject *inst_;
	if(!PyArg_ParseTuple(args, "O", &inst_))
		return NULL;
	auto inst = PROPS(otawa::Inst, inst_);
	return Py_BuildValue(
				"kii",
				inst->address().offset(),
				inst->size(),
				inst->kind()
			);
}

static PyObject *
disasm(PyObject *self, PyObject *args) {
	static string buf;
	PyObject *inst_;
	if(!PyArg_ParseTuple(args, "O", &inst_))
		return NULL;
	auto inst = PROPS(otawa::Inst, inst_);
	buf = _ << inst;
	return Py_BuildValue("s", buf.asNullTerminated());
}

static PyObject *
sem_insts(PyObject *self, PyObject *args) {
	static sem::Block block;
	PyObject *inst_;
	if(!PyArg_ParseTuple(args, "O", &inst_))
		return NULL;
	auto inst = PROPS(otawa::Inst, inst_);
	block.clear();
	inst->semInsts(block);
	PyObject *insts = PyList_New(block.count());
	for(int i = 0; i < block.count(); i++)
		PyList_SetItem(insts, i,
			Py_BuildValue("(iiii)", block[i].op, block[i].d(), block[i].a(), block[i].b()));
	return insts;
}


/****** Loop ******/

static PyObject *
loop_of(PyObject *self, PyObject *args) {
	PyObject *block_;
	if(!PyArg_ParseTuple(args, "O", &block_))
		return NULL;
	auto  block = PROPS(Block, block_);
	return MAKE_PROPS(Loop, Loop::of(block));
}


/****** Register *****/



/****** Platform ******/

static PyObject *
reg_count(PyObject *self, PyObject *args) {
	PyObject *pf_;
	if(!PyArg_ParseTuple(args, "O", &pf_))
		return NULL;
	auto pf = PTR(otawa::hard::Platform, pf_);
	return PyLong_FromLong(pf->regCount());
}


static PyObject *
get_SP(PyObject *self, PyObject *args) {
	PyObject *pf_;
	if(!PyArg_ParseTuple(args, "O", &pf_))
		return NULL;
	auto pf = PTR(otawa::hard::Platform, pf_);
	return MAKE_PTR(const otawa::hard::Register, pf->getSP());
}

/***** Proccess ******/

static PyObject *
get_platform_process(PyObject *self, PyObject *args) {
	PyObject *proc_;
	if(!PyArg_ParseTuple(args, "O", &proc_))
		return NULL;
	auto proc = PROPS(otawa::Process, proc_);
	return MAKE_PTR(otawa::hard::Platform, proc->platform());
}


/***** WorkSpace ******/

static PyObject *
load(PyObject *self, PyObject *args) {
	const char *path;
	PyObject *props_;
	if(!PyArg_ParseTuple(args, "sO", &path, &props_))
		return NULL;
	try {
		auto props = *PTR(otawa::PropList, props_);
		auto ws = MANAGER.load(path, props);
		return MAKE_PROPS(otawa::WorkSpace, ws);
	}
	catch(elm::Exception& e) {
		PyErr_SetString(Error, e.message().asNullTerminated());
		return NULL;
	}
}

static PyObject *
require(PyObject *self, PyObject *args) {
	PyObject *ws_;
	PyObject *feat_;
	if(!PyArg_ParseTuple(args, "OO", &ws_, &feat_))
		return NULL;
	try {
		auto ws = PROPS(otawa::WorkSpace, ws_);
		auto feature = PROPS(otawa::AbstractFeature, feat_);
		ws->require(*feature);
		Py_RETURN_NONE;
	}
	catch(elm::Exception& e) {
		PyErr_SetString(Error, e.message().asNullTerminated());
		return NULL;
	}
}


static PyObject *
get_process_workspace(PyObject *self, PyObject *args) {
	PyObject *ws_;
	if(!PyArg_ParseTuple(args, "O", &ws_))
		return NULL;
	WorkSpace *ws = PROPS(otawa::WorkSpace, ws_);
	Process *proc = ws->process();
	return MAKE_PROPS(otawa::Process, proc);
}


static PyObject *
provides(PyObject *self, PyObject *args) {
	PyObject *ws_;
	const char *name;
	if(!PyArg_ParseTuple(args, "Os", &ws_, &name))
		return NULL;
	auto ws = PROPS(otawa::WorkSpace, ws_);
	DynFeature feature(name);
	auto res = ws->provides(feature);
	if(res)
		Py_RETURN_TRUE;
	else
		Py_RETURN_FALSE;
}

static PyObject *
find_feature(PyObject *self, PyObject *args) {
	const char *name;
	if(!PyArg_ParseTuple(args, "s", &name))
		return NULL;
	auto feature = AbstractIdentifier::find(name);
	if(feature == nullptr) {
		DynFeature dyn(name);
		feature = dyn;
	}
	if(feature != nullptr)
		return MAKE_PROPS(otawa::AbstractFeature, feature);
	else {
		static string msg;
		msg = _ << "no feature " << name ;
		PyErr_SetString(Error, msg.asNullTerminated());
		return NULL;
	}
}

static PyObject *
find_id(PyObject *self, PyObject *args) {
	const char *name;
	if(!PyArg_ParseTuple(args, "s", &name))
		return NULL;
	auto id = AbstractIdentifier::find(name);
	if(id == nullptr) {
		DynIdentifier<bool> dyn(name);
		id = &*dyn;
	}
	if(id != nullptr)
		return MAKE_PROPS(otawa::AbstractIdentifier, id);
	else {
		static string msg;
		msg = _ << "no identifier " << name ;
		PyErr_SetString(Error, msg.asNullTerminated());
		return NULL;
	}
}


/****** Register ******/

static PyObject *
get_reg_id(PyObject *self, PyObject *args) {
	PyObject *reg_;
	if(!PyArg_ParseTuple(args, "O", &reg_))
		return NULL;
	auto reg = PTR(const otawa::hard::Register, reg_);
	return PyLong_FromLong(reg->id());
}


/****** Module description ******/

#define FUN(f, h) { #f, f, METH_VARARGS, h }

static PyMethodDef OtawaMethods[] = {

	// properties
	FUN(new_prop_list, "(no arg) Create a PropList."),
	FUN(get_bool_prop, "(props, id) Get a boolean property"),
	FUN(set_bool_prop, "(props, id, bool) Set a boolean property"),

	// CFGCollection
	FUN(get_cfg_collection, "(ws) Get the CFG collection"),
	FUN(get_cfgs, "(cfg collection) Get the list of CFGs"),

	// Block
	FUN(get_block, "(block) get description of a block: (index, address, type)"),
	FUN(get_block_insts, "(block) get the list of instructions"),
	FUN(get_block_callee, "(block) get the callee index (or -1 if no callee)"),

	// Edge
	FUN(get_edge, "(edge) get edge information (flags, source, sink)"),

	// Inst
	FUN(get_inst, "(inst) get instruction description (address, size, kind)"),
	FUN(disasm, "(inst) get the disassembly of the instruction"),
	FUN(sem_insts, "(int) get list of semantic instructions [(op, d, a, b)]"),

	// Loop
	FUN(loop_of, "(block) Get the loop containing the block"),

	// CFG
	FUN(get_cfg, "(CFG) Get the description of CFG (index, label, address, entry index, exit index, blocks)"),

	// Platform
	FUN(reg_count, "(platform) get count of registers"),
	FUN(get_SP, "(pletform) get SP register"),

	// Register
	FUN(get_reg_id, "(register) get unique identifier of register"),

	// Process
	FUN(get_platform_process, "(process) get the platform"),

	// workspace
	FUN(require, "(ws, feature name) Require a feature."),
	FUN(provides, "(ws, feature) Test if a feature is provided."),
	FUN(get_process_workspace, "(ws) get the process"),

	// top-level
	FUN(load, "(path, props) Load a binary with props as configuration"),
	FUN(find_feature, "(name) Find a feature"),
	FUN(find_id, "(name) Find an identifier"),

	{ NULL, NULL, 0, NULL }
};

static struct PyModuleDef OtawaModule = {
	PyModuleDef_HEAD_INIT,
	"otawapy",
	"OTAWA interface to Python",
	-1,
	OtawaMethods
};

PyMODINIT_FUNC PyInit_otawapy() {
	auto module = PyModule_Create(&OtawaModule);
	if(module == NULL)
		return NULL;

	Error = PyErr_NewException("otawapy.error", NULL, NULL);
	if(PyModule_AddObjectRef(module, "error", Error) < 0) {
		Py_CLEAR(Error);
		Py_DECREF(module);
		return NULL;
	}

	return module;
}
