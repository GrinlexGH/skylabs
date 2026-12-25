include_guard(GLOBAL)

# CMake doesn't set color diagnostics options with LLVM/Clang (GNU frontend targeting MSVC)
# https://gitlab.kitware.com/cmake/cmake/-/work_items/28257
foreach(_lang IN ITEMS C CXX)
    if(CMAKE_HOST_WIN32
       AND CMAKE_${_lang}_COMPILER_ID STREQUAL "Clang"
       AND CMAKE_${_lang}_COMPILER_FRONTEND_VARIANT STREQUAL "GNU"
       AND CMAKE_${_lang}_SIMULATE_ID STREQUAL "MSVC"
       AND NOT DEFINED CMAKE_${_lang}_COMPILE_OPTIONS_COLOR_DIAGNOSTICS)
        set(CMAKE_${_lang}_COMPILE_OPTIONS_COLOR_DIAGNOSTICS -fansi-escape-codes -fcolor-diagnostics)
        set(CMAKE_${_lang}_COMPILE_OPTIONS_COLOR_DIAGNOSTICS_OFF -fno-color-diagnostics)
    endif()
endforeach()
