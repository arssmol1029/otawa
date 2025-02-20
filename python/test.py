#!/usr/bin/python3

import libotawa


props = libotawa.PropList.new()
#props.set_bool("otawa::VERBOSE", True)
libotawa.VERBOSE.set(props, True)

ws = libotawa.load("../test/benchs/bs.elf", props)
cfgs = libotawa.CFGCollection.get(ws)

for g in cfgs.get_cfgs():
	print(g)
	for v in g.get_blocks():
		ins = [str(e.get_source().get_index()) for e in v.get_in_edges()]
		outs = [str(e.get_sink().get_index()) for e in v.get_out_edges()]
		print("\t", v, f"[{','.join(ins)}]", f"[{','.join(outs)}]")
		if v.is_basic():
			for i in v.get_insts():
				print("\t\t", hex(i.get_addr()), i.get_disasm())

for p, x in cfgs.map.items():
	print(p, x)
