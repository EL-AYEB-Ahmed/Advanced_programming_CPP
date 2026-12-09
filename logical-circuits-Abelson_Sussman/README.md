# Logic circuit simulator in C++

This is a small logic circuit simulator I wrote in C++ for a school lab. The fun part is how it's built: almost everything is shared pointers, weak pointers and lambdas, and with very little code you get a working event-driven simulator that can run gates, XORs and multi-bit adders.

## The idea

The design comes from *Structure and Interpretation of Computer Programs* (Abelson, Sussman & Sussman). The surprising choice there is that the basic building block isn't the gate, it's the **wire**.

- A **wire** has a state (on or off) and a list of actions.
- An **action** is a function that runs whenever the wire changes state.
- A **gate** is just an action: it reads its input wires, computes the output and sets the output wire.

So a gate is registered on each of its input wires. When an input changes, the gate runs and updates its output, which can trigger other gates, and so on through the circuit.

One wire can feed several gates, and one gate listens to several wires, so ownership gets tangled quickly. That's why the whole thing relies on smart pointers.

I didn't write a single class. Everything is built from STL types (`std::function`, `std::shared_ptr`, `std::weak_ptr`, `std::tuple`, `std::list`, `std::multimap`) plus a few type aliases and inline functions, all in `gate.hpp`.

## The building blocks

### Actions

An action is a function that takes nothing and returns nothing: a frozen computation that can be run later, on demand.

```cpp
using action_type = std::function<void ()>;
using ref_action  = std::shared_ptr<action_type>;
using wref_action = ref_action::weak_type;
```

`gate::action(...)` wraps a lambda in a shared pointer, and `gate::execute(...)` runs it.

### Wires

A wire is a pair made of its state and the actions it has to trigger:

```cpp
using wire_type = std::tuple<bool, std::list<wref_action>>;
using ref_wire  = std::shared_ptr<wire_type>;
```

Wires only keep **weak** pointers to their actions. That way, if a gate disappears, the wire can notice and remove the dead entry instead of keeping it alive forever. The actions only run when the state really changes, not every time it's set.

### The agenda

The simulation is event-driven: instead of ticking a clock, it jumps from one state change to the next. The agenda keeps the current time and a time-ordered queue of requests like "set this wire to this value at time t".

```cpp
using request_type = std::tuple<ref_wire, bool>;
using queue_type   = std::multimap<double, request_type>;
using agenda_type  = std::tuple<double, queue_type>;
using ref_agenda   = std::shared_ptr<agenda_type>;
```

I used a `std::multimap` rather than a `std::map` because several things can happen at the same instant, so keys (times) have to be allowed to repeat.

### Display and probes

There are a few formatting helpers (`std::setw`, `std::fixed`, etc.) to print clean, aligned timelines. A **probe** can be attached to any wire to print each change along with the time it happened.

## Gates

Each gate has a delay, to mimic the time a real gate takes to switch:

| Gate | Delay |
|------|-------|
| AND  | 0.5   |
| OR   | 0.5   |
| NOT  | 0.1   |

Here's what memory looks like with two AND gates sharing wires. Solid arrows are shared pointers (ownership) and dotted arrows are weak pointers:

```mermaid
flowchart LR
    a((a)) -.-> A[AND A]
    b((b)) -.-> A
    b -.-> B[AND B]
    c((c)) -.-> B
    A --> c
    A --> a
    A --> b
    B --> b
    B --> c
    B --> d((d))
```

The gates own their wires, while the wires only point weakly back to the gates they trigger.

## Circuits

### XOR

Instead of writing XOR as a new primitive, I built it out of the gates I already had:

$$a \oplus b = (a \lor b) \land \lnot(a \land b)$$

```mermaid
flowchart LR
    a((a)) --> OR
    b((b)) --> OR
    a --> AND1[AND]
    b --> AND1
    AND1 --> NOT
    OR --> AND2[AND]
    NOT --> AND2
    AND2 --> out((a XOR b))
```

### n-bit adder

At this point `gate.hpp` was finished and I didn't touch it anymore. The adder lives in its own file, `adder.hpp`, and only uses the library.

I first built a **1-bit full adder** (two input bits plus a carry in, giving a sum and a carry out). Then a function takes a number of bits `n` and chains `n` of them together, each carry out feeding the next carry in.

```mermaid
flowchart RL
    FA0[1-bit adder 0] -- carry --> FA1[1-bit adder 1]
    FA1 -- carry --> FA2[1-bit adder 2]
    FA2 -- carry --> FAn[...]
    a0((a0)) --> FA0
    b0((b0)) --> FA0
    a1((a1)) --> FA1
    b1((b1)) --> FA1
    a2((a2)) --> FA2
    b2((b2)) --> FA2
    FA0 --> s0((s0))
    FA1 --> s1((s1))
    FA2 --> s2((s2))
```

Since every gate has a delay, you can actually watch the carry move through the adder in the simulation output, which is a nice way to see why ripple-carry adders get slow as they grow.

![Simulation output](images/simulation-output.png)

## Building and running

Each step has its own test file:

```bash
g++ -std=c++20 -pedantic -Wall -I. -o test test-001-001-display.cpp
./test
```

The tests go from the basics (`test-001-*`: display, actions, wires) to the agenda (`test-002-*`) and then to probes and gates (`test-003-*`: probes, AND, XOR).
