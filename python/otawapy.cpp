
// https://docs.python.org/3/extending/extending.html

#include <otawa/otawa.h>
using namespace otawa;

#define PY_SSIZE_T_CLEAN
#include <Python.h>


#define MAKE_PTR(t, p)	PyCapsule_New((p), #t, NULL)
#define PTR(t, p)		PyCapsule_GetPointer((p), #t)


/****** PropList Management *****/

static PyObject *
new_prop_list(PyObject *self, PyObject *args) {
	auto props = new PropList();
	return MAKE_PTR(otawa::PropList, props);
}



/****** Module description ******/

#define FUN(f, h) { #f, f, METH_VARARGS, h }

static PyMethodDef OtawaMethods[] = {
	FUN(new_prop_list, "(no arg) Create a PropList."),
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
	return PyModule_Create(&OtawaModule);
}
