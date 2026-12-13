cmake_minimum_required(VERSION 3.27)
project(physix LANGUAGES CXX)

include("${CMAKE_CURRENT_LIST_DIR}/cmake/Physix.cmake")

include(CTest)
if(BUILD_TESTING)
    # The SPH and contact test sources require implementations absent from this tree.
    physix_add_executable(vector_tests SOURCES tests/vector.cpp)
    add_test(NAME vector COMMAND vector_tests)
    physix_add_executable(particle_tests SOURCES tests/particle_test.cpp)
    add_test(NAME particle COMMAND particle_tests)
    physix_add_executable(system_tests SOURCES tests/system_test.cpp)
    add_test(NAME system COMMAND system_tests)
    physix_add_executable(math_tests SOURCES tests/math.cpp)
    add_test(NAME math COMMAND math_tests)
endif()

find_package(Matplot++ CONFIG REQUIRED)
target_sources(physix PRIVATE
    core/plot/plot_figure.cpp
    core/plot/position_plot.cpp
    core/plot/trajectory.cpp
    core/plot/energy.cpp
    core/plot/plot_runs.cpp
    core/plot/diagnostics.cpp
)
target_link_libraries(physix PRIVATE Matplot++::matplot)

physix_add_executable(initial_positions_2D SOURCES demos/initial_positions_2D.cpp)
physix_add_executable(initial_positions_3D SOURCES demos/initial_positions_3D.cpp)
physix_add_executable(orbit_diagnostics SOURCES demos/orbit_diagnostics.cpp)
