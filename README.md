# CFLAP++

<p align="center">
  <img src="assets/readme-logo.png" alt="CFLAP++ logo" width="360">
</p>

CFLAP++ is a JFLAP-inspired editor and simulator for **linear bounded automata
(LBAs)**. It is written in C++20 and currently uses the native Windows API and
GDI for its desktop interface.

**Development note:** This project was developed with AI assistance, guided by
the project author.

> **Platform:** This version supports Windows only. The earlier Qt
> cross-platform port has been rolled back; Linux is not currently supported.

## Features

- Create, move, rename, and delete states; mark start and accepting states.
- Create transitions by dragging from one state to another, then edit their
  read/write symbols and head movement.
- Configure the input alphabet and blank symbol.
- Simulate nondeterministic machines and inspect an accepting computation.
- Save and open `.lba` automata.
- Zoom with the mouse wheel and pan with the Pan tool.
- Automatically suggest increasing `q0`, `q1`, ... state names.

## Getting started

### Requirements

- Windows 10 or later
- CMake 4.3 or later
- A C++20 compiler and Windows SDK
- Ninja (recommended; included with CLion)

The project has no third-party GUI or test-framework dependencies. CLion with
its bundled MinGW toolchain is the development setup used for the project.

### Build

From PowerShell in the project directory:

```powershell
cmake -S . -B build -G Ninja
cmake --build build --parallel
ctest --test-dir build --output-on-failure
.\build\CFLAP__.exe
```

In CLion, open the project directory, select a Windows C++ toolchain, then
build and run the `CFLAP__` target. When launching MinGW-built programs outside
the IDE, make sure the selected toolchain's `bin` directory is on `PATH` so its
runtime libraries can be found.

## Using the editor

1. Choose **Place State**, then click the canvas. New states receive the next
   available numbered `q` name.
2. Choose **Add Transition**, then drag from a source state to a destination
   state. Double-click a state or transition to open its properties.
3. Use **Set Start**, **Toggle Accept**, or the properties panel to configure
   the machine. Set the input alphabet and blank symbol in the LBA settings.
4. Enter an input and run the simulation. The result panel reports acceptance
   or rejection and displays an accepting trace when one exists.
5. Use **Save** and **Open** to persist automata as `.lba` files. Use the
   mouse wheel to zoom; select **Pan** and drag the canvas to move around it.

## Simulation model

The simulator explores nondeterministic choices with breadth-first search. A
machine accepts if any branch reaches an accepting state; the returned trace is
the shortest accepting branch found. The simulator remembers visited
configurations to terminate loops and stops after 250,000 unique configurations.
Reaching that cap is reported as inconclusive rather than as rejection.

The tape has exactly `max(1, input length)` cells: an empty input starts on one
blank cell, and a head move beyond either end blocks that branch. Each
transition reads the current cell, writes its replacement, and then moves left
(`L`), right (`R`), or stays in place (`S`).

## Automaton files

Files use a versioned, line-oriented `CFLAP_LBA` format. Version 2 stores the
input alphabet, the blank symbol as a numeric character code, the start-state
name, the next state-name ID, state names and canvas positions, accepting flags,
and transitions. Version 1 files remain supported; their next state-name ID is
inferred when loaded.

Loading is transactional: malformed files are rejected without replacing the
automaton currently open in the editor.

## Project layout

- `include/cflap/` — automaton model and public core interfaces.
- `src/core/` — simulation, validation, persistence, and state-name logic.
- `src/ui/` — Win32 window, canvas renderer, toolbar, sidebar, and theme.
- `tests/` — dependency-free tests for the core modules.

## Tests

The `CFLAPTests` target exercises:

- Nondeterministic acceptance, shortest traces, tape writes, bounded head
  movement, loop detection, and the configuration limit.
- Model validation for state names, transitions, symbols, and draft machines.
- Versioned file round-trips, legacy-file migration, malformed input, and
  transactional load failures.
- Automatic state-name parsing, synchronization, monotonic numbering, and
  exhaustion handling.

Run the suite with `ctest --test-dir build --output-on-failure`.
