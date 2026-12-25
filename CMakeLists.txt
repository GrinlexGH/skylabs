cmake_minimum_required(VERSION 4.5)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_COLOR_DIAGNOSTICS ON)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

project(Skylabs HOMEPAGE_URL "https://grinlexstudios.ru" VERSION 2026.0.0 LANGUAGES CXX C)

# Global settings
set(SKYLABS_ROOT_DIR ${CMAKE_CURRENT_SOURCE_DIR})

get_property(IS_MULTI_CONFIG GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
set(SKYLABS_BUILD_DIR "${CMAKE_BINARY_DIR}/built$<$<BOOL:${IS_MULTI_CONFIG}>:/$<CONFIG>>")

if(ANDROID)
    set(SKYLABS_ANDROID_ROOT ${SKYLABS_ROOT_DIR}/android)
    set(SKYLABS_ANDROID_ASSETS_DIR ${SKYLABS_ANDROID_ROOT}/app/src/main/assets)
endif()

set(SKYLABS_NAME ${PROJECT_NAME})
set(SKYLABS_GAME_NAME ${PROJECT_NAME})
set(SKYLABS_COMPANY "Grinlex")
set(SKYLABS_COPYRIGHT "MIT License. Copyright (c) 2025-present ${SKYLABS_COMPANY}")
set(SKYLABS_HOMEPAGE ${CMAKE_PROJECT_HOMEPAGE_URL})
set(SKYLABS_VERSION ${PROJECT_VERSION})
set(SKYLABS_VERSION_MAJOR ${PROJECT_VERSION_MAJOR})
set(SKYLABS_VERSION_MINOR ${PROJECT_VERSION_MINOR})
set(SKYLABS_VERSION_PATCH ${PROJECT_VERSION_PATCH})
set(SKYLABS_VERSION_WORD "Melons")

# CMake defaults
include(GenerateExportHeader)
include(CheckIPOSupported)

check_ipo_supported(RESULT LTO_AVAILABLE)
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION ${LTO_AVAILABLE})
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_DEBUG OFF)

set(CMAKE_POSITION_INDEPENDENT_CODE ON)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_C_VISIBILITY_PRESET hidden)

set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${SKYLABS_BUILD_DIR}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${SKYLABS_BUILD_DIR}/$<IF:$<PLATFORM_ID:Windows>,bin,lib>")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${SKYLABS_BUILD_DIR}/lib")
set(CMAKE_PDB_OUTPUT_DIRECTORY "${SKYLABS_BUILD_DIR}/bin")
set(CMAKE_COMPILE_PDB_OUTPUT_DIRECTORY "${SKYLABS_BUILD_DIR}/lib")

set(CMAKE_INSTALL_RPATH "\$ORIGIN/../lib")

if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set_property(CACHE CMAKE_INSTALL_PREFIX PROPERTY VALUE "${CMAKE_BINARY_DIR}/.install")
endif()

set(CMAKE_DEBUGGER_WORKING_DIRECTORY ${SKYLABS_ROOT_DIR})

if(NOT ANDROID)
    file(MAKE_DIRECTORY "${CMAKE_SOURCE_DIR}/build")
    file(CREATE_LINK
        "${CMAKE_BINARY_DIR}/compile_commands.json"
        "${CMAKE_SOURCE_DIR}/build/compile_commands.json"
        SYMBOLIC
    )
endif()

# Project compiler & linker options
add_library(skylabs_options INTERFACE)
add_library(skylabs::options ALIAS skylabs_options)

set(IS_C_MSVC $<AND:$<COMPILE_LANGUAGE:C>,$<OR:$<C_COMPILER_ID:MSVC>,$<STREQUAL:${CMAKE_C_COMPILER_FRONTEND_VARIANT},MSVC>>>)
set(IS_CXX_MSVC $<AND:$<COMPILE_LANGUAGE:CXX>,$<OR:$<CXX_COMPILER_ID:MSVC>,$<STREQUAL:${CMAKE_CXX_COMPILER_FRONTEND_VARIANT},MSVC>>>)
set(IS_MSVC_LIKE $<OR:${IS_C_MSVC},${IS_CXX_MSVC}>)

