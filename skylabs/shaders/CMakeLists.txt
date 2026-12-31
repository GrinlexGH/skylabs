add_custom_target(shaders ALL)

if(ANDROID)
    set(SHADERS_OUT_ROOT "${SKYLABS_ANDROID_ASSETS_DIR}/shaders")
else()
    set(SHADERS_OUT_ROOT "${SKYLABS_BUILD_DIR}/shaders")
endif()

# skylabs_add_slang_shader(<target>
#     SOURCE <shader_path>
#     STAGES <stage>...
#     [DEFINES <def>...]
# )
function(skylabs_add_slang_shader target)
    cmake_parse_arguments(PARSE_ARGV 1 ARG "" "SOURCE" "STAGES;DEFINES")

    if(NOT ARG_SOURCE OR NOT ARG_STAGES)
        message(FATAL_ERROR "skylabs_add_slang_shader: SOURCE and STAGES are required")
    endif()

    set(shader_abs_path "${CMAKE_CURRENT_SOURCE_DIR}/${ARG_SOURCE}")
    cmake_path(GET ARG_SOURCE STEM shader_stem)
    cmake_path(GET ARG_SOURCE PARENT_PATH shader_rel_dir)

    set(compile_defines "")
    foreach(def IN LISTS ARG_DEFINES)
        list(APPEND compile_defines "-D" "${def}")
    endforeach()

    set(depfile_root "${CMAKE_CURRENT_BINARY_DIR}/deps")
    if(IS_MULTI_CONFIG)
        string(APPEND depfile_root "/$<CONFIG>")
    endif()

    set(stage_ext_vertex "vert")
    set(stage_ext_fragment "frag")
    set(stage_ext_compute "comp")
    set(stage_ext_geometry "geom")
    set(stage_ext_mesh "mesh")
    set(stage_ext_amplification "task")

    target_sources(${target} PRIVATE "${shader_abs_path}")

    foreach(stage IN LISTS ARG_STAGES)
        # All entries are named ${stage}Main
        set(entry "${stage}Main")

        if(DEFINED stage_ext_${stage})
            set(out_name "${shader_stem}.${stage_ext_${stage}}")
        else()
            set(out_name "${shader_stem}.${stage}")
        endif()

        cmake_path(SET shader_out_dir NORMALIZE "${SHADERS_OUT_ROOT}/${shader_rel_dir}")
        cmake_path(SET shader_out_path NORMALIZE "${shader_out_dir}/${out_name}.spv")
        cmake_path(SET depfile_dir NORMALIZE "${depfile_root}/${shader_rel_dir}")
        cmake_path(SET depfile_path NORMALIZE "${depfile_dir}/${out_name}.d")

        # TODO: runtime compile
        add_custom_command(
            OUTPUT "${shader_out_path}"
            COMMAND ${CMAKE_COMMAND} -E make_directory "${shader_out_dir}" "${depfile_dir}"
            COMMAND slang::slangc
                "${shader_abs_path}"
                -I "${CMAKE_CURRENT_SOURCE_DIR}"
                -entry "${entry}"
                -stage "${stage}"
                -target spirv
                -o "${shader_out_path}"
                -depfile "${depfile_path}"
                ${compile_defines}
            DEPENDS "${shader_abs_path}"
            DEPFILE "${depfile_path}"
            COMMENT "Compiling Slang: ${ARG_SOURCE} [${stage} / ${entry}] -> ${out_name}.spv"
            VERBATIM
        )

        target_sources("${target}" PRIVATE "${shader_out_path}")
        source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" PREFIX "Shaders" FILES "${shader_abs_path}")
    endforeach()
endfunction()

source_group("Generated" REGULAR_EXPRESSION "\\.spv$")

skylabs_add_slang_shader(shaders SOURCE shader.slang STAGES vertex fragment)
skylabs_add_slang_shader(shaders SOURCE shaderSwapchain.slang STAGES vertex fragment)
skylabs_add_slang_shader(shaders SOURCE triangle.slang STAGES vertex fragment)

if(NOT ANDROID)
    install(DIRECTORY "${SHADERS_OUT_ROOT}" DESTINATION .)
endif()
