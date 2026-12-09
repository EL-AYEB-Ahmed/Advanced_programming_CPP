#include <iostream>
#include <iterator> // for back_inserter
#include <complex>
#include <numbers>

#include <boids.hpp>

#define NB_FRAMES  1000
#define IMAGE_SIDE 800
#define DT 5e-3

using namespace std::complex_literals;

namespace change {
  inline void none(boids::agent* that, boids::simulator* sim_ptr) {}
  
  inline void turn(boids::agent* that, boids::simulator* sim_ptr) {
    // We do not care about other agents.
    that->location.orientation *= std::polar(1., .05);
  }
}

int main(int argc, char* argv[]) {

  boids::simulator sim {};

  // Let us add agents
  
  auto out = std::back_inserter(sim.agents);
  *(out++) = boids::bird({.position = .2 + .3i, .orientation = std::polar(1., std::numbers::pi / 3)});
  *(out++) = boids::bird({.position = .6 + .7i, .orientation = std::polar(1., 0.)});
  *(out++) = boids::tree(.5 + .5i);

  // We set the change functions for our simulation.
  
  sim.vtable_change[boids::kinds::bird] = change::turn;
  sim.vtable_change[boids::kinds::tree] = change::none;

  // We make a movie then.
  
  for(unsigned int i = 0; i < NB_FRAMES; ++i) {
    sim.timestep(DT); 
    sim.to_ppm(IMAGE_SIDE);
  }
  std::cout << std::endl;

  return 0;
}
