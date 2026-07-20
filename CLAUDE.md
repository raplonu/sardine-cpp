## Project overview

Sardine is a C++ communication library built around a pattern of JSON manifests and DLPack descriptors. A manifest is a JSON value carrying metadata: protocol, memory segment location, data type info, etc. Together with DLPack descriptors, manifests describe how data should be exchanged between components. The library includes Python wrappers, and (planned) CUDA and milk library support.

## Module status

The project is mid-refactor. The **core C++ lib** and **Python wrappers** are the active focus. The `cuda/` and `milk/` modules are stale and must be fully rewritten — do not make incremental changes to them.

## Building

### Activating

To work with the project, just enable the virtual env inside `.venv`. If missing, create one with `uv`.

### C++ core (first build)

```sh
conan build . -b missing # add `-s build_type=Debug` to configure/build in debug mode.
```

This runs conan install + cmake configure + build in one step. Uses the default conan profile — no custom profile needed.

### C++ core (subsequent builds)

```sh
cmake --build --preset conan-release # or conan-debug
```

### Python wrappers

Built via scikit-build-core. The project uses **uv** for Python package management — never use bare `pip`.

The active Python environment is `.venv` (managed by uv). Always install into it:

```sh
uv pip install -ve . --no-build-isolation -C build-dir=build/wheel
```

The `-C build-dir=build/wheel` flag reuses the conan/cmake build directory so the C++ extension is not recompiled from scratch on every install.

## Testing

### C++ unit tests

```sh
ctest --preset conan-release # or conan-debug
# or directly:
./build/Release/test/sardinetest # or ./build/Debug/test/sardinetest
```

### Python tests

```sh
pytest test/sardine/
```

Run `pytest` directly — do **not** use `uv run pytest`. `uv run` triggers a separate environment sync that rebuilds the package from scratch, bypassing the devenv-installed extension.

## Linting

A `.clang-tidy` file is present. To enable during CMake configure:

```sh
cmake --preset conan-release -DCMAKE_CXX_CLANG_TIDY="clang-tidy;-warnings-as-errors=*"
# then rebuild
```

Clang-tidy covers the full project including all modules.

## Include conventions

All `#include` directives use angle brackets (`<...>`) — never `"..."` quotes, no exceptions.

Includes are organized into three main groups, each separated by a single blank line:

1. **This library** — headers from this project (`sardine/...`). In a `.cpp`, its own corresponding header comes first.
2. **Third party** — one sub-group per library, each sub-group separated by a blank line. Our own libraries first (`emu`), then external third-party libraries (`boost`, ...).
3. **Standard library** — C++ standard headers (`<memory>`, `<vector>`, ...).

Example:

```cpp
#include <sardine/sequenced/package.hpp>
#include <sardine/buffer.hpp>
#include <sardine/type.hpp>

#include <emu/associative_container.hpp>

#include <boost/json.hpp>

#include <memory>
#include <vector>
```

Test files are the exception: the test framework/support group (`gtest`, `gmock`, `config.hpp`) comes first, then the sardine group, then third-party libraries, then std.

## graphify

This project has a knowledge graph at graphify-out/ with god nodes, community structure, and cross-file relationships.

Rules:
- For codebase questions, first run `graphify query "<question>"` when graphify-out/graph.json exists. Use `graphify path "<A>" "<B>"` for relationships and `graphify explain "<concept>"` for focused concepts. These return a scoped subgraph, usually much smaller than GRAPH_REPORT.md or raw grep output.
- If graphify-out/wiki/index.md exists, use it for broad navigation instead of raw source browsing.
- Read graphify-out/GRAPH_REPORT.md only for broad architecture review or when query/path/explain do not surface enough context.
- After modifying code, run `graphify update .` to keep the graph current (AST-only, no API cost).
