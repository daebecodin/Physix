#include "../../core/physics/sph.h"
#include <iomanip>
#include <iostream>
#include <random>

/** @brief Emit an animated top-down projection of a finite-thickness 3D gas disk.
 * Uses dimensionless G=1, central mass=1, and total gas mass=0.01.
 * @return Zero on success; nonzero if the simulation cannot advance.
 */
int main() {
    using namespace sim::sph;
    Options options;
    options.gravitational_constant = 1;
    options.smoothing_length = 0.22;
    options.gravity_softening = 0.08;
    Solver solver(options);
    std::vector<Particle> particles;
    particles.push_back({{0,0,0}, {0,0,0}, 1, 0, 0, false});
    std::mt19937 random(42);
    std::uniform_real_distribution<double> unit(0, 1);
    constexpr int count = 240;
    for (int i = 0; i < count; ++i) {
        const double r = std::sqrt(0.7*0.7 + unit(random)*(1.8*1.8-0.7*0.7));
        const double angle = 2*std::numbers::pi*unit(random);
        const double z = (unit(random)-0.5)*0.3;
        const double speed = std::sqrt(r*r/std::pow(r*r + z*z + 0.08*0.08, 1.5));
        particles.push_back({{r*std::cos(angle),r*std::sin(angle),z},
                             {-speed*std::sin(angle),speed*std::cos(angle),0},
                             0.01/count, 0.002});
    }
    // Put the entire isolated system in its center-of-momentum frame.
    for (int k = 0; k < 3; ++k) {
        double momentum = 0;
        for (const auto& p : particles) momentum += p.mass*p.velocity[k];
        for (auto& p : particles) p.velocity[k] -= momentum/1.01;
    }
    std::cout << R"(<!doctype html><html lang="en"><meta charset="utf-8">
<title>Physix SPH disk</title><style>body{background:#101523;color:#eee;font:16px system-ui;text-align:center}canvas{max-width:95vw;background:#080d18}button,input{margin:12px}</style>
<h1>3D gas disk · top-down view</h1><p>240 fluid elements and a moving central mass. Dimensionless units; illustrative initial conditions.</p>
<canvas id="view" width="800" height="800"></canvas><br>
<button id="play">Pause</button><input id="frame" aria-label="Frame" type="range" min="0" value="0"><span id="time"></span>
<script>const frames=[)";
    std::cout << std::setprecision(8);
    double time = 0;
    try {
        for (int frame = 0; frame < 160; ++frame) {
            if (frame) std::cout << ',';
            std::cout << '[' << time;
            for (const auto& p : particles)
                std::cout << ",[" << p.position[0] << ',' << p.position[1] << ',' << p.position[2] << ']';
            std::cout << ']';
            const double target = time + 0.04;
            while (time < target) {
                double dt = std::min({0.004, target-time, 0.8*solver.evaluate(particles).suggested_dt});
                bool advanced = false;
                for (int retry = 0; retry < 20; ++retry) {
                    try { solver.step(particles, dt); advanced = true; break; }
                    catch (const std::invalid_argument&) { dt *= 0.5; }
                }
                if (!advanced || time + dt == time) throw std::runtime_error("Could not advance disk");
                time += dt;
            }
        }
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n'; return 1;
    }
    std::cout << R"(];
const canvas=document.getElementById('view'),ctx=canvas.getContext('2d'),slider=document.getElementById('frame');
let index=0,playing=true,last=0;slider.max=frames.length-1;
document.getElementById('play').onclick=()=>{playing=!playing;document.getElementById('play').textContent=playing?'Pause':'Play'};
slider.oninput=()=>{index=Number(slider.value);draw()};
function draw(){ctx.clearRect(0,0,800,800);const f=frames[index];for(let i=1;i<f.length;i++){ctx.beginPath();ctx.fillStyle=i===1?'#ffcd67':'#75caff';ctx.arc(400+f[i][0]*155,400-f[i][1]*155,i===1?7:2.4,0,Math.PI*2);ctx.fill()}slider.value=index;document.getElementById('time').textContent=' t = '+f[0].toFixed(2)}
function tick(t){if(playing&&t-last>45){index=(index+1)%frames.length;last=t;draw()}requestAnimationFrame(tick)}draw();requestAnimationFrame(tick);
</script></html>)";
}
