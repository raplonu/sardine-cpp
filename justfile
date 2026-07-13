default: install

# Install sardine in conan cache and in pip
install *args:
    just cpp-install {{args}}
    just python-install

# Install sardine
cpp-install *args:
    # unregister just in case or else consumer will continue to use the editable version
    just unregister

    conan create . -b missing {{args}}

# Install sardine-python
python-install *args:
    pip install . --no-build-isolation -C build-dir=build/wheel {{args}}

# Install sardine in developer mode (editable) in conan and pip
dev *args:
    just cpp-dev {{args}}
    just python-dev

cpp-dev *args:
    just register
    conan build . -b missing {{args}}
    @# copy compile_commands.json from either debug of release folder
    -@cp build/*/compile_commands.json build/

python-dev *args:
    uv pip install -ve . --no-build-isolation -C build-dir=build/wheel {{args}}

build build_type="release":
    just cpp-build {{build_type}}
    just python-build

cpp-build build_type="release":
    cmake --build --preset "conan-{{build_type}}"

python-build:
    uv pip install -ve . --no-build-isolation -C build-dir=build/wheel

# Run tests (C++ suite only; use `just python-test` for Python)
test build_type="release":
    just cpp-test {{build_type}}

cpp-test build_type="release":
    ctest --preset conan-{{build_type}}

python-test *args:
    uv run --no-sync pytest {{args}}

package:
    cibuildwheel --platform linux --output-dir wheelhouse

# Register sardine as editable in conan
@register:
    conan editable add .

# Unregister sardine as editable in conan
@unregister:
    conan editable remove .

@doc:
    cd docs && make html

@clean:
    just unregister
    rm -rf						        \
        build					        \
        CMakeUserPresets.json
