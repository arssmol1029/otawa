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

from enum import IntEnum

class Op(IntEnum):
	NOP 	= 0
	BRANCH	= 1
	TRAP	= 2
	STOP	= 3
	IF		= 4
	LOAD	= 5
	STORE	= 6
	SCRATCH	= 7
	SET		= 8
	SETI	= 9
	SETP	= 10
	CMP		= 11
	CMPU	= 12
	ADD		= 13
	SUB		= 14
	SHL		= 15
	SHR		= 16
	ASR		= 17
	NEG		= 18
	NOT		= 19
	AND		= 20
	OR		= 21
	XOR		= 22
	MUL		= 23
	MULU	= 24
	DIV		= 25
	DIVU	= 26
	MOD		= 27
	MODU	= 28
	SPEC	= 29
	MULH	= 30
	ASSUME	= 31
	FORK	= 32
	JOIN	= 33
	MEET	= 34

class Cond(IntEnum):
	NO_COND 	= 0
	EQ			= 1
	LT			= 2
	LE			= 3
	GE			= 4
	GT			= 5
	ANY_COND	= 8
	NE			= 9
	ULT			= 10
	ULE			= 11
	UGE			= 12
	UGT			= 13

class Type(IntEnum):
	NO_TYPE		= 0
	INT8 		= 1
	INT16 		= 2
	INT32 		= 3
	INT64 		= 4
	UINT8 		= 5
	UINT16 		= 6
	UINT32 		= 7
	UINT64 		= 8
	FLOAT32 	= 9
	FLOAT64 	= 10



class SemInst:

	OP_MAP = { x.value: x for x in Op }
	COND_MAP = { x.value: x for x in Cond }
	TYPE_MAP = { x.value: x for x in Type }
	FIXES = {
		Op.IF: 		lambda x: x.fix_cond(),
		Op.ASSUME: 	lambda x: x.fix_cond(),
		Op.LOAD:	lambda x: x.fix_type(),
		Op.STORE:	lambda x: x.fix_type(),
		Op.SETI:	lambda x: x.fix_cst(),
		Op.SETP:	lambda x: x.fix_cst(),
	}

	def __init__(self, op, d, a, b):
		self.op = self.OP_MAP[op]
		self.d = d
		self.a = a
		self.b = b
		try:
			self.FIXES[self.op](self)
		except KeyError:
			pass

	def fix_cond(self):
		self.cond = self.COND_MAP[self.d]
		self.sr = self.a
		self.jump = self.b

	def fix_type(self):
		try:
			self.type = self.TYPE_MAP[self.b & 0xff]
		except KeyError:
			print("DEBUG: bad type", self.b & 0xff)
		self.index = self.b >> 8
		self.reg = self.d
		self.addr = self.a

	def fix_cst(self):
		self.cst = (self.b << 16) + (self.a if self.a >= 0 else ((1 << 16) + self.a))

	STR_MAP = {
		Op.ADD: 	lambda x: x.str_as_binop('+'),
		Op.SUB: 	lambda x: x.str_as_binop('-'),
		Op.MUL: 	lambda x: x.str_as_binop('*'),
		Op.DIV: 	lambda x: x.str_as_binop('/'),
		Op.MOD: 	lambda x: x.str_as_binop('%'),
		Op.MULU: 	lambda x: x.str_as_binop('*+'),
		Op.DIVU: 	lambda x: x.str_as_binop('/*'),
		Op.MODU: 	lambda x: x.str_as_binop('%+'),
		Op.AND: 	lambda x: x.str_as_binop('&'),
		Op.OR: 		lambda x: x.str_as_binop('|'),
		Op.XOR:	 	lambda x: x.str_as_binop('^'),
		Op.CMP:		lambda x: x.str_as_binop('~'),
		Op.CMPU:	lambda x: x.str_as_binop('~+'),
		Op.SHL:		lambda x: x.str_as_binop('<<'),
		Op.SHR:		lambda x: x.str_as_binop('>>'),
		Op.ASR:		lambda x: x.str_as_binop('>>-'),
		Op.JOIN:	lambda x: x.str_as_binop('U'),
		Op.MEET:	lambda x: x.str_as_binop('/\\'),
		Op.LOAD: 	lambda x: x.str_as_ls(),
		Op.STORE: 	lambda x: x.str_as_ls(),
		Op.IF: 		lambda x: x.str_as_if(),
		Op.ASSUME:	lambda x: x.str_as_assume(),
		Op.NEG:		lambda x: x.str_as_unop('-'),
		Op.NOT:		lambda x: x.str_as_unop('~'),
		Op.SET:		lambda x: x.str_as_set(),
		Op.SETI:	lambda x: x.str_as_seti(),
		Op.SCRATCH:	lambda x: x.str_as_scratch(),
		Op.BRANCH:	lambda x: x.str_as_branch()
	}

	@staticmethod
	def reg_to_str(i):
		return f"t{-i}" if i < 0 else f"R{i}"

	def str_as_binop(self, op):
		return f"{self.reg_to_str(self.d)} <- {self.reg_to_str(self.a)} {op} {self.reg_to_str(self.b)}"

	def str_as_unop(self, op):
		return f"{self.reg_to_str(self.d)} <- {op}{self.reg_to_str(self.a)}"

	def str_as_ls(self):
		return f"{self.op.name} {self.reg_to_str(self.reg)}, [{self.reg_to_str(self.addr)}], {self.type.name} ({self.index})"

	def str_as_if(self):
		return f"IF {self.op.name} {self.cond.name}, {self.reg_to_str(self.sr)},  {self.jump}"

	def str_as_assume(self):
		return f"ASSUME {self.op.name} {self.cond.name}, {self.reg_to_str(self.sr)}"

	def str_as_seti(self):
		return f"{self.reg_to_str(self.d)} <- {self.cst if self.cst < 1000 else hex(self.cst)}"

	def str_as_set(self):
		return f"{self.reg_to_str(self.d)} <- {self.reg_to_str(self.a)}"

	def str_as_scratch(self):
		return f"{self.reg_to_str(self.d)} <- T"

	def str_as_branch(self):
		return f"JUMP {self.reg_to_str(self.d)}"

	def __str__(self):
		try:
			return self.STR_MAP[self.op](self)
		except KeyError:
			return f"{self.op.name} {self.reg_to_str(self.d)}, {self.reg_to_str(self.a)},  {self.reg_to_str(self.b)}"
