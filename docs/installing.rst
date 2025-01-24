.. _installing:

Installing the library
######################

The *sardine* project is hosted at `raplonu/sardine on GitHub
<https://github.com/raplonu/sardine>`_. To use the library in your own
projects, it is usually easiest to install it using one of the following three
methods:

Install via Pip
===============

To install the Python package, run:

.. code-block:: bash

    uv add cosmic-sardine

or

.. code-block:: bash

    python -m pip install cosmic-sardine

C++
***

The sardine C++ library is uses the `conan package manager <https://conan.io/>`_. However, it is not yet available in the `conan-center` repository.

A script is available to easily install `sardine`:

.. code-block:: bash

    curl -sS https://raw.githubusercontent.com/raplonu/cosmic-center-index/master/install.sh | bash -s -- --skip-install --skip-configure

More information and options about this script can be found in the `raplonu/cosmic-center-index <https://github.com/raplonu/cosmic-center-index/>`_ repository.
