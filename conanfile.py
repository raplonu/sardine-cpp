from conan import ConanFile
from conan.tools.cmake import CMake, cmake_layout, CMakeToolchain


class sardineConan(ConanFile):
    name = 'sardine'
    version = '0.1.1'
    license = ''

    settings = 'os', 'compiler', 'build_type', 'arch'

    exports_sources = 'CMakeLists.txt', 'include/*', 'src/*', 'test/*'

    options = {
        'python_module': [True, False],
    }

    default_options = {
        'python_module': False,
    }

    generators = 'CMakeConfigDeps'

    def requirements(self):
        self.requires('emu/0.1.0', transitive_headers=True, transitive_libs=True,
                      options={"python": self.options.python_module})
        self.requires('boost/1.86.0', transitive_headers=True, override=True)

        if self.options.python_module:
            self.requires('pybind11/3.0.1')

        self.test_requires('gtest/1.13.0')

    def layout(self):
        cmake_layout(self)

    def generate(self):
        tc = CMakeToolchain(self)
        tc.cache_variables['SARDINE_BUILD_PYTHON_MODULE'] = bool(self.options.python_module)
        tc.generate()

    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()

    def package(self):
        cmake = CMake(self)
        cmake.install()

    def package_info(self):
        self.cpp_info.libs = ['sardine']
