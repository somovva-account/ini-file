from conan import ConanFile
from conan.tools.cmake import CMakeToolchain, CMake, cmake_layout, CMakeDeps


class IniFileRecipe(ConanFile):
    name = "ini_file"
    version = "1.0.0"
    package_type = "library"

    author = "Vladislav Somov somovva@gmail.com"
    description = "A modern C++ header-only INI file library with advanced features"
    topics = ("ini", "parser", "library", "class", "configuration", "cplusplus", "header-only")

    settings = "os", "compiler", "build_type", "arch"
    options = {"shared": [True, False], "fPIC": [True, False]}
    default_options = {"shared": False, "fPIC": True}

    exports_sources = "CMakeLists.txt", "src/*", "tests/*"

    def config_options(self):
        if self.settings.os == "Windows":
            self.options.rm_safe("fPIC")

    def configure(self):
        if self.options.shared:
            self.options.rm_safe("fPIC")

    def layout(self):
        cmake_layout(self)

    def requirements(self) -> None:
        self.requires("gtest/1.16.0")

    def generate(self):
        deps = CMakeDeps(self)
        deps.generate()
        tc = CMakeToolchain(self)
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
        self.cpp_info.includedirs = ["src"]
        self.cpp_info.bindirs = []
        self.cpp_info.libdirs = []