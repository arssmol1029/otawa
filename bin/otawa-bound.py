#!/usr/bin/python3

import argparse
import os
import re
import subprocess

SOURCE_PATHS = ["."]

# parse arguments
parser = argparse.ArgumentParser(description="Bound extractor from Tackle pragma information.")
parser.add_argument("exec", help="program file")
parser.add_argument("task", nargs="?", help="task name (default main)")
parser.add_argument("--source", nargs="*", help="directory to look for source")
parser.add_argument("--verbose", "-v", action="store_true", help="enable verbose mode")
parser.add_argument("--dry", action="store_true", help="display output but do not write it")

args = parser.parse_args()
exec = args.exec
task = args.task
if not task:
	task = "main"
if args.source:
	SOURCE_PATHS = SOURCE_PATHS + args.source
VERBOSE = args.verbose
DRY = args.dry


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

	# look for source
	actual_path = path
	if not os.path.isabs(path):
		for dir in SOURCE_PATHS:
			tested_path = os.path.join(dir, path)
			if os.path.exists(tested_path):
				actual_path = tested_path
				break

	# parse the found source
	bounds = []
	with open(actual_path) as input:
		num = 0
		for line in input.readlines():
			num += 1
			match = LOOPBOUND_RE.match(line)
			if match:
				bound = Bound(
					int(match.group(1)),
					int(match.group(2))
				)
				bounds.append((num, bound))
				if VERBOSE:
					print(f"INFO: min {bound.min} max {bound.max} at {path}:{num}")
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


# load old one
ff_path = os.path.splitext(exec)[0] + ".ff"
ffs = []
if os.path.exists(ff_path):
	with open(ff_path) as input:
		for line in input.readlines():
			ffs.append(line[:-1])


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
ffs = ffs + result.stdout.split('\n')


# resolve flowfacts
LOOP_RE = re.compile(r'\s*loop[^?]*\s+\?[^(]+\(([^:]+):([0-9]+)\)\s*')
for num, line  in enumerate(ffs):
	match = LOOP_RE.match(line)
	if match:
		source_name = match.group(1)
		source_line = int(match.group(2))
		for i in range(1,5):
			bound = get_bound(source_name, source_line - i)
			if bound:
				break
		if not bound:
			print(f"DEBUG: no bound found for {source_name}:{source_line}")
			exit(1)
		ffs[num] = ffs[num].replace("?", f"max {bound.max} min {bound.min}")


# dump the resulting file
if DRY:
	for line in ffs:
		print(line)

else:
	with open(ff_path, "w") as out:
		for line in ffs:
			out.write(line)
			out.write('\n')
	print(f"SUCCESS: output to {ff_path}")


