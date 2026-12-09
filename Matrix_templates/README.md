# Labwork on matrix templates

The goal of this programming exercise is to learn how to write the main forms of templates and to use some of their features, like **partial specialization** or **conditional branching** (`if constexpr`).

To this end, we develop a class template for mathematical matrices, very similar in its principle to the class template `Vector` developed in section *"More templates"* of the subject *"Templates and Generic Programming"*. In particular, we consider matrices whose size $n \times m$ ($n$ is the number of rows, $m$ the number of columns) is fixed at compile time and can therefore be stored in a fixed-size array `std::array<...>`.

Matrices can then be created very quickly as local variables, directly on the call stack, without storing components in the heap through dynamic allocation (`new`). This feature can be used intensively to perform intermediate computations very efficiently. Integrating the matrix dimensions into the template parameters also makes these dimensions an inherent part of the matrix type, so that matrices with different dimensions are considered to be of different types. This is particularly useful to detect dimension inconsistencies at compile time.

In summary, the purpose of the template class `Matrix` is to provide a **generic**, **efficient** and **strongly typed** implementation of matrices, where genericity means that the users of the template are free to choose:

- the type `Scalar` of the components on which the matrix is defined (like `double`, `float`, or any other algebraic field like `std::complex`);
- the dimensions `n` and `m` of the matrix, of type `int`.

---

## 1. Class template declaration and definition

In a file `Matrix.hpp`, implement from scratch a class template `Matrix` parameterized by `n`, `m` and `Scalar` (by default equal to `double`) that defines:

- An alias type `scalar_type` to "export" type `Scalar`.
- A constructor that sets the matrix to a scalar constant. If omitted, the scalar constant is initialized by calling its default constructor `Scalar{}`. We assume that this default constructor returns the zero of the considered field, i.e. the identity element for addition (this is true for standard numerical types like `int`, `float`, etc.).
- A copy constructor using the default definition.
- A read/write accessor `operator[](std::pair<int,int> coords)` that returns a reference of type `Scalar` to the component of the matrix at coordinates `coords`, i.e. the pair $(i, j)$ where $i$ is the row index and $j$ the column index, both starting from $0$.

### Important preliminary comments

- Templates must be declared **and defined** in the header file `.hpp` (do not use a `.cpp` file to define template functions and methods).
- For code clarity, methods and internal operators of the class are defined **outside** the class declaration, right after it.
- The scalar components of the matrix are stored in a one-dimensional `std::array`. It is a class wrapping a native array whose sole purpose is to provide utility methods like `begin`, `end` and `size`, so that loops like `for(auto& x : array) { ... }` can be used. Components are stored in this array from top to bottom, left to right.
- `operator[]` is only provided to the user in order to initialize a given component of a matrix. For the sake of efficiency, do not call it from any method or operator of `Matrix`. Write your loops by incrementing iterators instead (which are actually native C pointers for `std::array`).
- To avoid any naming conflict, declare all matrix classes and functions in a dedicated namespace `matrix`.
- Test every new method/operator with unit tests. The root directory contains a test file `test-Matrix.cpp`. This file includes `Matrix.hpp` and runs different test functions. To select which tests to compile and run, update the macro `#define QUESTION`.

---

## 2. Function / external operator template

- Add an external operator template `<<` that serializes a matrix into an output stream `std::ostream`.

**Notes:**

- Do not forget to add the right `friend` statement (see the similar example of class `Vector` in the lectures).
- Test it (see `test-Matrix.cpp`).

---

## 3. Method / internal operator templates

- Implement internal operators computing the **sum** and the **product** of two matrices.

**Notes:**

Given two matrices $A$ and $B$ of respective sizes $(n_A, m_A)$ and $(n_B, m_B)$, where $n$ is the number of rows and $m$ the number of columns:

- **Sum** $A + B$ requires that $n_A = n_B$ and $m_A = m_B$. Then $A + B$ is a matrix of size $(n_A, m_A)$ such that:

$$(A+B)_{i,j} = A_{i,j} + B_{i,j}$$

