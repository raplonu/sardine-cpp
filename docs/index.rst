.. sardine documentation master file, created by
   sphinx-quickstart on Fri Mar  4 15:58:27 2022.
   You can adapt this file completely to your liking, but it should at least
   contain the root `toctree` directive.

Introduction
============


*sardine* is a C++ and python library for processes and devices communications. It allows to create and managed shared resources or reuse existing ones in python and C++.

Dependencies
   ------------

.. only:: latex

   .. rubric:: Dependencies

*sardine* depends on

- **Python 3.10+**.
- **CMake 3.15+**.
- **A C++20 compiler**: GCC 11+, and the CUDA NVCC compiler
  are officially supported. Others (MinGW, Cygwin, Intel, ..) may work as well
  but will not receive support.


.. only:: not latex

   Table of contents
   -----------------

.. toctree::
    :maxdepth: 1

    changelog
    why
    benchmark
    faq

.. toctree::
    :caption: Basics
    :maxdepth: 1

    installing
    building
    basics
    bazel
    meson

.. toctree::
    :caption: Intermediate
    :maxdepth: 1

    error_handling
    ownership
    functions
    classes
    exceptions
    ndarray_index
    packaging
    typing
    utilities

.. toctree::
    :caption: Advanced
    :maxdepth: 1

    free_threaded
    ownership_adv
    lowlevel
    typeslots

.. toctree::
    :caption: API Reference
    :maxdepth: 1

    api_cpp
    api_python
