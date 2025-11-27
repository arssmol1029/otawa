#!/usr/bin/python3

import argparse
import os
import re
import subprocess

# parse arguments
parser = argparse.ArgumentParser(description="Bound extractor from Tackle pragma information.")
parser.add_argument("exec", help="program file")
parser.add_argument("task", help="task name (default main)")

args = parser.parse_args()
exec = args.exec
task = args.task
if not task:
	task = "main"

# call mkff
result = subprocess.run(
	f"mkff {exec} {task}",
	shell = True,
	capture_output = True,
	text = True
)
if "ERROR" in result.stderr:
	print("ERROR: in calling mkff:\n", result.stderr)
	exit(1)
ffs = result.stdout.split('\n')

# source management
SOURCE_MAP = { }

class Bound:

	def __init__(self, min, max):
		self.max = max
		self.min = min

class Source:

	def __init__(self, path, bounds):
		self.path = path
		self.bounds = bounds

LOOPBOUND_RE = re.compile(r'\s*_Pragma\(\s*"loopbound\s+min\s+([0-9]+)\s+max\s+([0-9]+)\s*"\s*\)\s*')

def parse_source(path):
	bounds = []
	with open(path) as input:
		num = 0
		for line in input.readlines():
			num += 1
			match = LOOPBOUND_RE.match(line)
			if match:
				bounds.append((
					num,
					Bound(
						int(match.group(1)),
						int(match.group(2))
					)
				))
	return Source(path, bounds)

def get_source(name):
	try:
		return SOURCE_MAP[name]
	except KeyError:
		source = parse_source(name)
		SOURCE_MAP[name] = source
		return source

def get_bound(name, line):
	source = get_source(name)
	for (num, bound) in source.bounds:
		if num == line:
			return bound
	return None


# resolve flowfacts
LOOP_RE = re.compile(r'\s*loop[^?]*\s+\?[^(]+\(([^:]+):([0-9]+)\)\s*')
for num, line  in enumerate(ffs):
	match = LOOP_RE.match(line)
	if match:
		source_name = match.group(1)
		source_line = int(match.group(2))
		bound = get_bound(source_name, source_line - 1)
		if not bound:
			bound = get_bound(source_name, source_line - 2)
		if not bound:
			print(f"DEBUG: no bound found for {source_name}:{source_line}")
			exit(1)
		ffs[num] = ffs[num].replace("?", f"max {bound.max} min {bound.min}")


# dump the resulting file
out_path = os.path.splitext(exec)[0] + ".ff"
with open(out_path, "w") as out:
	for line in ffs:
		out.write(line)
		out.write('\n')
print(f"SUCCESS: output to {out_path}")


