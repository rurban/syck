"""The syck extension for Python 3.

Builds against the libsyck of this source tree, when it was built there
with ./configure && make, or against an installed libsyck.
"""
import os

from setuptools import Extension, setup

here = os.path.dirname(os.path.abspath(__file__))
libdir = os.path.join(here, "..", "..", "lib")
dotlibs = os.path.abspath(os.path.join(libdir, ".libs"))
uninstalled = os.path.isdir(dotlibs)

setup(
    name="syck",
    version="0.70",
    description="YAML loader and dumper with libsyck",
    url="https://github.com/rurban/syck",
    license="MIT",
    ext_modules=[
        Extension(
            "syck",
            sources=["pyext.c"],
            include_dirs=[libdir],
            libraries=["syck"],
            library_dirs=[dotlibs] if uninstalled else [],
            runtime_library_dirs=[dotlibs] if uninstalled else [],
        )
    ],
)
