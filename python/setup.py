#!/usr/bin/python3

from distutils.core import setup, Extension

def main():
	setup(
		name="otawapy",
		version="1.0.0",
		description="Python interface to OTAWA",
		author="H. Cassé",
		author_email = "hugues.casse@irit.fr",
		ext_modules = [
			Extension(
				"otawapy",
				["otawapy.cpp"],
				include_dirs=["/home/casse/Dev/local/include"],
				library_dirs=["/home/casse/Dev/local/lib "],
				libraries = ["otawa", "elm", "gel++", "gel"]
			)
		]
	)


if __name__ == "__main__":
	main()

