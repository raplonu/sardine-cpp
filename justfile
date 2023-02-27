
default: configure build run

python_version := `python --version | cut -d' ' -f2 | cut -d'.' -f1,2`

# install deps and configure project
configure *args:
	mkdir -p build
	conan install . -if build --build=missing -pr:h=default -pr:b=default -o python_version={{python_version}} {{args}}
	conan build -c . -bf build

configure_test *args: (configure "-o test=True " + args)

# Build project
build:
	cmake --build build

# Run executable
run:
	build/sardine_main

export PYTHONPATH := "build/python:$PYTHONPATH"

python:
	ipython -i -c "print(\"import _sardine\"); import _sardine"

test:
	build/test/sardine_test

# Clean
clean:
	rm -rf build/*
