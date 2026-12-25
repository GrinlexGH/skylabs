# launcher
if(ANDROID)
    add_library(launcher SHARED)
    target_link_libraries(launcher PRIVATE SDL3::SDL3)
else()
    add_executable(launcher)
endif()

target_sources(launcher PRIVATE main.c)
target_link_libraries(launcher PRIVATE skylabs::options)

if(WIN32)
    set_target_properties(launcher PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${SKYLABS_BUILD_DIR}"
        PDB_OUTPUT_DIRECTORY "${SKYLABS_BUILD_DIR}"
    )

    if(MINGW)
        target_sources(launcher PRIVATE "${SKYLABS_ROOT_DIR}/cmake/win32.rc")
    else()
        target_sources(launcher PRIVATE "${SKYLABS_ROOT_DIR}/cmake/win32.manifest")
    endif()

    target_link_libraries(launcher PRIVATE comctl32)

    if(CMAKE_GENERATOR MATCHES "Visual Studio .*")
        set_property(DIRECTORY ${PROJECT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT launcher)
    endif()
endif()

install(TARGETS launcher
    RUNTIME_DEPENDENCY_SET skylabs_deps
    RUNTIME DESTINATION $<IF:$<PLATFORM_ID:Windows>,.,bin>
)

if(MSVC)
    install(FILES $<TARGET_PDB_FILE:launcher> DESTINATION . OPTIONAL)
endif()
