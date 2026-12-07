## @file
#  @brief Conan recipe for configuring, building, and installing with CMake.

from conan import ConanFile
from conan.tools.cmake import CMakeToolchain, CMake, cmake_layout, CMakeDeps

## @brief Defines the project's Conan build and packaging hooks.
class StarterConanRecipe(ConanFile):
    name = "starter"
    settings = "os", "compiler", "build_type", "arch"

    ## @brief Declares CMake and Ninja as build tools.
    def build_requirements(self):
        self.tool_requires("cmake/[^4.0.0]")
        self.tool_requires("ninja/[^1.3.0]")

    ## @brief Hook for declaring the project's library dependencies.
    def requirements(self):
        pass

    ## @brief Applies Conan's standard CMake directory layout.
    def layout(self):
        cmake_layout(self)

    ## @brief Generates CMake toolchain and dependency files for Ninja.
    def generate(self):
        tc = CMakeToolchain(self)
        tc.generator = "Ninja"
        tc.generate()

        deps = CMakeDeps(self)
        deps.generate()

    ## @brief Configures and builds the project with CMake.
    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()

    ## @brief Runs the CMake install step to populate the package.
    def package(self):
        cmake = CMake(self)
        cmake.install()
