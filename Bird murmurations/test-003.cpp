#include <iostream>
#include <iterator> // for back_inserter
#include <complex>
#include <numbers>

#include <boids.hpp>

#define NB_FRAMES  1000
#define IMAGE_SIDE 800
#define DT 5e-3

using namespace std::complex_literals;

int main(int argc, char* argv[]) {

  boids::simulator sim {};

  // Let us add agents
  //    --> we use bird and tree factories to get our agents.
  
  auto out = std::back_inserter(sim.agents);
  *(out++) = boids::bird({.position = .2 + .3i, .orientation = std::polar(1., std::numbers::pi / 3)});
  *(out++) = boids::bird({.position = .6 + .7i, .orientation = std::polar(1., 0.)});
  *(out++) = boids::tree(.5 + .5i);
  

  // No need to set moving functions for each agent ! This is done by the factories.

  // We make a movie then.
  
  for(unsigned int i = 0; i < NB_FRAMES; ++i) {
    sim.timestep(DT); 
    sim.to_ppm(IMAGE_SIDE);
  }
  std::cout << std::endl;

  return 0;
}
