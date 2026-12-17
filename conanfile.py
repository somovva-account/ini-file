from conan import ConanFile
from conan.tools.build import check_min_cppstd
from conan.tools.cmake import CMake, CMakeDeps, CMakeToolchain, cmake_layout


class IniFileRecipe(ConanFile):
    name = "ini_file"
    version = "1.0.0"
    package_type = "header-library"
    license = "MIT AND LicenseRef-ini-file"

    author = "Vladislav Somov somovva@gmail.com"
    description = "A modern C++20 header-only INI file library"
    topics = ("ini", "parser", "configuration", "cplusplus", "header-only")

    settings = "os", "compiler", "build_type", "arch"
    exports_sources = "CMakeLists.txt", "LICENSE", "include/*", "tests/*"
    no_copy_source = True

    @property
    def _tests_enabled(self):
        return not self.conf.get("tools.build:skip_test", default=False)

    def validate(self):
        check_min_cppstd(self, 20)

    def build_requirements(self):
        if self._tests_enabled:
            self.test_requires("gtest/1.16.0")

    def layout(self):
        cmake_layout(self)

    def generate(self):
        CMakeDeps(self).generate()
        toolchain = CMakeToolchain(self)
        toolchain.variables["INI_FILE_BUILD_TESTS"] = self._tests_enabled
        toolchain.generate()

    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()
        if self._tests_enabled:
            cmake.test()

    def package(self):
        CMake(self).install()

    def package_id(self):
        self.info.clear()

    def package_info(self):
        self.cpp_info.set_property("cmake_file_name", "ini_file")
        self.cpp_info.set_property("cmake_target_name", "ini_file::ini_file")
        self.cpp_info.bindirs = []
        self.cpp_info.libdirs = []
