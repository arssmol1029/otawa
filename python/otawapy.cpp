
// https://docs.python.org/3/extending/extending.html

#include <elm/types.h>
#include <otawa/otawa.h>
#include <otawa/proc/DynFeature.h>
#include <otawa/cfg/features.h>
#include <otawa/prog/Inst.h>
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
set_bool_prop(PyObject *self, PyObject *args) {
	PyObject *props_;
	const char *name;
	int val;
	if(!PyArg_ParseTuple(args, "Osp", &props_, &name, &val))
		return NULL;
	auto props = PTR(otawa::PropList, props_);
	auto id = static_cast<p::id<bool> *>(AbstractIdentifier::find(name));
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

	// build edge list
	PyObject *edges = PyList_New(edge_count);
	i = 0;
	for(auto v: *g)
		for(auto e: v->outEdges()) {
			PyList_SetItem(edges, i,
				Py_BuildValue(
					"Oii",
					MAKE_PROPS(otawa::Edge, e),
					e->source()->index(),
					e->sink()->index()
				));
			i++;
		}

	// return result
	buf = g->label();
	return Py_BuildValue(
				"(skiiOO)",
				buf.asNullTerminated(),
				g->address().offset(),
				g->entry()->index(),
				g->exit()->index(),
				blocks,
				edges
			);
}


/****** Block ******/

static PyObject *
get_block(PyObject *self, PyObject *args) {
	PyObject *block_;
	if(!PyArg_ParseTuple(args, "O", &block_))
		return NULL;
	auto block = PROPS(otawa::Block, block_);
	return Py_BuildValue("kii",
				block->address().offset(),
				block->type(),
				block->id()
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
get_edge_flags(PyObject *self, PyObject *args) {
	PyObject *edge_;
	if(!PyArg_ParseTuple(args, "O", &edge_))
		return NULL;
	auto edge = PROPS(otawa::Edge, edge_);

	return Py_BuildValue("i", edge->flags());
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
	const char *name;
	if(!PyArg_ParseTuple(args, "Os", &ws_, &name))
		return NULL;
	try {
		auto ws = PROPS(otawa::WorkSpace, ws_);
		DynFeature feature(name);
		ws->require(feature);
		Py_RETURN_NONE;
	}
	catch(elm::Exception& e) {
		PyErr_SetString(Error, e.message().asNullTerminated());
		return NULL;
	}
}


/****** Module description ******/

#define FUN(f, h) { #f, f, METH_VARARGS, h }

static PyMethodDef OtawaMethods[] = {

	// properties
	FUN(new_prop_list, "(no arg) Create a PropList."),
	FUN(set_bool_prop, "(props, id, bool) Set a boolean property"),

	// CFG
	FUN(get_cfg_collection, "(ws) Get the CFG collection"),
	FUN(get_cfgs, "(cfg collection) Get the list of CFGs"),

	// Block
	FUN(get_block, "(block) get description of a block: (address, type)"),
	FUN(get_block_insts, "(block) get the list of instructions"),
	FUN(get_block_callee, "(block) get the callee index (or -1 if no callee)"),

	// Edge
	FUN(get_edge_flags, "(edge) get the flags of an edge"),

	// Inst
	FUN(get_inst, "(inst) get instruction description (address, size, kind)"),
	FUN(disasm, "(inst) get the disassembly of the instruction"),

	// CFGCollection
	FUN(get_cfg, "(CFG) Get the description of CFG (label, address, entry index, exit index, blocks)"),

	// workspace
	FUN(load, "(path, props) Load a binary with props as configuration"),
	FUN(require, "(ws, feature name) Require a feature."),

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
