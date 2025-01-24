.. _why:

.. cpp:namespace:: sardine

Why another communication library?
============================

Most of the existing communication library/frameworks are well designed and have
a lot of features. However, most of them use the message passing paradigm, which is
not always the best solution for all the use cases. *sardine* aims to provide a
lightweight and easy-to-use library over but not only unix shared memory.

So what is different?
---------------------

- **Zero-copy**: *sardine* uses shared memory to communicate between processes. This
  means that the data is not copied between the processes, but shared. This is
  especially useful when dealing with large data.
- **C++ and Python**: *sardine* is available in C++ and Python. This allows you to
  use the same library in both languages, and to easily communicate between them.
- **Extensible**: *sardine* is designed to be extensible. You can easily add new
  types of shared resources, and new ways to communicate between processes.

TLDR
----

TODO
