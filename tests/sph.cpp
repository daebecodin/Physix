#include "physics/sph.h"
#include <iostream>
#include <string>

using namespace sim::sph;

void require(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}
void near(double a, double b, double tolerance, const std::string& message) {
    require(std::abs(a-b) <= tolerance, message);
}
template<class F> void rejects(F action) {
    bool rejected = false;
    try { action(); } catch (const std::invalid_argument&) { rejected = true; }
    require(rejected, "Invalid input was accepted");
}
double energy(const std::vector<Particle>& p) {
    double result = 0;
    for (const auto& a : p) result += a.mass*(a.internal_energy + 0.5*detail::dot(a.velocity,a.velocity));
    return result;
}

void check_tree() {
    Options options;
    options.gravitational_constant = 1;
    std::vector<Particle> grains;
    for (int i = 0; i < 512; ++i) {
        Particle p;
        p.position = {0.2*(i%8), 0.2*((i/8)%8), 0.2*(i/64)};
        p.mass = 0.001*(1+i%3);
        p.velocity = {0.01*(i%7), 0, 0};
        p.grain_radius = 0.101;
        p.fluid = false;
        grains.push_back(p);
    }
    const auto direct = Solver(options).evaluate(grains);
    options.tree_threshold = 0;
    const auto tree = Solver(options).evaluate(grains);
    Vec force{};
    double error = 0, norm = 0;
    for (std::size_t i = 0; i < grains.size(); ++i) {
        force += tree.acceleration[i]*grains[i].mass;
        const auto difference = detail::difference(tree.acceleration[i], direct.acceleration[i]);
        error += detail::dot(difference, difference);
        norm += detail::dot(direct.acceleration[i], direct.acceleration[i]);
    }
    require(std::sqrt(error/norm) < 0.03, "Tree force accuracy");
    require(detail::dot(force,force) < 1e-24, "Tree momentum balance");
    near(tree.suggested_dt, direct.suggested_dt, 1e-14, "Dense grain contact limit");
}

int main() {
    try {
        check_tree();
        Options options; options.gravitational_constant = 0;
        Solver solver(options);
        // Independent spherical volume integral checks 3D kernel normalization.
        double integral = 0;
        constexpr int slices = 20000;
        for (int i=0;i<slices;++i) {
            double r=(i+0.5)*2.0/slices;
            integral += 4*std::numbers::pi*r*r*solver.kernel(r)*2.0/slices;
        }
        near(integral,1,1e-9,"Kernel normalization");
        near(solver.kernel(2),0,0,"Kernel support");
        near(solver.kernel_derivative(0),0,0,"Kernel origin");
        for (double r : {0.2,0.9,1.0,1.5,1.99})
            near(solver.kernel_derivative(r),(solver.kernel(r+1e-6)-solver.kernel(r-1e-6))/2e-6,1e-9,"Kernel gradient");
        std::vector<Particle> pair{{{-0.3,0,0},{0.1,0,0},2,1},{{0.3,0,0},{-0.2,0,0},3,0.7}};
        auto rates=solver.evaluate(pair);
        near(rates.density[0],2*solver.kernel(0)+3*solver.kernel(0.6),1e-14,"Density self term");
        require(rates.acceleration[0][0]<0,"Pressure must repel");
        for(int k=0;k<3;++k) near(2*rates.acceleration[0][k]+3*rates.acceleration[1][k],0,1e-13,"Pair momentum");
        double power=0;
        for(std::size_t i=0;i<pair.size();++i)
            power+=pair[i].mass*(detail::dot(pair[i].velocity,rates.acceleration[i])+rates.energy_rate[i]);
        near(power,0,1e-13,"Compatible thermal work");
        Options inviscid=options; inviscid.viscosity_alpha=0; inviscid.viscosity_beta=0;
        require(rates.energy_rate[0]>Solver(inviscid).evaluate(pair).energy_rate[0],"Shock heating");
        auto initial=pair;
        const double initial_energy=energy(pair);
        for(int i=0;i<100;++i) solver.step(pair,0.0001);
        near(energy(pair),initial_energy,1e-7,"Integrated energy drift");
        near(2*pair[0].velocity[0]+3*pair[1].velocity[0],-0.4,1e-12,"Integrated momentum");
        auto run=[&](double dt){auto p=initial;for(int i=0;i<std::lround(0.02/dt);++i) solver.step(p,dt);return p[0].position[0];};
        const double reference=run(0.000025);
        require(std::abs(run(0.001)-reference)>3.5*std::abs(run(0.0005)-reference),"Second order convergence");
        Options gravity=options;gravity.gravitational_constant=1;gravity.gravity_softening=0.1;
        auto points=initial;for(auto& p:points)p.fluid=false;
        auto grav=Solver(gravity).evaluate(points);
        near(grav.acceleration[0][0],3*0.6/std::pow(0.36+0.01,1.5),1e-13,"Softened gravity");
        near(grav.density[0],0,0,"Point mass density exclusion");
        auto mixed=initial;mixed[1].fluid=false;
        near(solver.evaluate(mixed).density[0],2*solver.kernel(0),1e-14,"Mixed density exclusion");
        points[1].position=points[0].position;
        require(std::isfinite(Solver(gravity).evaluate(points).acceleration[0][0]),"Coincident gravity");
        bool material_seen=false;
        Solver custom(options,[&](double rho,double u,unsigned material){material_seen|=material==7;return Thermodynamics{rho*u,std::sqrt(2*u)};});
        initial[0].material=7;custom.evaluate(initial);require(material_seen,"Material EOS dispatch");
        rejects([&]{solver.step(pair,-1);});
        const auto saved=pair;
        rejects([&]{solver.step(pair,1e9);});
        near(pair[0].position[0],saved[0].position[0],0,"Rejected step mutated state");
        auto invalid=pair;invalid[0].mass=0;rejects([&]{solver.evaluate(invalid);});
        invalid=pair;invalid[0].internal_energy=-1;rejects([&]{solver.evaluate(invalid);});
        rejects([&]{Solver bad(options,[](double,double,unsigned){return Thermodynamics{-1,1};});bad.evaluate(pair);});
        rejects([]{ideal_gas(1);});
        require(solver.evaluate({}).density.empty(),"Empty state");
        std::cout << "SPH checks passed\n";
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
