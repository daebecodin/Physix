set(PHYSIX_IMPLOT3D_SOURCE_DIR "${PHYSIX_ROOT}/vendored/implot3d" CACHE PATH "ImPlot3D source checkout")
if(NOT EXISTS "${PHYSIX_IMPLOT3D_SOURCE_DIR}/implot3d.h")
    message(FATAL_ERROR "Set PHYSIX_IMPLOT3D_SOURCE_DIR to an ImPlot3D checkout (v0.5 or newer)")
endif()

add_library(physix_implot3d STATIC
    "${PHYSIX_IMPLOT3D_SOURCE_DIR}/implot3d.cpp"
    "${PHYSIX_IMPLOT3D_SOURCE_DIR}/implot3d_items.cpp"
)
target_include_directories(physix_implot3d SYSTEM PUBLIC "${PHYSIX_IMPLOT3D_SOURCE_DIR}")
target_link_libraries(physix_implot3d PUBLIC physix_imgui)

target_sources(physix PRIVATE
    core/plot/implot3d/implot3d_backend.cpp
    core/plot/implot3d/position_plot.cpp
    core/plot/implot3d/plot_window.cpp
    core/plot/implot3d/plot_view.cpp
    core/plot/implot3d/trajectory.cpp
    core/plot/implot3d/animation.cpp
)
target_link_libraries(physix PRIVATE physix_implot3d)
target_compile_definitions(physix PRIVATE PHYSIX_HAS_IMPLOT3D)
