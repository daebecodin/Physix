#pragma once

#include <array>

/**
 * @file
 * @brief Constants for the Sun, planets, and Moon initial conditions.
 * @details The geometric state vectors are from JPL Horizons for
 *          2026-01-01 00:00:00 TDB (JD 2461041.5), with the solar system
 *          barycenter as origin and the J2000 ecliptic as the reference plane.
 *          Positions and radii are in AU, velocities are in AU per day,
 *          and masses are in solar masses.
 * @see https://ssd.jpl.nasa.gov/horizons/
 * @see https://naif.jpl.nasa.gov/pub/naif/generic_kernels/pck/gm_de440.tpc
 * @see https://ssd.jpl.nasa.gov/planets/phys_par.html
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
        -3.067316167378726e-03, -5.533329071575707e-03, 1.316841939795200e-04
    };

    /// Barycentric velocity of the Sun in AU per day.
    inline constexpr std::array<double, 3> SUN_VELOCITY =
    {
        7.176071432730415e-06, 1.778134123198417e-07, -1.358857619127603e-07
    };

    // Planet masses use the gravitational parameter of each body divided by SUN_GM.
    // Planet radii are mean radii in AU.
    inline constexpr double MERCURY_GM = 22031.868551;
    inline constexpr double MERCURY_MASS = MERCURY_GM / SUN_GM;
    inline constexpr double MERCURY_RADIUS = 2439.4 / KM_PER_AU;
    inline constexpr std::array<double, 3> MERCURY_POSITION =
    {
        -2.182686205450464e-01, -4.147409447718479e-01, -1.357158539794414e-02
    };
    inline constexpr std::array<double, 3> MERCURY_VELOCITY =
    {
        1.923902835424443e-02, -1.173744846416334e-02, -2.723291810929642e-03
    };

    inline constexpr double VENUS_GM = 324858.592000;
    inline constexpr double VENUS_MASS = VENUS_GM / SUN_GM;
    inline constexpr double VENUS_RADIUS = 6051.8 / KM_PER_AU;
    inline constexpr std::array<double, 3> VENUS_POSITION =
    {
        8.580993344897782e-02, -7.272957113886563e-01, -1.491237238108241e-02
    };
    inline constexpr std::array<double, 3> VENUS_VELOCITY =
    {
        1.994573625940069e-02, 2.400543706150917e-03, -1.117607682227194e-03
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
        -1.773487970879621e-01, 9.622255911830275e-01, 7.223908380425527e-05
    };

    /// Barycentric velocity of Earth in AU per day.
    inline constexpr std::array<double, 3> EARTH_VELOCITY =
    {
        -1.719737129724856e-02, -3.116429209131983e-03, 1.012925163112427e-07
    };

    inline constexpr double MARS_GM = 42828.37362069909;
    inline constexpr double MARS_MASS = MARS_GM / SUN_GM;
    inline constexpr double MARS_RADIUS = 3389.50 / KM_PER_AU;
    inline constexpr std::array<double, 3> MARS_POSITION =
    {
        3.375123606948364e-01, -1.392535345016830e+00, -3.728554259372147e-02
    };
    inline constexpr std::array<double, 3> MARS_VELOCITY =
    {
        1.412658802546371e-02, 4.540381008652786e-03, -2.512212446492001e-04
    };

    inline constexpr double JUPITER_GM = 126686531.9003704;
    inline constexpr double JUPITER_MASS = JUPITER_GM / SUN_GM;
    inline constexpr double JUPITER_RADIUS = 69911.0 / KM_PER_AU;
    inline constexpr std::array<double, 3> JUPITER_POSITION =
    {
        -1.697071008754108e+00, 4.923349029644380e+00, 1.755790482005730e-02
    };
    inline constexpr std::array<double, 3> JUPITER_VELOCITY =
    {
        -7.223752894829236e-03, -2.102268198382211e-03, 1.703255870248536e-04
    };

    inline constexpr double SATURN_GM = 37931206.23436167;
    inline constexpr double SATURN_MASS = SATURN_GM / SUN_GM;
    inline constexpr double SATURN_RADIUS = 58232.0 / KM_PER_AU;
    inline constexpr std::array<double, 3> SATURN_POSITION =
    {
        9.504274336121524e+00, 2.522057109373251e-01, -3.828039976412389e-01
    };
    inline constexpr std::array<double, 3> SATURN_VELOCITY =
    {
        -4.561853105511509e-04, 5.564228351231018e-03, -7.827714242349572e-05
    };

    inline constexpr double URANUS_GM = 5793951.256527211;
    inline constexpr double URANUS_MASS = URANUS_GM / SUN_GM;
    inline constexpr double URANUS_RADIUS = 25362.0 / KM_PER_AU;
    inline constexpr std::array<double, 3> URANUS_POSITION =
    {
        9.877243613377043e+00, 1.679447879433271e+01, -6.558795503270913e-02
    };
    inline constexpr std::array<double, 3> URANUS_VELOCITY =
    {
        -3.419297179974940e-03, 1.810589188096015e-03, 5.115484295657599e-05
    };

    inline constexpr double NEPTUNE_GM = 6835103.145462294;
    inline constexpr double NEPTUNE_MASS = NEPTUNE_GM / SUN_GM;
    inline constexpr double NEPTUNE_RADIUS = 24622.0 / KM_PER_AU;
    inline constexpr std::array<double, 3> NEPTUNE_POSITION =
    {
        2.986905504189742e+01, 5.134050145418825e-01, -6.989358025499135e-01
    };
    inline constexpr std::array<double, 3> NEPTUNE_VELOCITY =
    {
        -7.476965458988524e-05, 3.156853330784908e-03, -6.356541071447219e-05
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
        -1.763840391885575e-01, 9.644274663123614e-01, 2.844946205616522e-04
    };

    /// Barycentric velocity of the Moon in AU per day.
    inline constexpr std::array<double, 3> MOON_VELOCITY =
    {
        -1.777741124760916e-02, -2.873359211769047e-03, 3.327021959334017e-06
    };
}
