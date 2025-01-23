# Sardine C++ hello world example

This is a simple example of a C++ program that uses the Sardine library. This directory aims to show how to pull the Sardine library and use it in a C++ project.Finnaly, it shows a basic example of how to use the Sardine library.

## Prerequisites

- [CMake](https://cmake.org/)
- [Conan](https://conan.io/)

Sardine must be installed in your conan local cache. It can be bone either by installing it from the present repository or by running the following command:

```bash
curl -sS https://raw.githubusercontent.com/raplonu/cosmic-center-index/master/install.sh | bash
```

This command will provide the sardine library in your conan local cache. Note that this script does other things. Please check the [main page](https://github.com/raplonu/cosmic-center-index/).

## Building

```bash
conan install .
cmake . --preset=conan-release
cmake --build .
```

## Running

```bash
./build/Release/cpp-hello-world
```