set(IS_C_GNU $<AND:$<COMPILE_LANGUAGE:C>,$<C_COMPILER_ID:GNU,Clang,AppleClang>,$<NOT:$<STREQUAL:${CMAKE_C_COMPILER_FRONTEND_VARIANT},MSVC>>>)
set(IS_CXX_GNU $<AND:$<COMPILE_LANGUAGE:CXX>,$<CXX_COMPILER_ID:GNU,Clang,AppleClang>,$<NOT:$<STREQUAL:${CMAKE_CXX_COMPILER_FRONTEND_VARIANT},MSVC>>>)
set(IS_GNU_LIKE $<OR:${IS_C_GNU},${IS_CXX_GNU}>)

set(IS_LLVM_CLANG $<AND:$<PLATFORM_ID:Windows>,$<OR:$<AND:$<COMPILE_LANGUAGE:C>,$<C_COMPILER_ID:Clang>,$<STREQUAL:${CMAKE_C_COMPILER_FRONTEND_VARIANT},GNU>>,$<AND:$<COMPILE_LANGUAGE:CXX>,$<CXX_COMPILER_ID:Clang>,$<STREQUAL:${CMAKE_CXX_COMPILER_FRONTEND_VARIANT},GNU>>>>)
set(IS_LTO_ENABLED $<AND:$<NOT:$<CONFIG:Debug>>,$<BOOL:${LTO_AVAILABLE}>>)

# Disable C4251 because this project is using one runtime
# Disable C4324 because I know what alignas is doing
target_compile_options(skylabs_options INTERFACE
    "$<$<BOOL:${IS_GNU_LIKE}>:-Wall;-Wextra;-Wpedantic>"
    "$<$<BOOL:${IS_LLVM_CLANG}>:-fansi-escape-codes;-fcolor-diagnostics>"
    "$<$<BOOL:${IS_MSVC_LIKE}>:/utf-8;/Zc:__cplusplus;/Zc:inline;/W4;/wd4251;/wd4324>"
    "$<$<AND:${IS_LTO_ENABLED},${IS_MSVC_LIKE}>:/Gy;/Gw>"
    "$<$<AND:${IS_LTO_ENABLED},$<COMPILE_LANG_AND_ID:CXX,MSVC>,$<VERSION_GREATER_EQUAL:${CMAKE_CXX_COMPILER_VERSION},19.35>>:/Zc:checkGwOdr>"
)

# Disable missing .pdb file warning
target_link_options(skylabs_options INTERFACE
    "$<$<OR:$<LINK_LANG_AND_ID:C,MSVC>,$<LINK_LANG_AND_ID:CXX,MSVC>>:/ignore:4099>"
)

target_compile_definitions(skylabs_options INTERFACE
    "$<$<OR:$<CONFIG:Debug>,$<CONFIG:RelWithDebInfo>>:DEBUG>"

    "$<$<PLATFORM_ID:Windows>:PLATFORM_WINDOWS;UNICODE;_UNICODE;NOMINMAX=1>"
    "$<$<PLATFORM_ID:Linux>:PLATFORM_LINUX;_XOPEN_SOURCE=700>"
    "$<$<PLATFORM_ID:Darwin>:PLATFORM_APPLE>"
    "$<$<PLATFORM_ID:Android>:PLATFORM_ANDROID>"

    "$<$<OR:$<COMPILE_LANG_AND_ID:C,MSVC>,$<COMPILE_LANG_AND_ID:CXX,MSVC>>:COMPILER_MSVC>"
    "$<$<OR:$<COMPILE_LANG_AND_ID:C,GNU>,$<COMPILE_LANG_AND_ID:CXX,GNU>>:COMPILER_GCC>"
    "$<$<OR:$<COMPILE_LANG_AND_ID:C,Clang,AppleClang>,$<COMPILE_LANG_AND_ID:CXX,Clang,AppleClang>>:COMPILER_CLANG>"

    "$<$<EQUAL:${CMAKE_SIZEOF_VOID_P},8>:ARCH_64>"
    "$<$<EQUAL:${CMAKE_SIZEOF_VOID_P},4>:ARCH_32>"
)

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

