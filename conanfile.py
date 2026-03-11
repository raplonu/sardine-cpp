from conan import ConanFile
from conan.tools.cmake import CMake, cmake_layout, CMakeToolchain
from conan.tools.files import copy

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

    def requirements(self):

        self.requires('emu/0.1.0-rc.4', transitive_headers=True, transitive_libs=True, options={"python": self.options.python_module})
        self.requires('boost/1.86.0', transitive_headers=True, override=True)
        # self.requires('fmt/11.0.0', transitive_headers=True)

        self.test_requires('gtest/1.13.0')

    def layout(self):
        if self.options.python_module:
            # Using conan as CMAKE_PROJECT_TOP_LEVEL_INCLUDES cmake_layout does not work
            # We don't want to pollute the build folder with conan. We put everything in "generators"
            self.folders.generators = "generators"
        else:
            # Otherwise, we use the default cmake layout
            cmake_layout(self)

    generators = 'CMakeConfigDeps'

    def generate(self):
        tc = CMakeToolchain(self) 

        if self.options.python_module:
            tc.presets_prefix = "python"
            for dep in self.dependencies.values():
                for libdir in dep.cpp_info.libdirs:
                    copy(self, "*.so*", libdir, self.build_folder)
        
        tc.generate()

    def build(self):
        cmake = CMake(self)

        cmake.configure()
        cmake.build()

        cmake.test()

    def package(self):
        cmake = CMake(self)
        cmake.install()

    def package_info(self):
        self.cpp_info.libs = ['sardine']
