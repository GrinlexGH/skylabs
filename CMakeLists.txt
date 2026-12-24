cmake_minimum_required(VERSION 4.5)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_COLOR_DIAGNOSTICS ON)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

project(Skylabs HOMEPAGE_URL "https://grinlexstudios.ru" VERSION 2026.0.0 LANGUAGES CXX C)

# Global settings
set(SKYLABS_ROOT_DIR ${CMAKE_CURRENT_SOURCE_DIR})

if(ANDROID)
    set(SKYLABS_ANDROID_ROOT ${SKYLABS_ROOT_DIR}/android)
    set(SKYLABS_ANDROID_ASSETS_DIR ${SKYLABS_ANDROID_ROOT}/app/src/main/assets)
    set(SKYLABS_ANDROID_JNILIBS_DIR ${SKYLABS_ANDROID_ROOT}/app/src/main/jniLibs/${ANDROID_ABI})
endif()

get_property(IS_MULTI_CONFIG GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
set(SKYLABS_BUILD_DIR ${CMAKE_BINARY_DIR}/built/$<$<BOOL:${IS_MULTI_CONFIG}>:$<CONFIG>/>)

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

# CMake options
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

set(CMAKE_INSTALL_RPATH "\$ORIGIN/../lib")

set(CMAKE_DEBUGGER_WORKING_DIRECTORY ${SKYLABS_ROOT_DIR})

if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set_property(CACHE CMAKE_INSTALL_PREFIX PROPERTY VALUE "${CMAKE_BINARY_DIR}/.install")
endif()

set(IS_LANG_CCXX $<OR:$<COMPILE_LANGUAGE:CXX>,$<COMPILE_LANGUAGE:C>>)
set(IS_GNU_LIKE $<OR:$<CXX_COMPILER_ID:GNU>,$<CXX_COMPILER_ID:Clang>,$<CXX_COMPILER_ID:AppleClang>>)
set(IS_MSVC_LIKE $<OR:$<CXX_COMPILER_ID:MSVC>,$<STREQUAL:${CMAKE_CXX_COMPILER_FRONTEND_VARIANT},MSVC>>)
set(IS_LLVM_CLANG $<AND:$<PLATFORM_ID:Windows>,$<CXX_COMPILER_ID:Clang>,$<STREQUAL:${CMAKE_CXX_COMPILER_FRONTEND_VARIANT},GNU>>)
set(IS_LTO_ENABLED $<AND:$<NOT:$<CONFIG:Debug>>,$<BOOL:${LTO_AVAILABLE}>>)

# Disable C4251 because this project is using one runtime
# Disable C4324 because I know what alignas is doing
add_compile_options(
    "$<$<AND:${IS_LANG_CCXX},${IS_GNU_LIKE}>:-Wall;-Wextra;-Wpedantic>"
    "$<$<AND:${IS_LANG_CCXX},${IS_LLVM_CLANG}>:-fansi-escape-codes;-fcolor-diagnostics>"
    "$<$<AND:${IS_LANG_CCXX},${IS_MSVC_LIKE}>:/utf-8;/Zc:__cplusplus;/Zc:inline;/W4;/wd4251;/wd4324>"
    "$<$<AND:${IS_LANG_CCXX},${IS_LTO_ENABLED},${IS_MSVC_LIKE}>:/Gy;/Gw>"
    "$<$<AND:${IS_LANG_CCXX},${IS_LTO_ENABLED},$<CXX_COMPILER_ID:MSVC>,$<VERSION_GREATER_EQUAL:${CMAKE_CXX_COMPILER_VERSION},19.35>>:/Zc:checkGwOdr>"
)

# Disable missing .pdb file warning
add_link_options(
    "$<$<AND:${IS_LANG_CCXX},$<CXX_COMPILER_ID:MSVC>>:/ignore:4099>"
)

add_compile_definitions(
    "$<$<OR:$<CONFIG:Debug>,$<CONFIG:RelWithDebInfo>>:DEBUG>"

    "$<$<PLATFORM_ID:Windows>:PLATFORM_WINDOWS;UNICODE;_UNICODE>"
    "$<$<PLATFORM_ID:Linux>:PLATFORM_LINUX;_XOPEN_SOURCE=700>"
    "$<$<PLATFORM_ID:Darwin>:PLATFORM_APPLE>"
    "$<$<PLATFORM_ID:Android>:PLATFORM_ANDROID>"

    "$<$<CXX_COMPILER_ID:MSVC>:COMPILER_MSVC>"
    "$<$<CXX_COMPILER_ID:GNU>:COMPILER_GCC>"
    "$<$<CXX_COMPILER_ID:Clang>:COMPILER_CLANG>"
    "$<$<CXX_COMPILER_ID:AppleClang>:COMPILER_CLANG>"

    "$<$<EQUAL:${CMAKE_SIZEOF_VOID_P},8>:ARCH_64>"
    "$<$<EQUAL:${CMAKE_SIZEOF_VOID_P},4>:ARCH_32>"

    "NOMINMAX=1"
    "GLM_FORCE_DEPTH_ZERO_TO_ONE=1"
    "GLM_ENABLE_EXPERIMENTAL=1"
    "VULKAN_HPP_ENABLE_DYNAMIC_LOADER_TOOL=0"
    "VULKAN_HPP_TYPESAFE_CONVERSION=1"
    "VULKAN_HPP_USE_STD_EXPECTED=1"
    "VK_NO_PROTOTYPES=1"
)

# skylabs_target_setup_ide(<target>
#     [VS_STARTUP]
# )
#
# Organizes a target's files into IDE folders (Visual Studio, Xcode, etc.).
#
# Collects the target's SOURCES, the default HEADER_SET and the default
# SOURCE_SET, then groups them as follows:
#   - Files located under the target's source directory are grouped by their
#     directory structure under "Sources".
#   - Files located outside the target's source directory are placed under
#     "External".
#   - Files from a file set named "generated" (header or source) are placed
#     under "Generated".
#
# Parameters:
#   VS_STARTUP                  Set target as Visual Studio default startup project
function(skylabs_target_setup_ide target_name)
    set(options VS_STARTUP)
    cmake_parse_arguments(ARG "${options}" "" "" ${ARGN})

    set(all_files "")
    get_target_property(legacy_sources ${target_name} SOURCES)
    if(legacy_sources)
        list(APPEND all_files ${legacy_sources})
    endif()

    get_target_property(header_files ${target_name} HEADER_SET)
    if(header_files)
        list(APPEND all_files ${header_files})
    endif()

    get_target_property(source_files ${target_name} SOURCE_SET)
    if(source_files)
        list(APPEND all_files ${source_files})
    endif()

    if(all_files)
        list(REMOVE_DUPLICATES all_files)
    endif()

    get_target_property(target_source_dir ${target_name} SOURCE_DIR)

    set(in_tree_files "")
    set(external_files "")
    foreach(file ${all_files})
        cmake_path(ABSOLUTE_PATH file BASE_DIRECTORY "${target_source_dir}" NORMALIZE OUTPUT_VARIABLE abs_file)
        cmake_path(IS_PREFIX target_source_dir "${abs_file}" NORMALIZE is_in_tree)
        if(is_in_tree)
            list(APPEND in_tree_files "${file}")
        else()
            list(APPEND external_files "${file}")
        endif()
    endforeach()

    if(in_tree_files)
        source_group(TREE ${target_source_dir} PREFIX "Sources" FILES ${in_tree_files})
    endif()

    if(external_files)
        source_group("External" FILES ${external_files})
    endif()

    get_target_property(header_sets ${target_name} HEADER_SETS)
    if("generated" IN_LIST header_sets)
        get_target_property(generated_files ${target_name} HEADER_SET_generated)
        source_group("Generated" FILES ${generated_files})
    endif()

    get_target_property(source_sets ${target_name} SOURCE_SETS)
    if("generated" IN_LIST source_sets)
        get_target_property(generated_files ${target_name} SOURCE_SET_generated)
        source_group("Generated" FILES ${generated_files})
    endif()

    get_target_property(target_type ${target_name} TYPE)
    if(ARG_VS_STARTUP AND ("${target_type}" STREQUAL "EXECUTABLE") AND (CMAKE_GENERATOR MATCHES "Visual Studio .*"))
        set_property(DIRECTORY ${PROJECT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT ${target_name})
    endif()
endfunction()

# skylabs_target_setup_install(<target>
#     [RUNTIME_DESTINATION <path>]
#     [ARCHIVE_DESTINATION <path>]
#     [LIBRARY_DESTINATION <path>]
#     [RUNTIME_PLUGINS <targets>...]
# )
#
# Configures build output locations and installation rules for a target.
#
# Build step:
#   - Redirects runtime, archive, library, PDB and compile-PDB outputs into
#     SKYLABS_BUILD_DIR.
#   - Post-build, copies the target's runtime DLLs next to the target artifact.
#   - Post-build, copies RUNTIME_PLUGINS next to the target artifact. On Android
#     they are also copied into the app's jniLibs directory.
#
# Install step:
#   - Installs the target to the given destinations.
#   - When not cross-compiling, resolves and installs runtime dependencies,
#     excluding system libraries but keeping the MSVC/UCRT runtime DLLs.
#   - Installs the target's PDB file when building with MSVC.
#   - Installs RUNTIME_PLUGINS as imported runtime artifacts.
#
# Parameters:
#   RUNTIME_DESTINATION         Subdirectory of build and install destination for runtime artifacts (default: bin)
#   ARCHIVE_DESTINATION         Subdirectory of build and install destination for linking artifacts (default: lib)
#   LIBRARY_DESTINATION         Subdirectory of build and install destination for library artifacts (default: lib)
#   RUNTIME_PLUGINS             Additional targets for copy and install
function(skylabs_target_setup_install target_name)
    set(oneValueArgs RUNTIME_DESTINATION ARCHIVE_DESTINATION LIBRARY_DESTINATION)
    set(multiValueArgs RUNTIME_PLUGINS)
    cmake_parse_arguments(ARG "" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

    set(runtime_dest "bin")
    set(archive_dest "lib")
    set(library_dest "lib")

    if(ARG_RUNTIME_DESTINATION)
        set(runtime_dest ${ARG_RUNTIME_DESTINATION})
    endif()

    if(ARG_ARCHIVE_DESTINATION)
        set(archive_dest ${ARG_ARCHIVE_DESTINATION})
    endif()

    if(ARG_LIBRARY_DESTINATION)
        set(library_dest ${ARG_LIBRARY_DESTINATION})
    endif()

    set_target_properties(${target_name} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${SKYLABS_BUILD_DIR}${runtime_dest}"
        PDB_OUTPUT_DIRECTORY "${SKYLABS_BUILD_DIR}${runtime_dest}"
        ARCHIVE_OUTPUT_DIRECTORY "${SKYLABS_BUILD_DIR}${archive_dest}"
        COMPILE_PDB_OUTPUT_DIRECTORY "${SKYLABS_BUILD_DIR}${archive_dest}"
        LIBRARY_OUTPUT_DIRECTORY "${SKYLABS_BUILD_DIR}${library_dest}"
    )

    get_target_property(target_type ${target_name} TYPE)
    if("${target_type}" MATCHES "MODULE_LIBRARY|SHARED_LIBRARY|EXECUTABLE")
        add_custom_command(TARGET ${target_name} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                -t $<TARGET_FILE_DIR:${target_name}> $<TARGET_RUNTIME_DLLS:${target_name}>
            COMMAND_EXPAND_LISTS
        )
    endif()

    set(runtime_dependencies_args "")
    if(NOT CMAKE_CROSSCOMPILING)
        set(runtime_lookup_directories "")

        if(WIN32)
            list(APPEND runtime_lookup_directories "${CONAN_RUNTIME_LIB_DIRS}")
            cmake_path(GET CMAKE_CXX_COMPILER PARENT_PATH CXX_COMPILER_BIN_DIR)
            list(APPEND runtime_lookup_directories "${CXX_COMPILER_BIN_DIR}")
            cmake_path(GET CMAKE_C_COMPILER PARENT_PATH C_COMPILER_BIN_DIR)
            list(APPEND runtime_lookup_directories "${C_COMPILER_BIN_DIR}")
            list(APPEND runtime_lookup_directories "${SKYLABS_BUILD_DIR}")
            list(APPEND runtime_lookup_directories "${SKYLABS_BUILD_DIR}bin")
            list(APPEND runtime_lookup_directories "${SKYLABS_BUILD_DIR}lib")
        endif()

        set(runtime_dependencies_args
            RUNTIME_DEPENDENCIES
            DIRECTORIES ${runtime_lookup_directories}
            PRE_EXCLUDE_REGEXES
                "api-ms-win-.*" "ext-ms-.*"
                "libc\.so\..*" "libgcc_s\.so\..*" "libm\.so\..*" "libstdc\\+\\+\.so\..*"
            POST_EXCLUDE_REGEXES
                "^\/lib.*" "^\/usr\/lib.*"
                "C:[\\\/][Ww][Ii][Nn][Dd][Oo][Ww][Ss][\\\/].*"
            POST_INCLUDE_REGEXES
                "[Vv][Cc][Rr][Uu][Nn][Tt][Ii][Mm][Ee].*" "[Mm][Ss][Vv][Cc][Pp].*"
                "[Cc][Oo][Nn][Cc][Rr][Tt].*" "[Uu][Cc][Rr][Tt][Bb][Aa][Ss][Ee].*"
                "[\\/]libc\\+\\+\.so\..*" "[\\/]libc\\+\\+abi\.so\..*"
        )
    endif()

    install(TARGETS ${target_name}
        ${runtime_dependencies_args}
        ARCHIVE DESTINATION ${archive_dest}
        LIBRARY DESTINATION ${library_dest}
        RUNTIME DESTINATION ${runtime_dest}
    )

    install(
        FILES $<$<BOOL:${MSVC}>:$<TARGET_PDB_FILE:${target_name}>>
        DESTINATION ${runtime_dest}
        OPTIONAL
    )

    if(ARG_RUNTIME_PLUGINS)
        set(runtime_artifacts "")
        foreach(plugin_target IN LISTS ARG_RUNTIME_PLUGINS)
            list(APPEND runtime_artifacts "$<TARGET_FILE:${plugin_target}>")
        endforeach()

        add_custom_command(TARGET ${target_name} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                -t $<TARGET_FILE_DIR:${target_name}> ${runtime_artifacts}
            COMMAND_EXPAND_LISTS
        )

        install(IMPORTED_RUNTIME_ARTIFACTS ${ARG_RUNTIME_PLUGINS}
            LIBRARY DESTINATION ${library_dest}
            RUNTIME DESTINATION ${runtime_dest}
        )

        if(ANDROID)
            add_custom_command(TARGET ${target_name} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E make_directory
                    "${SKYLABS_ANDROID_JNILIBS_DIR}"
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    -t "${SKYLABS_ANDROID_JNILIBS_DIR}" ${runtime_artifacts}
            )
        endif()
    endif()
endfunction()

# skylabs_install_directories(<target>
#     DIRECTORIES <directories>... DESTINATION <path>
# )
#
# Installs directories alongside a target, and on Android also copies them
# into the app's assets directory after the target is built.
#
# As with install(DIRECTORY), a directory path with a trailing slash installs
# its contents directly into DESTINATION, while one without installs the
# directory itself as a subdirectory of DESTINATION. The Android copy follows
# the same rule.
#
# Parameters:
#   <target>                    Target the Android post-build copy is attached to
#   DIRECTORIES                 List of directories to install with target
#   DESTINATION                 Subdirectory of install destination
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

# skylabs_install_files(<target>
#     FILES <files>... DESTINATION <path>
# )
#
# Installs individual files alongside a target, and on Android also copies
# them into the app's assets directory after the target is built.
#
# Parameters:
#   <target>                    Target the Android post-build copy is attached to
#   FILES                       List of files to install with target
#   DESTINATION                 Subdirectory of install destination
function(skylabs_install_files target_name)
    set(oneValueArgs DESTINATION)
    set(multiValueArgs FILES)
    cmake_parse_arguments(ARG "" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

    install(FILES ${ARG_FILES} DESTINATION ${ARG_DESTINATION})

    if(ANDROID)
        add_custom_command(TARGET ${target_name} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory
                "${SKYLABS_ANDROID_ASSETS_DIR}/${ARG_DESTINATION}"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                ${ARG_FILES} "${SKYLABS_ANDROID_ASSETS_DIR}/${ARG_DESTINATION}"
        )
    endif()
endfunction()

# skylabs_configure_target(<target>
#     [WIN32_IN_RELEASE] [VS_STARTUP]
#     [RUNTIME_DESTINATION <path>]
#     [ARCHIVE_DESTINATION <path>]
#     [LIBRARY_DESTINATION <path>]
#     [RUNTIME_PLUGINS <targets>...]
# )
#
# One-stop setup for a Skylabs target. Call it once after the target is
# created and its sources are added.
#
# Behavior:
#   1. Calls skylabs_target_setup_ide() to organize files into IDE folders.
#   2. Skips steps below if the target is not a static, module, shared or object
#      library or an executable.
#   3. For non-executable targets, generates an export header named
#      sk_<target>_export.h with the SK_ prefix, which also defines:
#        SK_<TARGET>_PUBLIC_INTERFACE   extern "C" + export attribute
#        SK_<TARGET>_PUBLIC_GLOBAL      extern + export attribute
#        SK_<TARGET>_PUBLIC_CLASS       export attribute
#      (<TARGET> is the uppercased target name converted to a C identifier)
#   4. For executables with WIN32_IN_RELEASE, sets WIN32_EXECUTABLE in
#      Release and MinSizeRel configurations only, so Debug builds keep a
#      console window.
#   5. On Windows for executables links comctl32 and adds win32.manifest
#   6. Calls skylabs_target_setup_install() to configure output directories,
#      post-build copies and install rules.
#
# Parameters:
#   WIN32_IN_RELEASE            Set WIN32_EXECUTABLE target property in release mode
#   VS_STARTUP                  Set target as Visual Studio default startup project
#   RUNTIME_DESTINATION         Subdirectory of build and install destination for runtime artifacts
#   ARCHIVE_DESTINATION         Subdirectory of build and install destination for linking artifacts
#   LIBRARY_DESTINATION         Subdirectory of build and install destination for library artifacts
#   RUNTIME_PLUGINS             Additional targets for copy and install
function(skylabs_configure_target target_name)
    set(options WIN32_IN_RELEASE VS_STARTUP)
    set(oneValueArgs RUNTIME_DESTINATION ARCHIVE_DESTINATION LIBRARY_DESTINATION)
    set(multiValueArgs RUNTIME_PLUGINS)
    cmake_parse_arguments(ARG "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

    set(function_args "")
    if(ARG_VS_STARTUP)
        list(APPEND function_args VS_STARTUP)
    endif()

    skylabs_target_setup_ide(${target_name} ${function_args})

    get_target_property(target_type ${target_name} TYPE)
    if(NOT("${target_type}" MATCHES "STATIC_LIBRARY|MODULE_LIBRARY|SHARED_LIBRARY|OBJECT_LIBRARY|EXECUTABLE"))
        return()
    endif()

    if(NOT("${target_type}" STREQUAL "EXECUTABLE"))
        string(TOUPPER "${target_name}" uppercase_target_name)
        string(MAKE_C_IDENTIFIER "${uppercase_target_name}" uppercase_target_name)
        set(export_header_content
"
#define SK_${uppercase_target_name}_PUBLIC_INTERFACE extern \"C\" SK_${uppercase_target_name}_EXPORT
#define SK_${uppercase_target_name}_PUBLIC_GLOBAL extern SK_${uppercase_target_name}_EXPORT
#define SK_${uppercase_target_name}_PUBLIC_CLASS SK_${uppercase_target_name}_EXPORT
"
        )
        generate_export_header(${target_name}
            EXPORT_FILE_NAME "sk_${target_name}_export.h"
            CUSTOM_CONTENT_FROM_VARIABLE export_header_content
            PREFIX_NAME "SK_"
        )
        unset(uppercase_target_name)
    endif ()

    if(${ARG_WIN32_IN_RELEASE} AND ("${target_type}" STREQUAL "EXECUTABLE"))
        set_target_properties(${target_name} PROPERTIES WIN32_EXECUTABLE $<OR:$<CONFIG:Release>,$<CONFIG:MinSizeRel>>)
    endif()

    if(WIN32 AND ("${target_type}" STREQUAL "EXECUTABLE"))
        if(MINGW)
            target_sources(${target_name} PRIVATE "${SKYLABS_ROOT_DIR}/cmake/win32.rc")
        else()
            target_sources(${target_name} PRIVATE "${SKYLABS_ROOT_DIR}/cmake/win32.manifest")
        endif()

        target_link_libraries(${target_name} PRIVATE comctl32)
    endif()

    set(function_args "")
    if(ARG_RUNTIME_DESTINATION)
        list(APPEND function_args RUNTIME_DESTINATION "${ARG_RUNTIME_DESTINATION}")
    endif()

    if(ARG_ARCHIVE_DESTINATION)
        list(APPEND function_args ARCHIVE_DESTINATION "${ARG_ARCHIVE_DESTINATION}")
    endif()

    if(ARG_LIBRARY_DESTINATION)
        list(APPEND function_args LIBRARY_DESTINATION "${ARG_LIBRARY_DESTINATION}")
    endif()

    if(ARG_RUNTIME_PLUGINS)
        list(APPEND function_args RUNTIME_PLUGINS ${ARG_RUNTIME_PLUGINS})
    endif()

    skylabs_target_setup_install(${target_name} ${function_args})
endfunction()

# Install assets
install(DIRECTORY ${SKYLABS_ROOT_DIR}/assets DESTINATION .)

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

# Skylabs
include_directories("${PROJECT_SOURCE_DIR}")
add_subdirectory(skylabs)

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
