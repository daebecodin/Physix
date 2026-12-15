find_program(PHYSIX_SHADERCROSS NAMES shadercross REQUIRED)

set(physix_shader_dir "${CMAKE_CURRENT_BINARY_DIR}/renderer_shaders")
set(physix_shader_outputs)
foreach(shader IN ITEMS disc.vert disc.frag field.frag surface.vert surface.frag grid.frag)
    set(source "${PHYSIX_ROOT}/render/shaders/${shader}.hlsl")
    foreach(format IN ITEMS msl spv dxil)
        set(output "${physix_shader_dir}/${shader}.${format}")
        add_custom_command(
            OUTPUT "${output}"
            COMMAND "${CMAKE_COMMAND}" -E make_directory "${physix_shader_dir}"
            COMMAND "${PHYSIX_SHADERCROSS}" "${source}" -o "${output}"
            DEPENDS "${source}" "${PHYSIX_SHADERCROSS}"
            VERBATIM
        )
        list(APPEND physix_shader_outputs "${output}")
    endforeach()
endforeach()

add_custom_target(physix_renderer_shaders DEPENDS ${physix_shader_outputs})
add_library(physix_sdl_renderer STATIC
    "${PHYSIX_ROOT}/render/disc_renderer.cpp"
    "${PHYSIX_ROOT}/render/render_app.cpp"
)
target_include_directories(physix_sdl_renderer PUBLIC "${PHYSIX_ROOT}/render")
target_link_libraries(physix_sdl_renderer PUBLIC physix SDL3::SDL3)
target_compile_definitions(physix_sdl_renderer PRIVATE PHYSIX_RENDERER_SHADER_DIR="${physix_shader_dir}")
add_dependencies(physix_sdl_renderer physix_renderer_shaders)

add_executable(renderer_demo "${PHYSIX_ROOT}/demos/renderer.cpp")
target_link_libraries(renderer_demo PRIVATE physix_sdl_renderer)
