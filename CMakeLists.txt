cmake_minimum_required(VERSION 3.27)
project(physix LANGUAGES CXX)

include("${CMAKE_CURRENT_LIST_DIR}/cmake/Physix.cmake")

option(PHYSIX_ENABLE_MATPLOT "Build Matplot++ plotting and plot demos" OFF)
option(PHYSIX_ENABLE_SDL_GPU "Build the Physix SDL app and renderer demos" OFF)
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
    physix_add_executable(initial_positions_2D SOURCES demo/initial_positions_2D.cpp)
    physix_add_executable(initial_positions_3D SOURCES demo/initial_positions_3D.cpp)
    physix_add_executable(fixed_step_comparison SOURCES demo/fixed_step_comparison.cpp)
    physix_add_executable(integrator_comparison SOURCES demo/integrator_comparison.cpp)
    physix_add_executable(adaptive_integrator_comparison SOURCES demo/adaptive_integrator_comparison.cpp)
    physix_add_executable(asteroid_belt SOURCES demo/asteroid_belt.cpp)
    physix_add_executable(debris_playback SOURCES demo/debris_playback.cpp)
endif()

target_sources(physix PRIVATE core/plot/plot_runs.cpp core/plot/animation.cpp)

if(PHYSIX_ENABLE_IMPLOT3D)
    include(cmake/ImPlot3D.cmake)
endif()

if(PHYSIX_ENABLE_SDL_GPU)
    include(cmake/SDLRenderer.cmake)
    include(cmake/SDLApp.cmake)
endif()
