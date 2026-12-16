set(physix_scene_sources
    "${PHYSIX_ROOT}/render/app/workspace_scene.cpp"
)

add_library(physix_workspace STATIC
    "${PHYSIX_ROOT}/render/app/workspace_app.cpp"
    "${PHYSIX_ROOT}/render/app/workspace.cpp"
    ${physix_scene_sources}
)
target_link_libraries(physix_workspace PUBLIC physix_sdl_renderer physix_imgui)

add_executable(physix_sdl "${PHYSIX_ROOT}/render/app/main.cpp")
target_link_libraries(physix_sdl PRIVATE physix_workspace)

add_executable(planetary_workspace "${PHYSIX_ROOT}/demo/planetary_workspace.cpp")
target_link_libraries(planetary_workspace PRIVATE physix_workspace)

if(BUILD_TESTING)
    physix_add_executable(workspace_scene_tests SOURCES
        "${PHYSIX_ROOT}/tests/workspace_scene_test.cpp"
        ${physix_scene_sources}
    )
    target_include_directories(workspace_scene_tests PRIVATE "${PHYSIX_ROOT}/render/app")
    add_test(NAME workspace_scene COMMAND workspace_scene_tests)
endif()
