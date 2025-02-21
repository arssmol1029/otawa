#
#	python API
#
#	This file is part of OTAWA
#	Copyright (c) 2025, IRIT UPS.
#
#	OTAWA is free software; you can redistribute it and/or modify
#	it under the terms of the GNU General Public License as published by
#	the Free Software Foundation; either version 2 of the License, or
#	(at your option) any later version.
#
#	OTAWA is distributed in the hope that it will be useful,
#	but WITHOUT ANY WARRANTY; without even the implied warranty of
#	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
#	GNU General Public License for more details.
#
#	You should have received a copy of the GNU General Public License
#	along with OTAWA; if not, write to the Free Software
#	Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
#

import otawapy as ot

class Feature:

	def __init__(self, id):
		self.id = id
		self.ptr = None

	def get_ptr(self):
		if self.ptr is None:
			self.ptr = ot.find_feature(self.id)
		return self.ptr


class Identifier:

	def __init__(self, id):
		self.id = id
		self.ptr  = None

	def get_ptr(self):
		if self.ptr is None:
			self.ptr = ot.find_id(self.id)
		return self.ptr


class BoolIdentifier(Identifier):

	def __init__(self, id):
		Identifier.__init__(self, id)

	def get(self, props):
		return ot.get_bool_prop(props.ptr, self.get_ptr())

	def set(self, props, val):
		ot.set_bool_prop(props.ptr, self.get_ptr(), val)


class ObjectTracker:

	def __init__(self, parent=None):
		self.map = {}
		self.parent = parent

	def make(self, ptr, cons):
		"""If not exist, build a new object with the constructor
		and record it."""
		try:
			return self.map[ptr]
		except KeyError:
			obj = cons()
			self.map[ptr] = obj
			return obj


class PropList:

	def __init__(self, ptr):
		self.ptr = ptr

	@staticmethod
	def new():
		return PropList(ot.new_prop_list())


class WorkSpace(PropList, ObjectTracker):

	def __init__(self, ptr):
		PropList.__init__(self, ptr)
		ObjectTracker.__init__(self)

	def require(self, feature):
		ot.require(self.ptr, feature.get_ptr())

	def provides(self, feature):
		return ot.provides(self.ptr, feature.get_ptr())


def load(path, props):
	"""Load the file at provided path."""
	return WorkSpace(ot.load(path, props.ptr))

VERBOSE = BoolIdentifier("otawa::VERBOSE")
