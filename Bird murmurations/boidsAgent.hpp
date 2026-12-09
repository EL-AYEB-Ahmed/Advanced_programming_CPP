#pragma once

// We will need to "talk about" what's defined
// in boidsTorus.hpp in this boidsAgent.hpp file,
// so we include boidsTorus.hpp.
#include <boidsTorus.hpp>


namespace boids {

  namespace kinds {
    // This is a way to define numbers (like macros) known at
    // compiling time.
    constexpr unsigned int bird = 0; // boids::kinds::bird <=> 0 in the code.
    constexpr unsigned int tree = 1; // boids::kinds::tree <=> 1 in the code.
    constexpr unsigned int nb   = 2; // boids::kinds::nb is the number of kinds we will have.
  }
  
  struct agent {
    unsigned int kind;     // Tells what kind of agent it is.
    torus::pose location;  // This is where it is and how it is oriented.
    double velocity;       // This is the motion speed of the agent.

    // Virtuals
    using virtual_move_type = void (*)(agent* that, double dt); // This will be moved in the simulator definition when getting into "virtual table" section.
    virtual_move_type virtual_move_ptr; // This will be removed when getting into "virtual table" section.

    agent(unsigned int kind, const torus::pose& location, double velocity)
      : kind(kind), location(location), velocity(velocity),
	virtual_move_ptr(nullptr) {}

  };
  
  namespace behaviors {
    namespace move {
  
      void by_default(agent* that, double dt) {
	that->location.position += that->velocity * that->location.orientation * dt;
	torus::keep_inside(that->location.position);
      }

      void none(agent* that, double dt) {}
    }
  }
  
  // Here are agent factories
  agent bird(const torus::pose& location) {
    agent res {kinds::bird, location, 1.0};
    res.virtual_move_ptr = behaviors::move::by_default; // This will be remove when getting into "virtual table" section.
    return res;
  }
  
  agent tree(const torus::complex& position) {
    agent res {kinds::tree, {.position = position, .orientation = std::polar(1., 0.)}, 0.0};
    res.virtual_move_ptr = behaviors::move::none; // This will be remove when getting into "virtual table" section.
    return res;
  }

  
}
