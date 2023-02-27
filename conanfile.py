from conans import ConanFile
from conan.tools.cmake import CMake, CMakeToolchain

class sardineConan(ConanFile):
    name = 'sardine'
    version = '0.1.0'
    license = ''

    settings = 'os', 'compiler', 'build_type', 'arch'
    generators = 'CMakeDeps'

    options = {
        'fPIC'          : [True, False],
        'shared'        : [True, False],
        'test'          : [True, False],
        # 'python'        : [True, False],
        'python_version': 'ANY',
    }

    default_options = {
        'fPIC'          : True,
        'shared'        : False,
        'test'       : False,
        # 'emu:cuda'   : True
    }

    requires = [
        'emu/0.2.0@cosmic/stable',
        'fmt/9.1.0',
        'jsoncons/0.169.0',
        # 'taskflow/3.4.0',
        'pybind11/2.10.1',
        # 'half/2.1.0@cosmic/stable',
        'boost/1.81.0',
        'TE/latest'
    ]

    def requirements(self):
        if self.options.test:
            self.requires('gtest/1.12.1', private=True)

    def generate(self):
        cmake = CMakeToolchain(self)

        cmake.variables['sardine_build_test'] = self.options.test

        cmake.variables['PYBIND11_PYTHON_VERSION'] = self.options.python_version

        cmake.generate()

    def build(self):
        cmake = CMake(self)

        if self.should_configure:
            cmake.configure()

        if self.should_build:
            cmake.build()

        if self.should_test and self.options.test:
            cmake.test()