# ECE 361 Project 6 - Summary

I made a watering controller for three zones using C and the iom361
hardware simulator. Each zone waters for 120 seconds, and it soaks for
60 seconds between zones. Rain or humidity at 90% makes it stop. The
interrupted zone starts over after the weather clears.

The project uses a state machine, sensor conversion, UTC timestamps, a
32-bit status word, a balanced binary search tree, and a 16-reading
circular buffer. It also makes a report about humidity jumps bigger than
8 percentage points.

`make` builds the program, `make test` checks it, and `make clean` removes
built files. The tests cover watering, rain, edge cases, midnight, the
buffer, the tree, and the report.
