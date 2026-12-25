cmake_minimum_required(VERSION 4.5)

project(Skylabs HOMEPAGE_URL "https://grinlexstudios.ru" VERSION 2026.0.0 LANGUAGES CXX C)
include("${PROJECT_SOURCE_DIR}/cmake/ColorDiagnosticsFix.cmake")

# Project metadata
set(SKYLABS_ROOT_DIR "${PROJECT_SOURCE_DIR}")
set(SKYLABS_GAME_NAME "${PROJECT_NAME}")
set(SKYLABS_COMPANY "Grinlex")
set(SKYLABS_COPYRIGHT "MIT License. Copyright (c) 2025-present ${SKYLABS_COMPANY}")
set(SKYLABS_VERSION_WORD "Melons")

if(ANDROID)
    set(SKYLABS_ANDROID_ASSETS_DIR
        "${PROJECT_SOURCE_DIR}/android/app/src/main/assets"
        CACHE PATH "Directory for generated Android assets"
    )
endif()

# Project build defaults
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_C_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)

include(CheckIPOSupported)
check_ipo_supported(RESULT LTO_AVAILABLE)
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION "${LTO_AVAILABLE}")
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_DEBUG OFF)

# Output layout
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

if(APPLE)
    set(CMAKE_INSTALL_RPATH "@loader_path/../lib")
elseif(LINUX)
    set(CMAKE_INSTALL_RPATH "\$ORIGIN/../lib")
endif()

# Development environment defaults
set(CMAKE_EXPORT_COMPILE_COMMANDS ON CACHE BOOL "")
set(CMAKE_COLOR_DIAGNOSTICS ON CACHE BOOL "")
set(CMAKE_DEBUGGER_WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}" CACHE PATH "")
if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set_property(CACHE CMAKE_INSTALL_PREFIX PROPERTY VALUE "${CMAKE_BINARY_DIR}/.install")
endif()

if(NOT ANDROID AND CMAKE_GENERATOR MATCHES "Ninja|Makefiles")
    set(_cc_link_dir "${PROJECT_SOURCE_DIR}/build")
    if(NOT CMAKE_BINARY_DIR STREQUAL _cc_link_dir)
        file(MAKE_DIRECTORY "${_cc_link_dir}")
        file(CREATE_LINK
            "${CMAKE_BINARY_DIR}/compile_commands.json"
            "${_cc_link_dir}/compile_commands.json"
            RESULT _cc_link_err
            SYMBOLIC
        )
    endif()
    unset(_cc_link_dir)
    unset(_cc_link_err)
endif()

# Project compiler & linker options
add_library(skylabs_options INTERFACE)
add_library(skylabs::options ALIAS skylabs_options)

target_compile_features(skylabs_options INTERFACE cxx_std_23 c_std_17)

set(_is_msvc_like "$<OR:$<AND:$<COMPILE_LANGUAGE:C>,$<C_COMPILER_FRONTEND_VARIANT:MSVC>>,$<AND:$<COMPILE_LANGUAGE:CXX>,$<CXX_COMPILER_FRONTEND_VARIANT:MSVC>>>")
set(_is_gnu_like "$<OR:$<AND:$<COMPILE_LANGUAGE:C>,$<C_COMPILER_FRONTEND_VARIANT:GNU>>,$<AND:$<COMPILE_LANGUAGE:CXX>,$<CXX_COMPILER_FRONTEND_VARIANT:GNU>>>")
set(_is_msvc_link "$<OR:$<AND:$<LINK_LANGUAGE:C>,$<C_COMPILER_LINKER_ID:MSVC>>,$<AND:$<LINK_LANGUAGE:CXX>,$<CXX_COMPILER_LINKER_ID:MSVC>>>")
set(_is_cxx_msvc "$<COMPILE_LANG_AND_ID:CXX,MSVC>")
set(_is_not_debug "$<NOT:$<CONFIG:Debug>>")

# Disable C4251 because this project is using one runtime
# Disable C4324 because I know what alignas is doing
target_compile_options(skylabs_options INTERFACE
    "$<${_is_gnu_like}:-Wall;-Wextra;-Wpedantic>"
    "$<${_is_msvc_like}:/utf-8;/W4;/wd4251;/wd4324>"
    "$<${_is_cxx_msvc}:/Zc:__cplusplus;/Zc:inline>"
    "$<$<AND:${_is_not_debug},${_is_msvc_like}>:/Gy;/Gw>"
    "$<$<AND:${_is_not_debug},${_is_cxx_msvc}>:/Zc:checkGwOdr>"
)

