set(PHYSIX_IMGUI_SOURCE_DIR "" CACHE PATH "Optional Dear ImGui source checkout")
if(PHYSIX_IMGUI_SOURCE_DIR)
    set(imgui_source "${PHYSIX_IMGUI_SOURCE_DIR}")
elseif(EXISTS "${PHYSIX_ROOT}/vendored/imgui/imgui.cpp")
    set(imgui_source "${PHYSIX_ROOT}/vendored/imgui")
else()
    include(FetchContent)
    FetchContent_Declare(physix_imgui_source
        URL "https://codeload.github.com/ocornut/imgui/tar.gz/refs/tags/v1.92.6"
        URL_HASH SHA256=5b17c01f69545bde732b14936d89ce0f508adb83e8b56fa82448371845172bc3
    )
    FetchContent_MakeAvailable(physix_imgui_source)
    set(imgui_source "${physix_imgui_source_SOURCE_DIR}")
endif()

add_library(physix_imgui STATIC
    "${imgui_source}/imgui.cpp"
    "${imgui_source}/imgui_draw.cpp"
    "${imgui_source}/imgui_tables.cpp"
    "${imgui_source}/imgui_widgets.cpp"
    "${imgui_source}/backends/imgui_impl_sdl3.cpp"
)
if(PHYSIX_ENABLE_SDL_GPU)
    target_sources(physix_imgui PRIVATE "${imgui_source}/backends/imgui_impl_sdlgpu3.cpp")
endif()
if(PHYSIX_ENABLE_IMPLOT3D)
    target_sources(physix_imgui PRIVATE "${imgui_source}/backends/imgui_impl_sdlrenderer3.cpp")
    # ImPlot3D stores the entire plot in one indexed draw list before handing it to ImGui.
    target_compile_definitions(physix_imgui PUBLIC "ImDrawIdx=unsigned int")
endif()
target_include_directories(physix_imgui SYSTEM PUBLIC
    "${imgui_source}" "${imgui_source}/backends"
)
target_link_libraries(physix_imgui PUBLIC SDL3::SDL3)
