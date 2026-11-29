#include "physics/contact.h"
#include <array>
#include <cmath>
#include <stdexcept>

int main() {
    // Both endpoints are outside the sphere, on opposite sides.
    std::array<double,6> previous{-3,0,0,0,0,0}, positions{3,0,0,0,0,0};
    std::array<double,6> velocities{60,0,0,0,0,0};
    std::array<double,2> masses{1,1000}, radii{0,1};
    sim::resolve_contacts<double>(previous,positions,velocities,masses,radii);
    if (positions[0] > positions[3]-1+1e-8)
        throw std::runtime_error("Swept particle passed through sphere");
    if (std::abs(velocities[0]+1000*velocities[3]-60)>1e-8)
        throw std::runtime_error("Contact failed momentum conservation");
    if (std::abs(velocities[0]-velocities[3])>1e-8)
        throw std::runtime_error("Inward contact velocity remains");

    // A trajectory outside the radius must not produce a collision.
    previous = {-3,2,0,0,0,0};
    positions = {3,2,0,0,0,0};
    velocities = {60,0,0,0,0,0};
    sim::resolve_contacts<double>(previous,positions,velocities,masses,radii);
    if (positions[0]!=3 || velocities[0]!=60)
        throw std::runtime_error("False positive on near miss");
}
