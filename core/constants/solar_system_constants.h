#pragma once

#include <array>

/**
 * @file
 * @brief Constants for the Sun, Earth, and Moon initial conditions.
 * @details The supplied JPL Horizons vectors are for 2024-01-01 00:00:00 TDB
 *          relative to the solar system barycenter. Positions and radii are in
 *          AU, velocities are in AU per day, and masses are in solar masses.
 * @see https://ssd.jpl.nasa.gov/horizons/
 */

/** @brief Constants and body records for the initial-condition presets. */
namespace Physix::InitialConditions {

    /// Kilometers in one astronomical unit.
    inline constexpr double KM_PER_AU = 149597870.7;

    /// Seconds in one day.
    inline constexpr double SECONDS_PER_DAY = 86400.0;

    /**
     * @brief Sun's gravitational parameter from DE440 in km cubed per second squared.
     * @see https://ssd.jpl.nasa.gov/doc/Park.2021.AJ.DE440.pdf
     */
    inline constexpr double SUN_GM = 132712440041.279419;

    /// Earth's gravitational parameter from DE440 in km cubed per second squared.
    inline constexpr double EARTH_GM = 398600.435507;

    /// Moon's gravitational parameter from DE440 in km cubed per second squared.
    inline constexpr double MOON_GM = 4902.800118;

    /// Gravitational constant in AU cubed per day squared per solar mass.
    inline constexpr double G = SUN_GM * SECONDS_PER_DAY * SECONDS_PER_DAY
        / (KM_PER_AU * KM_PER_AU * KM_PER_AU);

    /// Speed of light in AU per day.
    inline constexpr double C = 299792.458 * SECONDS_PER_DAY / KM_PER_AU;

    /// Mass of the Sun in solar masses.
    inline constexpr double SUN_MASS = 1.0;

    /**
     * @brief Nominal solar radius in AU.
     * @see https://aa.usno.navy.mil/downloads/publications/Constants_2021.pdf
     */
    inline constexpr double SUN_RADIUS = 695700.0 / KM_PER_AU;

    /// Barycentric position of the Sun in AU.
    inline constexpr std::array<double, 3> SUN_POSITION =
    {
        -7.967955691533730e-03, -2.906227441573178e-03, 2.103054301547123e-04
    };

    /// Barycentric velocity of the Sun in AU per day.
    inline constexpr std::array<double, 3> SUN_VELOCITY =
    {
        4.875094764261564e-06, -7.057133213976680e-06, -4.573453713094512e-08
    };

    /// Mass of Earth in solar masses.
    inline constexpr double EARTH_MASS = EARTH_GM / SUN_GM;

    /**
     * @brief Mean radius of Earth in AU.
     * @see https://ssd.jpl.nasa.gov/planets/phys_par.html
     */
    inline constexpr double EARTH_RADIUS = 6371.0084 / KM_PER_AU;

    /// Barycentric position of Earth in AU.
    inline constexpr std::array<double, 3> EARTH_POSITION =
    {
        -1.738192017257054e-01, 9.663245550235138e-01, 1.553901854897183e-04
    };

    /// Barycentric velocity of Earth in AU per day.
    inline constexpr std::array<double, 3> EARTH_VELOCITY =
    {
        -1.723001232538228e-02, -2.967721342618870e-03, 6.382125383116755e-07
    };

    /// Mass of the Moon in solar masses.
    inline constexpr double MOON_MASS = MOON_GM / SUN_GM;

    /**
     * @brief Mean radius of the Moon in AU.
     * @see https://ssd.jpl.nasa.gov/sats/phys_par/
     */
    inline constexpr double MOON_RADIUS = 1737.4 / KM_PER_AU;

    /// Barycentric position of the Moon in AU.
    inline constexpr std::array<double, 3> MOON_POSITION =
    {
        -1.762788124769829e-01, 9.674377513177153e-01, 3.236901585768862e-04
    };

    /// Barycentric velocity of the Moon in AU per day.
    inline constexpr std::array<double, 3> MOON_VELOCITY =
    {
        -1.746667306153906e-02, -3.473438277358121e-03, -3.359028758606074e-05
    };
}
