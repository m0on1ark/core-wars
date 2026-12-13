# Core Wars

A [Core War](https://en.wikipedia.org/wiki/Core_War) simulator written in modern C++23.

Core War is a programming game: two programs, called **warriors**, are loaded into a shared circular memory (the **core**) and take turns executing one instruction at a time. Each warrior tries to make its opponent execute a `DAT` instruction, which kills the process. The last warrior with live processes wins.

This project includes:

- a **parser** for Redcode, the assembly language warriors are written in
- a **virtual machine** (MARS) that runs the battle
- a **console visualizer** that animates the core in the terminal

## How it works

```
warriors/*.red ──► Parser ──► Instructions ──► VirtualMachine ──► ConsoleVisualizer
                                                 │      ▲
                                                 ▼      │
                                                Core (circular memory)
```

1. **Parser** (`parser.hpp`) reads a `.red` file line by line. It removes `;` comments and turns each line into an `Instruction` (opcode, optional modifier, and two operands with addressing modes). Bad input throws a `ParserException` with an error message.
2. **Core** (`core.hpp`) is a fixed-size array of instructions. Every address is taken modulo the core size, so memory wraps around and has no edges.
3. **Warrior** (`warrior.hpp`) holds a warrior's code and a queue of its process counters. `SPL` adds a new process to the queue. Each warrior can have at most 64 processes.
4. **VirtualMachine** (`vm.hpp`) loads both warriors into the core and switches between them each step. On a warrior's turn, one of its processes executes one instruction. The game ends when only one warrior is alive (it wins), when both are dead, or when the cycle limit is reached (a draw).
5. **ConsoleVisualizer** (`visualizer.hpp`) redraws the whole core every step using ANSI colors. Each cell is colored by the warrior that last wrote to it, and the current program counters are highlighted.

The VM and the visualizer only communicate through the abstract `Game` interface (`game.hpp`), so you can swap in another frontend without touching the engine.

![Deployment diagram](docs/deployment-diagram.png)

## Supported Redcode

| Category         | Supported                                                         |
|------------------|-------------------------------------------------------------------|
| Opcodes          | `DAT` `MOV` `ADD` `SUB` `JMP` `JMZ` `JMN` `DJN` `CMP` `SLT` `SPL` |
| Modifiers        | `.A` `.B` `.AB` `.BA` `.F` `.X` `.I`                              |
| Addressing modes | `#` immediate, `$` direct (default), `*` `@` indirect, `{` `<` predecrement, `}` `>` postincrement |
| Comments         | everything after `;`                                              |

## Building

You need CMake ≥ 3.28 and a compiler with C++23 support (`<print>` and `std::format`), for example GCC 14+ or a recent Clang.

```bash
cmake -S . -B build
cmake --build build
```

The project compiles with `-Wall -Werror -Wpedantic`, so any warning fails the build.

## Running

```bash
# default match: imp vs dwarf
./build/core_wars

# any two warriors
./build/core_wars warriors/splitter.red warriors/carpet.red
```

Run it from the repository root: the default match loads `warriors/imp.red` and `warriors/dwarf.red` by relative path.

Default battle settings (in `main.cpp`): core size 800, at most 10,000 cycles, warrior 1 loaded at address 0, warrior 2 at address 400.

### Included warriors

| File           | Strategy |
|----------------|----------|
| `imp.red`      | `MOV 0, 1`: copies itself one cell forward forever. |
| `dwarf.red`    | Drops a `DAT` bomb every 4 cells across the core. |
| `sniper.red`   | A bomber with a step of 5. |
| `carpet.red`   | Fills memory ahead of itself with `DAT` using postincrement addressing. |
| `splitter.red` | Uses `SPL` to start new processes while bombing the core. |

To write your own warrior, create a `.red` file with one instruction per line and pass it as an argument.

## Tests

Unit tests use [GoogleTest](https://github.com/google/googletest), which CMake downloads automatically.

```bash
cmake -S . -B build -DBUILD_UNIT_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

The tests cover the parser, the core (address wrapping), warrior process handling, and the VM's instruction semantics.

## Project structure

```
.
├── include/        public headers (core, instruction, parser, vm, warrior, game, visualizer)
├── src/            implementation, built as the core_wars_lib static library
├── tests/          GoogleTest unit tests
├── warriors/       sample Redcode warriors
├── docs/           diagrams
└── main.cpp        CLI entry point
```
