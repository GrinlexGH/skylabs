# engine
set(CURRENT_TARGET_NAME engine)

add_library(${CURRENT_TARGET_NAME} MODULE)
set_target_properties(${CURRENT_TARGET_NAME} PROPERTIES PREFIX "" IMPORT_PREFIX "")

configure_file(${SKYLABS_ROOT_DIR}/cmake/sk_project_info.hpp.in sk_project_info.hpp @ONLY)

target_sources(${CURRENT_TARGET_NAME}
    PRIVATE
    FILE_SET SOURCES FILES
        vma_implementation.cpp
        main.cpp
        filesystem.cpp
        logging.cpp
        os.cpp
        engine.cpp
        sdl/context.cpp
        sdl/sdl.cpp
        sdl/window.cpp
        sdl/event_pump.cpp
        sdl/filesystem.cpp
        sdl/log_sink.cpp
        sdl/vulkan_adapter.cpp
        sdl/vulkan.cpp
        render/vulkan/context.cpp
        render/vulkan/renderer.cpp
        render/vulkan/swapchain.cpp
        render/vulkan/image.cpp
        render/vulkan/buffer.cpp
        render/vulkan/graphics_pipeline.cpp
        render/vulkan/shader.cpp
        render/vulkan/command_buffer.cpp
        render/vulkan/pipeline_layout_cache.cpp
        render/vulkan/descriptor_layout_cache.cpp
        render/vulkan/descriptor_writer.cpp
        render/vulkan/bindless.cpp
    FILE_SET HEADERS
    BASE_DIRS ${SKYLABS_ROOT_DIR}
    FILES
        utils.hpp
        window.hpp
        event_pump.hpp
        filesystem.hpp
        logging.hpp
        os.hpp
        camera.hpp
        engine.hpp
        sdl/context.hpp
        sdl/sdl.hpp
        sdl/window.hpp
        sdl/event_pump.hpp
        sdl/filesystem.hpp
        sdl/log_sink.hpp
        sdl/vulkan_adapter.hpp
        sdl/vulkan.hpp
        render/renderer.hpp
        render/vertex.hpp
        render/vulkan/context.hpp
        render/vulkan/in_flight.hpp
        render/vulkan/os_adapter.hpp
        render/vulkan/renderer.hpp
        render/vulkan/image.hpp
        render/vulkan/buffer.hpp
        render/vulkan/swapchain.hpp
        render/vulkan/graphics_pipeline.hpp
        render/vulkan/shader.hpp
        render/vulkan/command_buffer.hpp
        render/vulkan/pipeline_layout_cache.hpp
        render/vulkan/descriptor_layout_cache.hpp
        render/vulkan/descriptor_writer.hpp
        render/vulkan/bindless.hpp
    FILE_SET generated TYPE HEADERS
    BASE_DIRS ${CMAKE_CURRENT_BINARY_DIR}
    FILES
        ${CMAKE_CURRENT_BINARY_DIR}/sk_${CURRENT_TARGET_NAME}_export.h
        ${CMAKE_CURRENT_BINARY_DIR}/sk_project_info.hpp
)

add_dependencies(${CURRENT_TARGET_NAME} shaders)

target_link_libraries(${CURRENT_TARGET_NAME} PRIVATE
    SDL3::SDL3
    SDL3_image::SDL3_image
    fmt::fmt
    glm::glm
    Tracy::TracyClient
    Vulkan::Headers
    vk-bootstrap::vk-bootstrap
    VulkanMemoryAllocator-Hpp::VulkanMemoryAllocator-Hpp
)

skylabs_configure_target(${CURRENT_TARGET_NAME} LIBRARY_DESTINATION $<IF:$<PLATFORM_ID:Windows>,bin,lib>)
