## Project overview

Sardine is a C++ communication library built around a pattern of JSON manifests and DLPack descriptors. A manifest is a JSON value carrying metadata: protocol, memory segment location, data type info, etc. Together with DLPack descriptors, manifests describe how data should be exchanged between components. The library includes Python wrappers, and (planned) CUDA and milk library support.

## Module status

The project is mid-refactor. The **core C++ lib** and **Python wrappers** are the active focus. The `cuda/` and `milk/` modules are stale and must be fully rewritten — do not make incremental changes to them.

## Building

### C++ core (first build)

```sh
conan build . -b missing
```

This runs conan install + cmake configure + build in one step. Uses the default conan profile — no custom profile needed.

### C++ core (subsequent builds)

```sh
cmake --build --preset conan-release
```

### Python wrappers

Built via scikit-build-core (planned migration to conan-py-build). Install with:

```sh
pip install --no-build-isolation -e .
```

scikit-build-core passes additional CMake flags to enable the Python bindings.

## Testing

### C++ unit tests

```sh
ctest --preset conan-release
# or directly:
./build/Release/test/sardinetest
```

### Python tests

Not yet set up — planned addition.

## Linting

A `.clang-tidy` file is present. To enable during CMake configure:

```sh
cmake --preset conan-release -DCMAKE_CXX_CLANG_TIDY="clang-tidy;-warnings-as-errors=*"
# then rebuild
```

Clang-tidy covers the full project including all modules.

## graphify

This project has a knowledge graph at graphify-out/ with god nodes, community structure, and cross-file relationships.

Rules:
- For codebase questions, first run `graphify query "<question>"` when graphify-out/graph.json exists. Use `graphify path "<A>" "<B>"` for relationships and `graphify explain "<concept>"` for focused concepts. These return a scoped subgraph, usually much smaller than GRAPH_REPORT.md or raw grep output.
- If graphify-out/wiki/index.md exists, use it for broad navigation instead of raw source browsing.
- Read graphify-out/GRAPH_REPORT.md only for broad architecture review or when query/path/explain do not surface enough context.
- After modifying code, run `graphify update .` to keep the graph current (AST-only, no API cost).
