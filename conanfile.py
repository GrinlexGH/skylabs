from pathlib import Path

from conan.tools.android import android_abi
from conan.tools.cmake import CMakeConfigDeps, CMakeToolchain, cmake_layout
from conan.tools.files import copy

from conan import ConanFile


class SkylabsRecipe(ConanFile):
    settings = "os", "compiler", "build_type", "arch"
    package_type = "application"

    default_options = {  # noqa: RUF012
        "tracy/*:enabled": False,
    }

    def build_requirements(self):
        self.tool_requires("slang/2026.24")

    def requirements(self):
        self.requires("fmt/12.2.1")
        self.requires("glm/1.0.3")
        self.requires("sdl/3.4.22")
        self.requires("sdl_image/3.4.10")
        self.requires("tracy/0.15.0")
        self.requires("vk-bootstrap/1.4.370")
        self.requires("vulkan-headers/1.4.371")
        self.requires("vulkan-memory-allocator/3.5.0")
        self.requires("vulkan-memory-allocator-hpp/3.5.0+1")

        if self.settings.os == "Android" and self.settings.build_type == "Debug":
            self.requires("vulkan-validation-layers-android/1.4.370.0")

    def layout(self):
        cmake_layout(self)

    def generate(self):
        deps = CMakeConfigDeps(self)
        deps.generate()

        tc = CMakeToolchain(self)
        tc.generate()

        if self.settings.os == "Android" and self.settings.build_type == "Debug":
            self._copy_vulkan_validation_layers()

    def _copy_vulkan_validation_layers(self):
        abi = android_abi(self)
        vvl = self.dependencies["vulkan-validation-layers-android"]
        src = Path(vvl.package_folder) / abi
        dst = Path(self.source_folder) / "android/app/src/debug/jniLibs" / abi
        copy(
            self,
            "libVkLayer_khronos_validation.so",
            src=str(src),
            dst=str(dst),
        )
