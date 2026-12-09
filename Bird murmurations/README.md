# Boids: simulating bird murmurations in C++

![Boids simulation](images/boids.gif)

This is a 2D simulation of flocks of birds, inspired by starling **murmurations**: those huge clouds of birds that seem to move like a single living shape. I wrote it in C++ for a school lab on artificial life, and it renders the simulation as a video.

The idea comes from **boids** (Craig Reynolds' model): no bird knows anything about the flock as a whole. Each one just looks at its neighbours and adjusts its own direction, and the group behaviour emerges from all these small local decisions.

## The world

The agents live on a **2D torus**: positions are in $[0,1[^2$, and the opposite edges are glued together. A bird that leaves on the right comes back on the left, so there are no walls to deal with.

Every agent has:

- a **position**, stored as a complex number;
- an **orientation**, stored as a unit complex number $e^{i\theta}$;
- a **velocity**, a scalar telling how fast it moves forward.

Using complex numbers turned out to be really convenient. Moving an agent is a single line:

$$p \leftarrow p + v \cdot o \cdot dt$$

and rotating it is just a multiplication by $e^{i\alpha}$.

## Rendering

Every simulation step produces one frame, saved as a `.ppm` image (a very simple image format). The frames are then assembled into an `.mp4` with `ffmpeg`. Each agent is drawn as a small filled square, with a colour that depends on its kind.

Being able to *see* what the code computes was the very first thing I set up. It made bugs obvious right away, instead of having to hunt them down later.

## Different kinds of agents, without classes or inheritance

There are several kinds of agents: **birds**, which move, and **trees**, which don't. Later, you can add more, like predators.

The interesting part of this project is how the different behaviours are handled. Instead of using C++ inheritance and `virtual` methods, I built the mechanism **by hand** to understand what the compiler actually does behind the scenes.

### Step 1: function pointers

At first, each agent held a pointer to its own `move` function:

- birds point to `move::by_default` (go forward, then wrap around the torus);
- trees point to `move::none` (stay put).

The simulator just calls whatever function each agent points to, without caring what kind of agent it is.

**Factories** (`boids::bird(...)`, `boids::tree(...)`) build agents that are already set up correctly: right kind, right speed, right behaviour.

### Step 2: virtual tables

With 1,000 birds, storing the same function pointer 1,000 times is a waste of memory. So I moved the pointers into **virtual tables** stored in the simulator: one array of functions, with one entry per kind of agent.

```cpp
using virtual_move_type = void (*)(boids::agent* that, double dt);
std::array<virtual_move_type, boids::kinds::nb> vtable_move;
```

This is basically what C++ does under the hood with `virtual` methods.

There are two tables:

- `vtable_move`: how each kind of agent moves;
- `vtable_change`: how each kind of agent **decides** to change direction (and possibly speed). It receives a pointer to the simulator, so an agent can look at the others before deciding.

At each time step, every agent first decides (change), then moves.

The behaviours aren't hard-coded in the library. They're plugged in from outside before the simulation starts, so trying a new behaviour doesn't require touching the simulator at all.

## Utilities

### Randomness

The simulator owns a single `std::mt19937` generator, seeded from `std::random_device`, plus a few distributions. This makes it easy to get random positions, orientations and poses, and so to start with hundreds of birds scattered everywhere.

### Geometry on a torus

A few helpers make life on a torus easier:

- **gap**: the shortest vector between two positions, taking wrap-around into account. On a torus, $(0,0)$ and $(0.999, 0.999)$ are actually neighbours, and the gap between them is $(-0.001, -0.001)$.
- **distance**: simply $|\text{gap}(p, p')|$.
- **averaging orientations**: since orientations are unit complex numbers, they can be added and averaged directly, with no messing around with angles modulo $2\pi$. You just normalize the result.
- **dot product** on complex numbers, used to check whether another agent is in the field of view: $p'$ is visible from $p$ if $\text{dot}(o, o') > \cos(\alpha/2)$, where $o'$ is the normalized gap and $\alpha$ the vision angle.

## Behaviours

<!-- Describe here the behaviours you actually implemented, for example: -->

The flocking itself comes from the `change` functions I wrote on top of the simulator:

- **cohesion**: birds steer towards the centre of their visible neighbours;
- **alignment**: they turn towards the average direction of their neighbours;
- **separation**: they avoid getting too close to each other;
- **trees**: birds steer around them;
- **predator**: a very repulsive agent that the birds flee from.

## Project structure

```
tp-boids/
├── boidsTorus.hpp       # basic types, torus geometry
├── boidsAgent.hpp       # agents, kinds, factories
├── boidsSimulator.hpp   # simulator, virtual tables, rendering
├── boids.hpp            # includes everything
├── test-*.cpp           # step-by-step tests
└── makefile
```

## Building and running

You need `ffmpeg` installed. Then:

```bash
make movie-001.mp4   # builds test-001 and renders its video
make                 # lists the available commands
```
