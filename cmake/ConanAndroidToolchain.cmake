get_property(_in_try_compile GLOBAL PROPERTY IN_TRY_COMPILE)

if(ANDROID_ABI STREQUAL "arm64-v8a")
    set(_conan_arch "armv8")
elseif(ANDROID_ABI STREQUAL "armeabi-v7a")
    set(_conan_arch "armv7")
elseif(ANDROID_ABI STREQUAL "x86_64" OR ANDROID_ABI STREQUAL "x86")
    set(_conan_arch "${ANDROID_ABI}")
else()
    if(NOT _in_try_compile)
        message(FATAL_ERROR "Unsupported or empty ANDROID_ABI: '${ANDROID_ABI}'")
    endif()
    unset(_in_try_compile)
    return()
endif()

if(NOT CMAKE_BUILD_TYPE)
    if(NOT _in_try_compile)
        message(FATAL_ERROR "CMAKE_BUILD_TYPE is not set (required to locate Conan toolchain)")
    endif()
    unset(_conan_arch)
    unset(_in_try_compile)
    return()
endif()

cmake_path(SET _conan_toolchain NORMALIZE
    "${CMAKE_CURRENT_LIST_DIR}/../build/${_conan_arch}/${CMAKE_BUILD_TYPE}/generators/conan_toolchain.cmake"
)

if(EXISTS "${_conan_toolchain}")
    if(NOT _in_try_compile)
        message(STATUS "Using Conan Android toolchain: ${_conan_toolchain}")
    endif()
    include("${_conan_toolchain}")
elseif(NOT _in_try_compile)
    message(FATAL_ERROR
        "Conan toolchain not found at:\n  ${_conan_toolchain}\n"
        "Run 'conan install' for arch=${_conan_arch}, build_type=${CMAKE_BUILD_TYPE}."
    )
endif()

unset(_conan_toolchain)
unset(_conan_arch)
unset(_in_try_compile)
