#!/usr/bin/python3

import libotawa


props = libotawa.PropList()
props.set_bool("otawa::VERBOSE", True)
ws = libotawa.load("../test/benchs/bs.elf", props)
