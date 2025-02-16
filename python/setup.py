#!/usr/bin/python3

from distutils.core import setup, Extension
import config

def main():
	setup(
		name="libotawa",
		version="1.0.0",
		description="Python interface to OTAWA",
		author="H. Cassé",
		author_email = "hugues.casse@irit.fr",
		packages = ["libotawa"],
		ext_modules = [
			Extension(
				"otawapy",
				["otawapy.cpp"],
				include_dirs=[f"{config.install_prefix}/include"],
				library_dirs=[f"{config.install_prefix}/lib"],
				libraries = ["otawa", "elm", "gel++", "gel"],
				extra_link_args = ['-Wl,-rpath,$ORIGIN/../..'],
				extra_compile_args = ['-g3']
			)
		]
	)


if __name__ == "__main__":
	main()

