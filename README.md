# The Nova Compiler

This project is a complete compiler and toolchain for **Nova**, a small, statically-typed programming language I created. The entire system is built from scratch in C++ and was developed as a deep-dive into compiler architecture, code generation, and runtime systems.

The main goal of this project was to build and compare two different execution backends for the same language:
1.  A simple, portable **stack-based Virtual Machine (VM)** that interprets custom bytecode.
2.  A high-performance **Just-In-Time (JIT) Compiler** that translates that bytecode into native x86-64 machine code at runtime.

## Core Features

*   **Custom Language (Nova):** A C-style language with static typing (`int64_t`, `bool`, `string`), functions, structs, arrays, and control flow.
*   **Complete Frontend:** Includes a handwritten lexer, recursive descent parser, and a semantic analyzer for type checking.
*   **Dual Execution Backends:**
    *   **VM Interpreter:** Safe, portable, and easy to debug.
    *   **JIT Compiler:** Translates bytecode to x86-64 machine code for maximum performance.
*   **Custom Bytecode IR:** The compiler frontend generates a custom bytecode format that serves as the Intermediate Representation for both backends.
*   **REPL:** An interactive "Read-Eval-Print Loop" for testing code snippets.

## Project Structure

```
/
├── bin/              # Compiled executables (nova, nova-repl)
├── build/            # Intermediate object files (.o)
├── examples/         # Nova source code examples
├── include/          # Header files for all compiler components
├── src/              # C++ source code for the compiler
└── Makefile          # The main build script
```

## Building the Compiler

The project uses a standard `Makefile` for building. You will need `g++` (or another C++17 compatible compiler) and `make`.

1.  **Clean the project (optional):**
    ```bash
    make clean
    ```

2.  **Build all executables:**
    ```bash
    make
    ```
    This command compiles all source files and links them into the final executables located in the `bin/` directory.

## How to Use the Compiler

### Running a File

The main executable is `bin/nova`. By default, it uses the slower, more portable VM backend.

```bash
# Execute a file using the VM interpreter
./bin/nova examples/01_syntax_and_types.nova
```

To enable the JIT compiler, use the `--jit` flag. This is where the magic happens.

```bash
# Execute the same file with the JIT for native performance
./bin/nova --jit examples/10_jit_vs_vm_benchmark.nova
```

### The Performance Benchmark

The entire point of this project is demonstrated in `examples/10_jit_vs_vm_benchmark.nova`. This program calculates the sum of integers from 1 to 20,000,000 in a tight loop.

**1. Run with the VM:**

```bash
time ./bin/nova examples/10_jit_vs_vm_benchmark.nova
```
You will notice this takes a significant amount of time (on my machine, **~80 seconds**). This is due to the overhead of the VM's interpretation loop.

**2. Run with the JIT:**
```bash
time ./bin/nova --jit examples/10_jit_vs_vm_benchmark.nova
```
This version should complete almost instantly (on my machine, **~0.01 seconds**). It is thousands of times faster because the JIT translates the entire program into optimized machine code once, and then the CPU executes that native code directly.

Both versions will produce the same correct 64-bit integer result: `200000010000000`.

### Interactive REPL

The project also includes a simple REPL for experimenting with Nova code.

```bash
./bin/nova-repl
```
You can type Nova statements directly. Type `.exit` or press Ctrl+D to quit.

## Nova Language Example

Here is a quick look at what Nova code looks like. This example calculates the 7th Fibonacci number.

```nova
// examples/04_functions_and_recursion.nova

fn greet(name: string) {
    print("Hello, " + name + "!");
}

fn factorial(n: int): int {
    if (n <= 1) {
        return 1;
    }
    return n * factorial(n - 1);
}

greet("Nova Developer");
let result: int = factorial(7);
print("Factorial of 7 is:");
print(result);
```