function(skylabs_install_directories target_name)
    set(oneValueArgs DESTINATION)
    set(multiValueArgs DIRECTORIES)
    cmake_parse_arguments(ARG "" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

    install(DIRECTORY ${ARG_DIRECTORIES} DESTINATION ${ARG_DESTINATION})

    if(ANDROID)
        foreach(dir ${ARG_DIRECTORIES})
            string(REGEX MATCH "/$" has_trailing_slash "${dir}")
            if(has_trailing_slash)
                set(dst "${SKYLABS_ANDROID_ASSETS_DIR}/${ARG_DESTINATION}")
            else()
                cmake_path(GET dir FILENAME dir_name)
                set(dst "${SKYLABS_ANDROID_ASSETS_DIR}/${ARG_DESTINATION}/${dir_name}")
            endif()
            add_custom_command(TARGET ${target_name} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E make_directory "${dst}"
                COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
                    -t "${dst}" "${dir}"
            )
        endforeach()
    endif()
endfunction()

# Third party libraries
if(ANDROID)
    # Android Studio CIDR fails Gradle sync on target_precompile_headers
    # https://issuetracker.google.com/issues/187448826
    set(CMAKE_DISABLE_PRECOMPILE_HEADERS ON)

    # Search libraries not only in NDK, but in the system
    set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE BOTH)
    set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM BOTH)
    set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY BOTH)
    set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE BOTH)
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

target_compile_definitions(glm::glm INTERFACE
    GLM_FORCE_DEPTH_ZERO_TO_ONE=1
    GLM_ENABLE_EXPERIMENTAL=1
)

target_compile_definitions(Vulkan::Headers INTERFACE
    VK_NO_PROTOTYPES=1
    VULKAN_HPP_ENABLE_DYNAMIC_LOADER_TOOL=0
    VULKAN_HPP_TYPESAFE_CONVERSION=1
    VULKAN_HPP_USE_STD_EXPECTED=1
)

# Skylabs
add_subdirectory(skylabs)

# Install assets & runtime dependencies
install(DIRECTORY ${SKYLABS_ROOT_DIR}/assets DESTINATION .)

if(NOT CMAKE_CROSSCOMPILING)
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
            "C:[\\\\/][Ww][Ii][Nn][Dd][Oo][Ww][Ss][\\\\/].*"
        POST_INCLUDE_REGEXES
            "[Vv][Cc][Rr][Uu][Nn][Tt][Ii][Mm][Ee].*" "[Mm][Ss][Vv][Cc][Pp].*"
            "[Cc][Oo][Nn][Cc][Rr][Tt].*" "[Uu][Cc][Rr][Tt][Bb][Aa][Ss][Ee].*"
            "[\\\\/]libc\\+\\+\\.so\\..*" "[\\\\/]libc\\+\\+abi\\.so\\..*"
        RUNTIME DESTINATION bin
        LIBRARY DESTINATION lib
    )
endif()

# CPack
set(CPACK_VERBATIM_VARIABLES ON)
set(CPACK_PACKAGE_NAME "${SKYLABS_NAME}")
set(CPACK_PACKAGE_VENDOR "${SKYLABS_COMPANY}")
set(CPACK_PACKAGE_VERSION "${SKYLABS_VERSION}")
set(CPACK_PACKAGE_HOMEPAGE_URL "${SKYLABS_HOMEPAGE}")
set(CPACK_PACKAGE_DIRECTORY "${CMAKE_BINARY_DIR}/packages")

if(WIN32)
    set(CPACK_GENERATOR "ZIP")
else()
    set(CPACK_GENERATOR "TGZ")
endif()

include(CPack)
