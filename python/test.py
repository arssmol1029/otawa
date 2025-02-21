#!/usr/bin/python3

import libotawa


props = libotawa.PropList.new()
#props.set_bool("otawa::VERBOSE", True)
libotawa.VERBOSE.set(props, True)

ws = libotawa.load("../test/benchs/bs.elf", props)
cfgs = libotawa.CFGCollection.get(ws)
ws.require(libotawa.EXTENDED_LOOP_FEATURE)

def decorate(e, b):
	res = str(b.get_index())
	if libotawa.BACK_EDGE.get(e):
		res += "-back"
	if libotawa.LOOP_EXIT.get(e):
		res += "-exit"
	if libotawa.LOOP_ENTRY.get(e):
		res += "-entry"
	return res

for g in cfgs.get_cfgs():
	print(g)
	for v in g.get_blocks():
		ins = [decorate(e, e.get_source()) for e in v.get_in_edges()]
		outs = [decorate(e, e.get_sink()) for e in v.get_out_edges()]
		print("\t",
			v,
			f"[{', '.join(ins)}]",
			f"[{', '.join(outs)}]",
			"LOOP HEADER" if libotawa.LOOP_HEADER.get(v) else "")
		if v.is_basic():
			for i in v.get_insts():
				print("\t\t", hex(i.get_addr()), i.get_disasm())
				for si in i.get_sem_insts():
					print("\t\t\t", si)

