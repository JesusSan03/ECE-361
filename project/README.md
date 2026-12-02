# ECE 361 Project 6 - Irrigation Controller

## What My Project Does

This is a watering controller for three garden zones. It uses the iom361
simulator to read a START switch, a rain switch, temperature, and humidity.
It also turns on the valve LEDs and changes the RGB LED color.

Each zone gets 120 seconds of water. There is a 60-second soak between
zones. If it rains or the humidity is 90% or more, the valves close.
When the rain clears, the interrupted zone starts over.

## How to Build and Run It

Open a terminal in the `project` folder, then type:

```sh
make
make test
```

To run a watering scenario:

```sh
./irrigation scenarios/normal.txt
```

To see only the humidity-change report:

```sh
./irrigation scenarios/report.txt --report
```

To test for memory problems or clean the folder:

```sh
make test-sanitize
make clean
```

`make` builds the program. `make test` runs all the unit and scenario tests.
`make test-sanitize` rebuilds with memory and undefined-behavior checks.
`make clean` removes the programs made by the compiler.

## Main Files

- `main.c`: Runs the whole program and prints the trace.
- `sensor.c`: Converts raw sensor numbers into normal readings.
- `fsm.c`: Decides which watering state comes next.
- `store.c`: Saves readings in a balanced binary search tree.
- `aux.c`: Keeps the newest 16 readings in a circular buffer.
- `report.c`: Finds humidity jumps bigger than 8 percentage points.
- `status.c`: Packs state, valve, and zone bits into one number.
- `scenario.c`: Reads changes from the scenario files.
- `calendar.c`: Prints dates and times in UTC.
- `tests/`: Unit tests and a script that checks expected output.
- `scenarios/`: Input files and the expected trace or report for each.
- `SPEC.md`: Explains the decisions I made for the project.
- `ASSIGNMENT.md`: The original assignment from the professor.
- `PROJECT_SUMMARY.md`: A short, easier summary of that assignment.

The `iom361_r4.c` and `iom361_r4.h` files came from Canvas. I did not edit them.

## How It Stores Readings

Every second the program saves a reading in the tree and circular buffer.
The tree is balanced so that timestamps arriving in order do not make a
long, slow chain. The circular buffer only keeps the newest 16 readings.

The report compares humidity with the previous second. It prints changes
that are **more than** 8 percentage points, up or down. A change of exactly
8.0 does not count.

## Tests

There are 19 checks: 10 unit-test groups, 6 normal trace scenarios, 2
report scenarios, and 1 invalid-option check. The report scenario includes
31 readings, and there is also a test for no anomalies.

The project was built and tested with GCC on Linux. The Makefile also uses
standard C11 code so it can be built with a compatible compiler on macOS.
