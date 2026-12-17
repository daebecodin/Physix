cmake_minimum_required(VERSION 3.27)
project(physix LANGUAGES CXX)

include("${CMAKE_CURRENT_LIST_DIR}/cmake/Physix.cmake")

option(PHYSIX_ENABLE_MATPLOT "Build Matplot++ plotting and plot demos" OFF)
option(PHYSIX_ENABLE_SDL_GPU "Build the Physix SDL app and GPU renderer" OFF)
option(PHYSIX_ENABLE_IMPLOT3D "Enable interactive ImPlot3D plots through Dear ImGui and SDL3" OFF)

if(PHYSIX_ENABLE_SDL_GPU OR PHYSIX_ENABLE_IMPLOT3D)
    include(cmake/SDLDependency.cmake)
    include(cmake/ImGui.cmake)
endif()

include(CTest)
if(BUILD_TESTING)
    physix_add_executable(particle_tests SOURCES tests/particle_test.cpp)
    add_test(NAME particle COMMAND particle_tests)
    physix_add_executable(system_tests SOURCES tests/system_test.cpp)
    add_test(NAME system COMMAND system_tests)
endif()

if(PHYSIX_ENABLE_MATPLOT)
    find_package(Matplot++ CONFIG REQUIRED)
    target_sources(physix PRIVATE
        core/plot/matplot/plot_figure.cpp
        core/plot/matplot/position_plot.cpp
        core/plot/matplot/trajectory.cpp
        core/plot/matplot/energy.cpp
        core/plot/matplot/matplot_backend.cpp
        core/plot/matplot/animation.cpp
    )
    target_link_libraries(physix PRIVATE Matplot++::matplot)
    target_compile_definitions(physix PRIVATE PHYSIX_HAS_MATPLOT)
endif()

if(PHYSIX_ENABLE_MATPLOT OR PHYSIX_ENABLE_IMPLOT3D)
    physix_add_executable(initial_positions_2D SOURCES
        demo/plots/initial_positions_2D.cpp
        demo/plots/initial_positions.cpp
    )
    physix_add_executable(initial_positions_3D SOURCES
        demo/plots/initial_positions_3D.cpp
        demo/plots/initial_positions.cpp
    )
    physix_add_executable(asteroid_belt SOURCES demo/plots/asteroid_belt.cpp)
    physix_add_executable(debris_playback SOURCES demo/plots/debris_playback.cpp)
    physix_add_executable(two_body_plot SOURCES demo/plots/two_body_plot.cpp)

    physix_add_executable(adaptive_integrator_comparison SOURCES demo/benchmarks/adaptive_integrator_comparison.cpp)
endif()

target_sources(physix PRIVATE core/plot/plot_runs.cpp core/plot/animation.cpp)

if(PHYSIX_ENABLE_IMPLOT3D)
    include(cmake/ImPlot3D.cmake)
endif()

if(PHYSIX_ENABLE_SDL_GPU)
    include(cmake/SDLRenderer.cmake)
    include(cmake/SDLApp.cmake)

    add_executable(two_body_window demo/sdl/two_body_window.cpp)
    target_link_libraries(two_body_window PRIVATE physix_sdl_renderer)

    add_executable(two_body_app demo/sdl/two_body_app.cpp)
    target_link_libraries(two_body_app PRIVATE physix_workspace)
endif()
