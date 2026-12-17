"""Conanfile module for this project."""
from conan import ConanFile
from conan.errors import ConanInvalidConfiguration
from conan.tools.files import copy
from conan.tools.build import can_run
from conan.tools.cmake import cmake_layout
import os


class ProjectConan(ConanFile):
    name = 'typesafe-register'
    version = '1.0.0'
    package_type = 'header-library'
    settings = 'os', 'compiler', 'build_type', 'arch'
    generators = 'CMakeDeps', 'CMakeToolchain'
    exports_sources = 'include/*', 'include/reflection_examples/**', 'LICENSE', 'CMakeLists.txt', 'cmake/TypeSafeRegisterConfig.cmake.in'

    def layout(self):
        cmake_layout(self)

    def validate(self):
        cppstd = self.settings.get_safe('compiler.cppstd')
        if cppstd is not None and int(str(cppstd).removeprefix('gnu')) < 23:
            raise ConanInvalidConfiguration('TypeSafeRegister requires C++23.')

    def build_requirements(self):
        if can_run(self):
            self.test_requires('catch2/3.15.2')

    def package(self):
        copy(self, '*.h', src=os.path.join(self.source_folder, 'include'), dst=os.path.join(self.package_folder, 'include'))
        copy(self, '*.hpp', src=os.path.join(self.source_folder, 'include'), dst=os.path.join(self.package_folder, 'include'))
        copy(self, 'LICENSE', src=self.source_folder, dst=os.path.join(self.package_folder, 'licenses'))

    def package_id(self):
        self.info.clear()

    def package_info(self):
        self.cpp_info.set_property('cmake_file_name', 'TypeSafeRegister')
        self.cpp_info.set_property('cmake_target_name', 'TypeSafeRegister::TypeSafeRegister')
        self.cpp_info.bindirs = []
        self.cpp_info.libdirs = []