# Disable missing .pdb file warning
target_link_options(skylabs_options INTERFACE
    "$<${_is_msvc_link}:LINKER:/ignore:4099>"
)

unset(_is_msvc_like)
unset(_is_gnu_like)
unset(_is_msvc_link)
unset(_is_cxx_msvc)
unset(_is_not_debug)

target_compile_definitions(skylabs_options INTERFACE
    "$<$<CONFIG:Debug>:DEBUG>"

    "$<$<OR:$<COMPILE_LANG_AND_ID:C,MSVC>,$<COMPILE_LANG_AND_ID:CXX,MSVC>>:COMPILER_MSVC>"
    "$<$<OR:$<COMPILE_LANG_AND_ID:C,GNU>,$<COMPILE_LANG_AND_ID:CXX,GNU>>:COMPILER_GCC>"
    "$<$<OR:$<COMPILE_LANG_AND_ID:C,Clang,AppleClang>,$<COMPILE_LANG_AND_ID:CXX,Clang,AppleClang>>:COMPILER_CLANG>"

    # Third-party library configuration
    GLM_FORCE_DEPTH_ZERO_TO_ONE=1
    GLM_ENABLE_EXPERIMENTAL=1
    VK_NO_PROTOTYPES=1
    VULKAN_HPP_ENABLE_DYNAMIC_LOADER_TOOL=0
    VULKAN_HPP_TYPESAFE_CONVERSION=1
    VULKAN_HPP_USE_STD_EXPECTED=1
)

if(WIN32)
    target_compile_definitions(skylabs_options INTERFACE PLATFORM_WINDOWS UNICODE _UNICODE NOMINMAX)
elseif(ANDROID)
    target_compile_definitions(skylabs_options INTERFACE PLATFORM_ANDROID)
elseif(APPLE)
    target_compile_definitions(skylabs_options INTERFACE PLATFORM_APPLE)
elseif(LINUX)
    target_compile_definitions(skylabs_options INTERFACE
        PLATFORM_LINUX
        "$<$<COMPILE_LANGUAGE:C>:_XOPEN_SOURCE=700>"
    )
endif()

if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    target_compile_definitions(skylabs_options INTERFACE ARCH_64)
elseif(CMAKE_SIZEOF_VOID_P EQUAL 4)
    target_compile_definitions(skylabs_options INTERFACE ARCH_32)
endif()

# Helpers
function(skylabs_copy_runtime_dlls target_name)
    if(WIN32)
        add_custom_command(TARGET ${target_name} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                -t "$<TARGET_FILE_DIR:${target_name}>" $<TARGET_RUNTIME_DLLS:${target_name}>
            COMMAND_EXPAND_LISTS
        )
    endif()
endfunction()

# Third-party dependencies
if(ANDROID)
    # Android Studio CIDR fails Gradle sync on target_precompile_headers
    # https://issuetracker.google.com/issues/187448826
    set(CMAKE_DISABLE_PRECOMPILE_HEADERS ON)
    set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE BOTH)
    set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM BOTH)
endif()

find_package(fmt CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(SDL3 CONFIG REQUIRED)
find_package(SDL3_image CONFIG REQUIRED)
find_package(slang CONFIG REQUIRED)
find_package(Tracy CONFIG REQUIRED)
find_package(vk-bootstrap CONFIG REQUIRED)
find_package(VulkanHeaders CONFIG REQUIRED)
find_package(VulkanMemoryAllocator CONFIG REQUIRED)
find_package(VulkanMemoryAllocator-Hpp CONFIG REQUIRED)

# Forces the use of angle brackets for SDL includes
# https://github.com/libsdl-org/SDL/issues/16907
set_property(TARGET SDL3::Headers PROPERTY SYSTEM TRUE)

# Project targets
add_subdirectory(skylabs)

# Install & packaging
install(DIRECTORY "${PROJECT_SOURCE_DIR}/assets" DESTINATION .)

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

set(CPACK_VERBATIM_VARIABLES ON)
set(CPACK_PACKAGE_VENDOR "${SKYLABS_COMPANY}")
set(CPACK_PACKAGE_DIRECTORY "${CMAKE_BINARY_DIR}/packages")

if(WIN32)
    set(CPACK_GENERATOR "ZIP")
else()
    set(CPACK_GENERATOR "TGZ")
endif()

include(CPack)
