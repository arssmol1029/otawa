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
from libotawa.prop import *
from libotawa.sem import *

class Inst(PropList):

	def __init__(self, ptr):
		PropList.__init__(self, ptr)
		self.addr = None
		self.size = None
		self.kind = None
		self.disasm = None
		self.sem = None

	def update(self):
		if self.addr is None:
			(addr, size, kind) = ot.get_inst(self.ptr)
			self.addr = addr
			self.size = size
			self.kind = kind

	def get_addr(self):
		self.update()
		return self.addr

	def get_size(self):
		self.update()
		return self.size

	def get_kind(self):
		self.update()
		return self.kind

	def get_disasm(self):
		if self.disasm is None:
			self.disasm = ot.disasm(self.ptr)
		return self.disasm

	def get_sem_insts(self):
		if self.sem is None:
			sem = ot.sem_insts(self.ptr)
			self.sem = [SemInst(op, d, a, b) for (op, d, a, b) in sem]
		return self.sem

	def __str__(self):
		return f"INST @ {self.get_addr()}"


class Register:

	def __init__(self, ptr):
		self.ptr = ptr
		self.id = None

	def get_id(self):
		if self.id is None:
			self.id = ot.get_reg_id(self.ptr)
		return self.id


class Platform(PropList):

	def __init__(self, ptr, ws):
		PropList.__init__(self, ptr)
		self.ws = ws
		self.reg_count = None
		self.sp = None

	def get_reg_count(self):
		if self.reg_count is None:
			self.reg_count = ot.reg_count(self.ptr)
		return self.reg_count

	def get_SP(self):
		if self.sp is None:
			ptr = ot.get_SP(self.ptr)
			self.sp = self.ws.make(ptr, lambda: Register(ptr))
		return self.sp


class Process(PropList):

	def __init__(self, ptr, ws):
		PropList.__init__(self, ptr)
		self.platform = None
		self.ws = ws

	def get_platform(self):
		if self.platform is None:
			ptr = ot.get_platform_process(self.ptr)
			self.platform = self.ws.make(ptr, lambda: Platform(ptr, self.ws))
		return self.platform


class WorkSpace(PropList, ObjectTracker):

	def __init__(self, ptr):
		PropList.__init__(self, ptr)
		ObjectTracker.__init__(self)
		self.process =  None

	def require(self, feature):
		ot.require(self.ptr, feature.get_ptr())

	def provides(self, feature):
		return ot.provides(self.ptr, feature.get_ptr())

	def get_process(self):
		if self.process is None:
			ptr = ot.get_process_workspace(self.ptr)
			self.process = self.make(ptr, lambda: Process(ptr, self))
		return self.process


def load(path, props):
	"""Load the file at provided path."""
	return WorkSpace(ot.load(path, props.ptr))

VERBOSE = BoolIdentifier("otawa::VERBOSE")
