# Decisions
In this file, I'll be describing the issues and topics I encountered while writing this project.

## Table of Contents
1. [Build Configurations](#build-configurations)
2. [Third-Party Libraries](#third-party-libraries)
   - [Git Submodules](#git-submodules)
   - [Pre-Building](#pre-building)
3. [Conan](#conan)
   - [Building From Scratch](#building-from-scratch)
   - [Missing `.pdb` Files](#missing-pdb-files)
   - [ConanCenter](#conancenter)
   - [Local Recipe Index](#local-recipe-index)
   - [Artifactory Server](#artifactory-server)
4. [CMake Structure](#cmake-structure)
5. [Debugging And Launching](#debugging-and-launching)
   - [Local Debugging](#local-debugging)
   - [CMake Install](#cmake-install)
6. [Android](#android)
   - [SDL Android Project](#sdl-android-project)
   - [Custom Conan Gradle Task](#custom-conan-gradle-task)
   - [Validation Layers And Generated Assets](#validation-layers-and-generated-assets)
   - [CMAKE_FIND_ROOT_PATH_MODE_XXXXXXX](#cmake_find_root_path_mode_xxxxxxx)
   - [Android Studio Project Detection](#android-studio-project-detection)
7. [Why C17](#why-c17)
8. [C++ Named Modules](#c-named-modules)


## Build Configurations

To ensure the codebase stays portable, I needed a reliable way to compile Skylabs with multiple
compilers and configurations.

Initially, I was using [VS Code CMake kits](https://gist.github.com/GrinlexGH/cffbe9727b7183d7044e2c4af378ffd2). CMake kits are great for quick prototyping: they automatically detect local compilers, map executable paths, and seamlessly integrate into VS Code. But they only work in VS Code, so they cannot be easily shared across different IDEs or CI/CD pipelines.

CMake 3.19 added **CMake Presets**:
* `CMakePresets.json` defines generic project presets (generators, build directories, flags).
* `CMakeUserPresets.json` (gitignored) allows overriding local toolchain and compiler paths.

But unfortunately JSON configuration files quickly become bloated, although I personally am not picky about syntax. This eventually led me to look for a cleaner solution, which I found in **Conan profiles**.

## Third-Party Libraries

This is perhaps one of the most painful topics for C/C++. I used several methods in developing Skylabs.

### Git Submodules

The simplest way to include dependencies is adding them as Git submodules and bringing them into the build system using `add_subdirectory()`.

But this approach has several significant drawbacks:
* **IDE Clutter:** Every third-party library injects its own targets and source trees into the Visual Studio solution.
* **Increased Build Time:** Dependencies are compiled alongside your main project every time.
* **Cache Invalidation:** Whenever the CMake cache is wiped or regenerated, all external dependencies have to be rebuilt from scratch.

### Pre-Building

To avoid constant recompilation, a cleaner strategy is compiling dependencies separately, installing them into system via `cmake --install`, and referencing them in the main project using `find_package()`.

To automate this pipeline, I built a custom tool called [Deps](https://github.com/GrinlexGH/deps). But soon I realized that I was reinventing **Conan**.

## Conan

Conan neatly solves both problems discussed above:
1. **Dependency Management:** It fetches or builds binaries once, caches them globally, and generates CMake target integration automatically.
2. **Clean Build Profiles:** Conan profiles replace bloated `CMakePresets.json` setup with clean, declarative TOML configuration files specifying compiler versions, standard libraries, architectures, and build types.

It turned out to be the perfect solution.

### Building From Scratch

As I studied Conan, I realized that **it's best to compile libraries from scratch**. The first four paragraphs of [this](https://docs.conan.io/2/examples/dev_flow/debug/step_into_dependencies.html) article explain why. These include an `_ITERATOR_DEBUG_LEVEL` mismatch error and ABI incompatibility between `MinGW` and `MSVC`.

### Missing `.pdb` Files

Another important debugging detail is handling MSVC `.pdb` files. By default, some libraries do not install their `.pdb` files into the package, causing MSVC to generate annoying warnings. To fix this, I set up a hook in the Conan config that automatically finds and copies the missing `.pdb` files into the final package folder (see [`BUILD.md`](./BUILD.md#missing-pdb-files))

### ConanCenter

I encountered several issues with the default **ConanCenter** recipes:
* **Slow updates:** New library versions often take a while to be merged.
* **Build system bugs:** For example, Boost's `b2` build system mistakenly recognizes MinGW's Clang as `clang-cl`, setting the wrong compilation options.
* **Outdated dependencies:** The SDL recipe required an old version of CMake that lacked a necessary generator for my setup.
* **Missing recipes:** Critical libraries for my stack, such as the Slang shader compiler, Steamworks SDK, and Vulkan validation layers for Android, were completely missing.

[Turned out](https://github.com/conan-io/conan/issues/20155#issuecomment-4913977776) that recipes in ConanCenter are contributed with common defaults and can't cover all possible variabilities.

So I found the solution in a **local recipe index**.

### Local Recipe Index

I decided to host my own [local recipe index](https://docs.conan.io/2/devops/devops_local_recipes_index.html). It contains [recipes](../conan/conan-recipes/recipes) that have been rewritten and updated immediately when a new version of the library is released.

I even wrote a custom Telegram bot which automatically monitors releases for these libraries. (The bot is currently sitting in a private repository as the code is still a bit too raw).

For the actual remote-registration command, see [`BUILD.md`](./BUILD.md#one-time-setup).

### Artifactory Server

To avoid recompiling on my laptop and PC every time, I've set up my own [Artifactory server](https://docs.conan.io/2/tutorial/conan_repositories/setting_up_conan_remotes/artifactory/artifactory_ce_cpp.html). It's configured like a regular Docker server.

It works very poorly on NTFS, and the built-in Derby database sometimes prevents it from starting correctly when the server is suddenly shut down.

To fix all this, I use PostgreSQL as a separate Docker service, install the server on a BTRFS partition on my laptop with CachyOS.

I haven't been using it lately because that fucking Java eats up all the RAM, and besides, I don't need to recompile dependencies all that often.

## CMake Structure

Earlier versions of the build system relied on custom wrapper functions (`skylabs_configure_target`, `skylabs_target_setup_ide`, `skylabs_target_setup_install`, `skylabs_install_directories`) and global `add_compile_options()` / `add_compile_definitions()` calls. Over time, that turned into a miniature meta-build framework that hid what each target actually did.

The guiding rule now is to keep the build simple and idiomatic - use CMake, Conan, and Gradle as intended instead of wrapping them in custom abstractions (YAGNI):

* **No god-functions:** Configure each target directly in its own `CMakeLists.txt` instead of hiding logic behind mega-wrappers.
* **Target-oriented CMake:** Put shared flags, definitions, and standards in `skylabs::options` (`INTERFACE` target), not global `add_compile_*()` calls or mutated third-party targets.
* **Minimal splitting:** Keep build logic in `CMakeLists.txt`, and only move isolated toolchains or workarounds into [`cmake/`](../cmake).

## Debugging And Launching

Once the project compiles successfully, you need to run and debug it. The operating system needs to locate all shared libraries, and the executable needs to find its assets.

### Local Debugging

Initially, I tried various hacky workarounds to handle DLLs: manual copy scripts, `file(GET_RUNTIME_DEPENDENCIES)`, [`cmake --install`](https://stackoverflow.com/a/75065206/16793487), and a large `skylabs_configure_target` wrapper.

In the end, CMake's built-in output directory variables handle almost everything cleanly without custom target wrappers:

```cmake
get_property(IS_MULTI_CONFIG GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(IS_MULTI_CONFIG)
    set(SKYLABS_BUILD_DIR "${CMAKE_BINARY_DIR}/built/$<CONFIG>")
else()
    set(SKYLABS_BUILD_DIR "${CMAKE_BINARY_DIR}/built")
endif()

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${SKYLABS_BUILD_DIR}/bin")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${SKYLABS_BUILD_DIR}/lib")
set(CMAKE_PDB_OUTPUT_DIRECTORY "${SKYLABS_BUILD_DIR}/bin")
set(CMAKE_COMPILE_PDB_OUTPUT_DIRECTORY "${SKYLABS_BUILD_DIR}/lib")

if(WIN32)
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${SKYLABS_BUILD_DIR}/bin")
else()
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${SKYLABS_BUILD_DIR}/lib")
endif()
```

On Windows, shared libraries must sit next to `engine.dll` inside `bin/`. CMake's [`$<TARGET_RUNTIME_DLLS>`](https://cmake.org/cmake/help/latest/manual/cmake-generator-expressions.7.html#genex:TARGET_RUNTIME_DLLS) generator expression handles this in a single small helper (`skylabs_copy_runtime_dlls`):

```cmake
function(skylabs_copy_runtime_dlls target_name)
    if(WIN32)
        add_custom_command(TARGET ${target_name} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                -t "$<TARGET_FILE_DIR:${target_name}>" $<TARGET_RUNTIME_DLLS:${target_name}>
            COMMAND_EXPAND_LISTS
        )
    endif()
endfunction()
```

On Linux and macOS, copying is unnecessary because CMake embeds build-tree [`RPATH`](https://cmake.org/cmake/help/latest/prop_tgt/BUILD_RPATH.html#prop_tgt:BUILD_RPATH) automatically.

To let the debugger find game assets directly in the repository without copying them on every build, `CMAKE_DEBUGGER_WORKING_DIRECTORY` is defaulted to the repository root in `CMakeLists.txt`.

### CMake Install

For creating portable standalone builds and `CPack` archives, CMake handles runtime bundling natively via two built-in mechanisms:

1. **`include(InstallRequiredSystemLibraries)`** - automatically finds and installs compiler redistributable runtime libraries (such as MSVC `vcruntime*` / `msvcp*` / `concrt*`) into `bin` on Windows and `lib` elsewhere.
2. **A single shared `RUNTIME_DEPENDENCY_SET`** (`skylabs_deps`) - `engine` and `launcher` attach themselves to `skylabs_deps` in their `install(TARGETS ...)`, and the root `CMakeLists.txt` resolves and installs all non-system runtime dependencies once:

```cmake
if(NOT CMAKE_CROSSCOMPILING)
    include(InstallRequiredSystemLibraries)

    set(runtime_lookup_directories "")
    if(WIN32)
        cmake_path(GET CMAKE_CXX_COMPILER PARENT_PATH cxx_compiler_bin_dir)
        cmake_path(GET CMAKE_C_COMPILER PARENT_PATH c_compiler_bin_dir)
        list(APPEND runtime_lookup_directories
            ${CONAN_RUNTIME_LIB_DIRS}
            "${cxx_compiler_bin_dir}"
            "${c_compiler_bin_dir}"
            "${SKYLABS_BUILD_DIR}/bin"
            "${SKYLABS_BUILD_DIR}/lib"
        )
        list(REMOVE_DUPLICATES runtime_lookup_directories)
    endif()

    install(RUNTIME_DEPENDENCY_SET skylabs_deps
        DIRECTORIES ${runtime_lookup_directories}
        PRE_EXCLUDE_REGEXES
            "api-ms-win-.*" "ext-ms-.*"
            "libc\\.so\\..*" "libgcc_s\\.so\\..*" "libm\\.so\\..*" "libstdc\\+\\+\\.so\\..*"
        POST_EXCLUDE_REGEXES
            "^/lib.*" "^/usr/lib.*"
            "^[A-Za-z]:[\\\\/][Ww][Ii][Nn][Dd][Oo][Ww][Ss][\\\\/].*"
        POST_INCLUDE_REGEXES
            "[\\\\/]libc\\+\\+\\.so\\..*" "[\\\\/]libc\\+\\+abi\\.so\\..*"
        RUNTIME DESTINATION bin
        LIBRARY DESTINATION lib
    )
endif()
```

To make installed binaries locate their libraries via relative paths:

```cmake
if(APPLE)
    set(CMAKE_INSTALL_RPATH "@loader_path/../lib")
elseif(LINUX)
    set(CMAKE_INSTALL_RPATH "\$ORIGIN/../lib")
endif()
```

Each target installs its own optional `.pdb` on MSVC (`install(FILES $<TARGET_PDB_FILE:...> ... OPTIONAL)`), assets are installed from the root (`install(DIRECTORY "${PROJECT_SOURCE_DIR}/assets" DESTINATION .)`), and compiled shaders are installed directly from [`skylabs/shaders/CMakeLists.txt`](../skylabs/shaders/CMakeLists.txt).

## Android

I wasn't originally planning on supporting Android, but I had nothing better to do at my grandma's, so I decided to do it.

### SDL Android Project

Since I use Conan with my custom recipes, I initially created a symlink to the SDL's Java source code in my Android project. This turned out to be ineffective, as there are files like `AndroidManifest.xml` that the user must override, but they are also updated by the library.

So I decided to simply move the Android project to a submodule and manually update SDL.

### Custom Conan Gradle Task

The Gradle task written [here](https://docs.conan.io/2/examples/cross_build/android/android_studio.html#build-gradle) is complete naive crap.

I [wrote](../android/app/build.gradle.kts) my own `ConanInstallTask` that automatically detects the NDK's Clang version from `AndroidVersion.txt`, and hooks directly into AGP's per-ABI `configureCMake*` tasks.

### Validation Layers And Generated Assets

* **Vulkan Validation Layers:** Copied by [`conanfile.py`](../conanfile.py) in `Debug` only into `android/app/src/debug/jniLibs/<abi>/`, so AGP excludes them from Release APKs automatically.
* **Compiled Shaders:** Compiled directly into Gradle's `build/generated/assets/shaders` (via `-DSKYLABS_ANDROID_ASSETS_DIR`), keeping `src/main/assets` clean without extra copy steps.

### CMAKE_FIND_ROOT_PATH_MODE_XXXXXXX

By default, the Android NDK toolchain sets all `CMAKE_FIND_ROOT_PATH_MODE_*` variables to `ONLY`. To let CMake find Conan packages (`CMakeConfigDeps`) and host build tools like `slangc` without risking host Linux libraries or headers leaking into Android builds, only `PACKAGE` and `PROGRAM` are relaxed to `BOTH`:

```cmake
if(ANDROID)
    set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE BOTH)
    set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM BOTH)
endif()
```

## Why C17

C23 support is very weak, especially for MSVC. Moreover, features like `auto` or `nullptr` can very easily trigger false positives in Clang-Tidy.

## C++ Named Modules

Since I love everything new, I want to add support for C++ named modules in the future.

With the release of CMake 4.5.0 in November 2026, non-experimental support for `import std` and module support for imported targets appeared. It would seem that we can go and implement the modules right now, but there are still several big problems regarding them.

Firstly, on Windows clangd with `--experimental-modules-support` is very slow. So much so that it is impossible to use it.

Secondly, Android NDK uses Clang 21 with broken paths to standard modules, as well as a critical problem described [here](https://github.com/android/ndk/issues/2119). Also on Windows, standard modules in the NDK are completely absent, which makes compilation completely impossible.

It is also worth mentioning that the modules only work with the Ninja generator. But this is not such a big problem, since Ninja is compatible with all compilers that this project uses.

As a result, I'm waiting for LLVM and Google to fix these two problems, because with them it is impossible to conveniently and happily develop this project (24.12.2026)
