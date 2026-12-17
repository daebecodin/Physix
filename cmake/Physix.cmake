include_guard(GLOBAL)

set(
    PHYSIX_CXX_STANDARD
    20
    CACHE STRING
    "C++ language standard used by Physix targets"
)

set(CMAKE_CXX_STANDARD "${PHYSIX_CXX_STANDARD}")
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

get_filename_component(
    PHYSIX_ROOT
    "${CMAKE_CURRENT_LIST_DIR}/.."
    ABSOLUTE
)

if(NOT TARGET physix_pch)
    add_library(physix_pch INTERFACE)

    target_compile_options(
        physix_pch
        INTERFACE
            "$<$<COMPILE_LANG_AND_ID:CXX,AppleClang,Clang,GNU>:-Wall;-Wextra;-Wpedantic>"
    )

    target_precompile_headers(
        physix_pch
        INTERFACE "${PHYSIX_ROOT}/cmake/pch.h"
    )
endif()

if(NOT TARGET physix)
    add_library(physix STATIC
        "${PHYSIX_ROOT}/core/barns-hut/bhtree.cpp"
        "${PHYSIX_ROOT}/core/math/energy.cpp"
        "${PHYSIX_ROOT}/core/math/gravity.cpp"
        "${PHYSIX_ROOT}/core/math/integration.cpp"
        "${PHYSIX_ROOT}/core/math/mechanics.cpp"
        "${PHYSIX_ROOT}/core/math/ode.cpp"
        "${PHYSIX_ROOT}/core/math/orbital.cpp"
        "${PHYSIX_ROOT}/core/math/projectile.cpp"
        # Orbital initial conditions are shared by demos and other Physix callers.
        "${PHYSIX_ROOT}/core/orbit/circular_belt.cpp"
        "${PHYSIX_ROOT}/core/particle/particle.cpp"
        # Both SPH formulations and gas sampling share the solver interface used by System.
        "${PHYSIX_ROOT}/core/sph/adaptive_sph.cpp"
        "${PHYSIX_ROOT}/core/sph/sampling.cpp"
        "${PHYSIX_ROOT}/core/sph/sph.cpp"
        "${PHYSIX_ROOT}/core/system/gravity_solver.cpp"
        "${PHYSIX_ROOT}/core/system/collider.cpp"
        "${PHYSIX_ROOT}/core/system/debris.cpp"
        "${PHYSIX_ROOT}/core/system/particle_body.cpp"
        "${PHYSIX_ROOT}/demo/presets/debris/debris_presets.cpp"
        "${PHYSIX_ROOT}/demo/presets/solitary/solitary_preset.cpp"
        "${PHYSIX_ROOT}/demo/presets/binary/binary_preset.cpp"
        "${PHYSIX_ROOT}/demo/presets/solar_system/solar_system.cpp"
        "${PHYSIX_ROOT}/demo/presets/tracer_disk/tracer_disk.cpp"
        "${PHYSIX_ROOT}/demo/presets/asteroid_belt/asteroid_belt.cpp"
        "${PHYSIX_ROOT}/demo/presets/catalog.cpp"
    )

    target_include_directories(physix PUBLIC
        "${PHYSIX_ROOT}"
        "${PHYSIX_ROOT}/core"
        "${PHYSIX_ROOT}/core/barns-hut"
        "${PHYSIX_ROOT}/core/particle"
        "${PHYSIX_ROOT}/core/system"
    )

    target_link_libraries(physix PUBLIC physix_pch)
endif()

function(physix_add_executable target_name)
    cmake_parse_arguments(ARG "" "" "SOURCES" ${ARGN})

    if(NOT ARG_SOURCES)
        message(
            FATAL_ERROR
            "${target_name} requires at least one source file"
        )
    endif()

    add_executable("${target_name}" ${ARG_SOURCES})

    target_link_libraries(
        "${target_name}"
        PRIVATE physix
    )
endfunction()

