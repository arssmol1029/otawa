
import otawapy as ot
from enum import Enum


class BlockType(Enum):
	IS_VIRTUAL = 0 << 0
	IS_BASIC =  1 << 0
	IS_SYNTH = 2 << 0
	IS_ENTRY = 0 << 2
	IS_EXIT = 1 << 2
	IS_UNKN = 2 << 2
	IS_PHONY = 3 << 2


class EdgeFlags(Enum):
	NOT_TAKEN 	= 0x01
	TAKEN 		= 0x02
	CALL 		= 0x04
	RETURN		= 0x08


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

	def set_bool(self, id, val):
		ot.set_bool_prop(self.ptr, id, val)


class Inst(PropList):

	def __init__(self, ptr):
		PropList.__init__(self, ptr)
		self.addr = None
		self.size = None
		self.kind = None
		self.disasm = None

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

	def __str__(self):
		return f"INST @ {self.get_addr()}"


class Edge(PropList):

	def __init__(self, ptr, src, snk, cfg):
		PropList.__init__(self, ptr)
		self.src = cfg.blocks[src]
		self.src.outs.append(self)
		self.snk = cfg.blocks[snk]
		self.snk.ins.append(self)
		self.cfg = cfg
		self.flags = None

	def get_source(self):
		return self.src

	def get_sink(self):
		return self.snk

	def get_flags(self):
		if self.flags is None:
			self.flags = ot.get_edge_flags(self.ptr)
		return self.flags

	def is_taken(self):
		return self.flags & EdgeFlags.TAKEN.value != 0

	def is_not_taken(self):
		return self.flags & EdgeFlags.NOT_TAKEN.value != 0

	def is_return(self):
		return self.flags & EdgeFlags.RETURN.value != 0

	def is_call(self):
		return self.flags & EdgeFlags.CALL.value != 0

	def __str__(self):
		return f"BB {self.snk.get_index()} -> BB {self.src.get_index()} ({self.cfg.get_label()})"


class Block(PropList):

	def __init__(self, ptr, index, cfg):
		PropList.__init__(self, ptr)
		self.index = index
		self.addr = None
		self.kind = None
		self.id = None
		self.insts = None
		self.callee = ()
		self.ins = []
		self.outs = []
		self.cfg = cfg

	def update(self):
		if self.addr is None:
			(addr, type, id) = ot.get_block(self.ptr)
			self.addr = addr
			self.type = type
			self.id = id

	def get_addr(self):
		self.update()
		return self.addr

	def get_type(self):
		self.update()
		return self.type

	def get_id(self):
		self.update()
		return self.id

	def get_in_edges(self):
		return self.ins

	def get_out_edges(self):
		return self.outs

	def get_index(self):
		return self.index

	def is_basic(self):
		self.update()
		return (self.type & 0x3) == BlockType.IS_BASIC.value

	def is_synth(self):
		self.update()
		return (self.type & 0x3) == BlockType.IS_SYNTH.value

	def is_virtual(self):
		self.update()
		return (self.type & 0x3) == BlockType.IS_VIRTUAL.value

	def is_entry(self):
		self.update()
		return self.type == BlockType.IS_VIRTUAL.value|BlockType.IS_ENTRY.value

	def is_exit(self):
		self.update()
		return self.type == BlockType.IS_VIRTUAL.value|BlockType.IS_EXIT.value

	def get_insts(self):
		if self.insts is None:
			assert self.is_basic()
			insts = ot.get_block_insts(self.ptr)
			self.insts = [self.cfg.coll.ws.make(p, lambda: Inst(p)) for p in insts]
		return self.insts

	def get_callee(self):
		if self.callee == ():
			assert self.is_synth()
			callee = ot.get_block_callee(self.ptr)
			if callee < 0:
				self.callee = None
			else:
				self.callee = self.cfg.coll.get_cfgs()[callee]
		return self.callee

	def __str__(self):
		if self.is_basic():
			return f"BB {self.index} @ {hex(self.get_addr())}"
		elif self.is_synth():
			if self.get_callee() is None:
				callee = "<unknown>";
			else:
				callee = self.get_callee().get_label()
			return f"CALL {self.index} to {callee}"
		elif self.is_entry():
			return f"ENTRY {self.index}"
		elif self.is_exit():
			return f"EXIT {self.index}"
		else:
			return f"VIRTUAL {self.index}"


class CFG(PropList):

	def __init__(self, ptr, index, coll):
		PropList.__init__(self, ptr)
		self.index = index
		self.label = None
		self.addr = None
		self.blocks = None
		self.edges = None
		self.coll = coll

	def get_index(self):
		return self.index

	def update(self):
		if self.label is None:
			(label, addr, entry, exit, blocks, edges) = ot.get_cfg(self.ptr)
			self.label = label
			self.addr = addr
			self.blocks = [self.coll.make(p, lambda: Block(p, i, self)) for i, p in enumerate(blocks)]
			self.entry = self.blocks[entry]
			self.exit = self.blocks[exit]
			self.edges = [self.coll.make(ptr, lambda: Edge(ptr, src, snk, self)) for (ptr, src, snk) in edges]

	def get_label(self):
		self.update()
		return self.label

	def get_addr(self):
		self.update()
		return self.addr

	def get_entry(self):
		self.update()
		return self.entry

	def get_exit(self):
		self.update()
		return self.exit()

	def get_blocks(self):
		self.update()
		return self.blocks

	def __str__(self):
		return f"CFG {self.get_label()} @ {hex(self.get_addr())}"


class CFGCollection(PropList, ObjectTracker):

	def __init__(self, ptr, ws):
		PropList.__init__(self, ptr)
		ObjectTracker.__init__(self)
		self.cfgs = None
		self.ws = ws

	@staticmethod
	def get(ws):
		ws.require("otawa::COLLECTED_CFG_FEATURE")
		ptr = ot.get_cfg_collection(ws.ptr)
		return CFGCollection(ptr, ws)

	def update(self):
		if self.cfgs is None:
			self.cfgs = ot.get_cfgs(self.ptr)
			self.cfgs = [self.make(p, lambda: CFG(p, i, self)) for i, p in enumerate(self.cfgs)]

	def get_entry(self):
		self.update()
		return self.cfgs[0]

	def get_cfgs(self):
		self.update()
		return self.cfgs

	def __str__(self):
		return f"TASK {self.get_entry().get_label()} @ {hex(self.get_entry().get_addr())}"


class WorkSpace(PropList, ObjectTracker):

	def __init__(self, ptr):
		PropList.__init__(self, ptr)
		ObjectTracker.__init__(self)

	def require(self, feature):
		ot.require(self.ptr, feature)


def load(path, props):
	"""Load the file at provided path."""
	return WorkSpace(ot.load(path, props.ptr))
