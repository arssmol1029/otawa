
import otawapy as ot

class PropList:

	def __init__(self):
		self.ptr = ot.new_prop_list()

	def set_bool(self, id, val):
		ot.set_bool_prop(self.ptr, id, val)



class WorkSpace:

	def __init__(self, ptr):
		self.ptr = ptr


def load(path, props):
	"""Load the file at provided path."""
	return WorkSpace(ot.load(path, props.ptr))
