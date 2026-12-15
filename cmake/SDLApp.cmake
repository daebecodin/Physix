add_executable(physix_sdl
    "${PHYSIX_ROOT}/render/app/main.cpp"
    "${PHYSIX_ROOT}/render/app/workspace.cpp"
    "${PHYSIX_ROOT}/render/app/gravity_scene.cpp"
)
target_link_libraries(physix_sdl PRIVATE physix_sdl_renderer physix_imgui)
