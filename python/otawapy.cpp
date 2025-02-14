
// https://docs.python.org/3/extending/extending.html

#include <otawa/otawa.h>
using namespace otawa;

#define PY_SSIZE_T_CLEAN
#include <Python.h>


static PyObject *Error;

#define MAKE_PTR(t, p)	PyCapsule_New((p), #t, NULL)
#define PTR(t, p)		static_cast<t *>(PyCapsule_GetPointer((p), #t))
#define MAKE_PROPS(p)	MAKE_PTR(otawa::PropList, static_cast<PropList *>(p))
#define PROPS(t, p)		static_cast<t *>(PTR(otawa::PropList, (p)))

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
		return MAKE_PROPS(ws);
	}
	catch(elm::Exception& e) {
		PyErr_SetString(Error, e.message().asNullTerminated());
		return NULL;
	}
}


/****** Module description ******/

#define FUN(f, h) { #f, f, METH_VARARGS, h }

static PyMethodDef OtawaMethods[] = {
	FUN(new_prop_list, "(no arg) Create a PropList."),
	FUN(set_bool_prop, "(props, id, bool) Set a boolean property"),
	FUN(load, "(path, props) Load a binary with props as configuration"),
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
