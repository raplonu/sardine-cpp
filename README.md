# Sardine

Smells like fish, tastes like chicken.

## Introduction

Sardine is a C++ and python communication library that aims to provide a simple and easy-to-use interface for communication between different processes.

## Installation

## Notes

- `include/sardine/memory/pointer.hpp` always returns the `managed_t` in addition to the requested type. We need to do something similar to `request` and `claim` in order to let the context captures the shm instance like in `include/sardine/memory.hpp:51`