- **Product** $A \times B$ requires that $m_A = n_B$. Then $A \times B$ is a matrix of size $(n_A, m_B)$ such that:

$$(A \times B)_{i,j} = \sum_{k=1}^{m_A} A_{i,k} \times B_{k,j}$$

- Test what happens when you attempt to multiply two matrices with inconsistent dimensions.

---

## 4. Code branching with `if constexpr`

When computing a product $A \times B$ of two matrices such that $A$ is a column vector (i.e. $m_A = 1$), and thus $B$ is a row vector (i.e. $n_B = 1$), the standard implementation is particularly inefficient. Can you see why?

- Using `if constexpr` (introduced in C++17), specialize the code of the product operator when $m_A = 1$ so that the code is more efficient.

**Notes:**

- You can print debug messages to check that the right code branches are called.

---

## 5. Generation of custom compilation errors using `static_assert`

To produce interpretable error messages, implement an internal operator `operator*` that accepts as right operand **any** matrix, including those whose sizes are incompatible with the left operand (i.e. the current object `*this`). In that operator, introduce a `static_assert` statement that produces a compiler error if the dimensions are inconsistent.

---

## 6. Partial specialization of class template

Matrices, like arrays (or `std::array`), store their components directly inside the `Matrix` object. This is only possible because the matrix has a fixed size known at compile time. This property allows the matrix components to be stored directly on the stack and thus to gain performance (no dynamic allocation, no memory indirection). However, storing on the stack quickly becomes a drawback when the matrix contains many coefficients, to the point of causing a **stack overflow**.

We would therefore like the class template `Matrix` to store its components in the **heap** instead of the stack as soon as the number of components exceeds a certain threshold (for example `10000`). One simple solution is to replace `std::array` by `std::vector` when the size exceeds the threshold. We could specialize the class `Matrix` directly, but this would require duplicating all methods and operators. Instead, we introduce a template class `Storage` whose sole purpose is to store components either in an array or in a vector. Class `Matrix` then inherits from `Storage`.

- Modify your implementation accordingly:
  - Define a class template `Storage` parameterized by `Scalar`, the dimensions of the matrix, and a fourth boolean argument `stack` that tells whether `Storage` must store components in an array (if `stack` is `true`) or in a vector (if `stack` is `false`).
  - Use **partial specialization of class template** (see example in the lectures) to implement both versions (with array and with vector).
  - Make class template `Matrix` inherit from `Storage`, setting the `stack` argument to the right value. To do this, introduce a `constexpr` function:

    ```cpp
    constexpr bool best_on_stack(size_t n_rows, size_t n_columns);
    ```

    that returns `true` if and only if the components are better stored on the stack.

**Notes:**

- Do not forget to initialize the vector to the right size using method `resize`.
- Observe that `if constexpr` is pointless here, as it cannot be used to specialize attributes. Only template specialization can do it.
- You can add a static boolean flag `static const bool on_stack` in each specialization, telling whether the components are stored in an array or not.

---

## 7. Concepts

We now want to formalize and document the syntactic constraints that `Scalar` must fulfill to be an algebraic field.

- Introduce a concept `Field` that lists the syntactic constraints of an algebraic field (see the example in the lectures on generic programming). Then constrain the parameter `Scalar` of the template class `Matrix` to satisfy the concept `Field`.
- Test by instantiating an absurd matrix (e.g. a matrix defined on `std::string`) and look at the error messages.

**Notes:**

- Concepts were introduced in C++20. Be sure to compile with the option `--std=c++20` and to use a recent compiler.

---

## 8. Metaprogramming

When computing the product of two matrices $A$ and $B$, the termination test of the inner loop is particularly costly (why?).

- Update your class template to perform **loop unrolling** in the inner loop.

**Notes:**

- Be careful: the inner loop may have many iterations, so loop unrolling should not unroll all of them. We only want to group $k$ successive iterations, with $k$ typically equal to `4` or `8`.
- In a first version, you can assume that $m_A$ is a multiple of $k$. Then properly handle the remainder when $k$ does not divide $m_A$.
