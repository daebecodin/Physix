/*
 * 
 */
#include "system.h"

int main() 
{
    const Preset preset = Preset::SunEarth;
    auto system = System<double>::build_preset(preset);

    Physix::Plot::Options options;
    options.x_label = "x (AU)";
    options.y_label = "y (AU)";
    system.plot(options);

    return 0;

}
