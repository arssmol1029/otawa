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

