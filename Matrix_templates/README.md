# Matrix templates in C++

This is a small header-only matrix library I wrote as part of a C++ course on templates and generic programming. The idea was to use templates for real: class and function templates, partial specialization, `if constexpr`, `static_assert`, concepts and a bit of metaprogramming, all on one concrete example.

## The idea

The size of a matrix ($n$ rows, $m$ columns) is a template parameter, so it is fixed at compile time. That has two nice consequences:

- The components can live in a fixed-size `std::array`, so a matrix is just a local variable on the stack. There is no `new` and no heap allocation, which makes temporary matrices in the middle of a computation very cheap.
- The dimensions are part of the type. A 2×3 matrix and a 3×2 matrix are different types, so if I try to add or multiply matrices that don't fit together, the compiler stops me before the program even runs.

The scalar type is also a template parameter (`double` by default), so the same code works with `float`, `int`, `std::complex` or anything else that behaves like a field.

Everything is in the `matrix` namespace and lives in `Matrix.hpp`, since templates have to be defined in the header.

## What's inside

### The basics

- a `scalar_type` alias so the scalar type can be read back from a matrix type
- a constructor that fills the matrix with a value, or with `Scalar{}` (zero) if none is given
- the default copy constructor
- `operator[](std::pair<int,int>)` to read or write the coefficient at row `i`, column `j` (starting from 0)

The coefficients are stored row by row in a single flat array. `operator[]` is really only there so users can set values. Inside the class I never call it. I loop over the storage with iterators instead, because that's faster.

I also defined all methods and operators outside the class body, right after it, to keep the declaration easy to read.

### Printing

`operator<<` is a friend function template, so any matrix can be written to a `std::ostream`.

### Sum and product

Both are internal operators:

- $A + B$ needs two matrices of the same size, and $(A+B)_{i,j} = A_{i,j} + B_{i,j}$
- $A \times B$ needs $m_A = n_B$, gives an $n_A \times m_B$ matrix, and $(A \times B)_{i,j} = \sum_{k} A_{i,k} \, B_{k,j}$

Multiplying matrices with the wrong sizes just doesn't compile.

### A faster product with `if constexpr`

When $A$ is a column vector and $B$ is a row vector, the general algorithm still runs a whole inner loop for nothing, because each coefficient is just one multiplication $A_{i,1} \times B_{1,j}$. With `if constexpr` (C++17), the compiler picks a dedicated version of the product for that case, and the general loop isn't even compiled in.

### Clearer errors with `static_assert`

Template errors in C++ are famous for being unreadable. To fix that, I added an `operator*` that accepts a right-hand matrix of any size and checks the dimensions itself with `static_assert`. If they don't match, the compiler prints a short message saying so, instead of a wall of template errors.

### Stack or heap, depending on the size

Keeping everything on the stack is fast, but a big enough matrix will overflow it. So the storage is moved out into its own class template, `Storage<Scalar, n, m, stack>`, and `Matrix` inherits from it:

- when `stack` is `true`, the coefficients are in a `std::array`
- when `stack` is `false`, they are in a `std::vector` on the heap, resized to the right size when it's built

The two versions come from a partial specialization of `Storage`, so none of the matrix code had to be duplicated. A `constexpr` function, `best_on_stack(n_rows, n_columns)`, decides which one to use based on a size threshold (around 10,000 coefficients). Each version also has a static `on_stack` flag, which is handy for checking what was picked.

`if constexpr` can't do this job, because it can't change what members a class has. Only template specialization can.

### A `Field` concept

With C++20 I wrote a `Field` concept that lists what a scalar type needs to support (the usual arithmetic operations), and `Matrix` requires its `Scalar` to satisfy it. If you try to make something silly like a matrix of `std::string`, the compiler tells you plainly that `std::string` is not a field.

### Loop unrolling

In the product, the inner loop checks its exit condition at every single iteration, and that adds up. So I partially unrolled it with a bit of metaprogramming: the loop handles several iterations at once (usually 4 or 8) instead of one, and the leftover iterations are handled separately when the size isn't a multiple of that number.

## Tests

`test-Matrix.cpp` includes `Matrix.hpp` and has one test function per feature. Changing `#define QUESTION` picks which ones get compiled and run.

## Building

Concepts need C++20 and a fairly recent compiler:

```bash
g++ -std=c++20 -o test-Matrix test-Matrix.cpp
./test-Matrix
```
