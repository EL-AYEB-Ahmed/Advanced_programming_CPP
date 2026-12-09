#pragma once

// System files have no error, so it is a good idea to include them
// before yours. If you forget to close a brace in yours, and include
// a file system after, the syntax error may appear in the system file,
// which is confusing...

#include <iomanip>   // for formatting.
#include <fstream>   // for files
#include <iostream>  // for string streams

#include <array> 
#include <vector>

#include <random>

#include <algorithm> // for std::fill

// We will need to "talk about" what's defined
// in these file... do not care about recursive
// includes that can be redundant... The directive
// #opragma once does the jobs.

#include <boidsTorus.hpp>
#include <boidsAgent.hpp>

namespace boids {

  // This is a color
  using rgb = std::array<unsigned char, 3>; // 3 bytes, red, blue and green component, each in [0, 255].
  
  struct simulator {
    unsigned int ppm_rank;                            // The frame number.
    rgb background_color;
    std::vector<rgb> img_buffer;                      // Memory for storing pixels.
    std::vector<agent> agents;                        // The simulated agents.
    std::array<rgb, boids::kinds::nb> color_of_kind;  // color_of_kind[bird] contains the color of a bird.

    using virtual_move_type = void (*)(boids::agent* that, double dt);
    using virtual_change_type = void (*)(boids::agent* that, simulator* sim);
    
    std::array<virtual_move_type, boids::kinds::nb> vtable_move;   // The virtual table for move functions.
    std::array<virtual_change_type, boids::kinds::nb> vtable_change;   // The virtual table for change functions.

    std::mt19937 gen; // This is a pseudo-random serie.
    std::uniform_real_distribution<double> pos;
    std::uniform_real_distribution<double> angle;	      
    
    simulator()
      : ppm_rank(0),
	background_color({255, 255, 255}), // white
	img_buffer(),
	agents(),
	color_of_kind({{
	  {255, 0, 0},  // birds are red.
	  {0, 150, 0}   // trees are dark green.
	}}),
	vtable_move({
	    boids::behaviors::move::by_default,
	    boids::behaviors::move::none
	}),
	vtable_change(),
	gen(std::random_device()()),  // std::random_device()() gives a seed from the current system time.
	pos(0., 1.),                  // uniform in [0, 1[
	angle(0., 2*std::numbers::pi) // uniform in [0, 2pi[
    {
    }

    torus::complex random_position()    {return {pos(gen), pos(gen)};}
    torus::complex random_orientation() {return std::polar(1., angle(gen));}
    torus::pose    random_pose()        {return {.position = random_position(), .orientation = random_orientation()};}

    // The timestep method is modified during the labwork. Uncomment
    // the approriate macro definition below to activate the one you
    // want. This setting is only there because this code is the
    // solution of a labwork.

    // #define TIMESTEP_SOLUTION_ONE
    //#define TIMESTEP_SOLUTION_TWO
#define TIMESTEP_SOLUTION_THREE

#ifdef TIMESTEP_SOLUTION_ONE
    void timestep(double dt) {
	for(auto& a : agents) a.virtual_move_ptr(&a, dt);
    }
#endif
    
#ifdef TIMESTEP_SOLUTION_TWO
    void timestep(double dt) {
	for(auto& a : agents) vtable_move[a.kind](&a, dt);
    }
#endif

    
#ifdef TIMESTEP_SOLUTION_THREE
    void timestep(double dt) {
	for(auto& a : agents) vtable_change[a.kind](&a, this);
	for(auto& a : agents) vtable_move[a.kind](&a, dt);
    }
#endif

    

    void to_ppm(unsigned int image_side) {
      // Nota: the img_buffer is not reallocated at each call to
      // to_ppm, so we save time. Resizing to a size the vector
      // already has takes no time.
      img_buffer.resize(image_side * image_side); // We (re)allocate enough memory space for the image.
      std::fill(img_buffer.begin(),
		img_buffer.end(),
		background_color); // We paint everything in white.

#define boidsSPOT_RADIUS 2
      for(auto& agent : agents) {
	auto color = color_of_kind[agent.kind];
	int w = std::real(agent.location.position) * image_side; // w in [0...image_side[
	int h = std::imag(agent.location.position) * image_side; // h in [0...image_side[
	h = image_side - 1 - h;                                  // h in [0...image_side[
	// Warning: having signed int here is important, since we
	// count on substration results to be negative.
	// Intervals are [xmin..xmax[.
	int hmin = std::max(0, h - boidsSPOT_RADIUS);
	int hmax = std::min((int)image_side, h + boidsSPOT_RADIUS);
	int wmin = std::max(0, w - boidsSPOT_RADIUS);
	int wmax = std::min((int)image_side, w + boidsSPOT_RADIUS);
	auto begin = img_buffer.begin() + (hmin * image_side + wmin); // This is the only product we make.
	for(h = hmin; h < hmax; ++h, begin += image_side) {
	  auto it = begin;
	  for(w = wmin; w < wmax; ++w) *(it++) = color;
	}
      }
      

      std::ostringstream filename;
      filename << "frame-"
	       << std::setw(6) << std::setfill('0') << ppm_rank++ // e.g. 000231
	       << ".ppm";
      std::ofstream ppm_file {filename.str()}; // We open the file for writing (ofstream)

      ppm_file << "P6\n"                                  // This is the tag for binary 24bit ppm images.
	       << image_side << ' ' << image_side << '\n' // We tell the width and height of our image.
	       << "255\n";                                // This is required by the ppm format.
    
      char* buffer = (char*)(std::data(img_buffer));
      // This is the adress of the bunch of bytes containing the
      // image. The next "write" function expects it as a char*.
      ppm_file.write(buffer, img_buffer.size() * 3);

      // This enables to print filenames always on the same line.
      std::cout << filename.str() << "\r" << std::flush;

      // The file is automatically closed here when ppm_file us unstacked from the scope.
    }
  };

}
