# ECE 361 Project 6 - SPEC

## My Project

My irrigation controller waters three zones in order. It reads the switches
and sensor once each second. It saves every reading and prints what the
controller is doing. The iom361 files are the pretend hardware.

## States and Events

- `IDLE`: The controller is waiting for START.
- `ZONE_ACTIVE`: One valve is open and watering a zone.
- `SOAK`: All valves are closed while water soaks in.
- `RAIN_HOLD`: All valves are closed because of rain or high humidity.

These are the events I made:

- `NONE`: Nothing new happened.
- `START`: START changed from off to on.
- `WATER_DONE`: A 120-second watering phase ended (zones 1 or 2).
- `LAST_ZONE_DONE`: The 120 seconds ended for zone 3.
- `SOAK_DONE`: A 60-second soak finished.
- `RAIN_ON`: It started raining while a cycle was going.
- `RAIN_OFF`: The rain stopped and the controller can restart a zone.

## State Diagram

[IDLE]
   |
   | START
   v
[ZONE_ACTIVE: current zone]
   | \
   |  \ rain
   |   v
   | [RAIN_HOLD]
   |      |
   |      | rain clears
   |      v
   | [ZONE_ACTIVE: restart same zone]
   |
   | after 120 seconds
   v
[SOAK]
   | \
   |  \ rain
   |   v
   | [RAIN_HOLD]
   |      |
   |      | rain clears
   |      v
   | [ZONE_ACTIVE: restart same zone]
   |
   | after 60 seconds
   v
[next zone]

after zone 1 -> zone 2
after zone 2 -> zone 3
after zone 3 -> IDLE
```

## Transition Table

The code has an actual table in `fsm.c`, not a long chain of if statements.
These are the changes that matter:

| State | Event | Next state | Action |
|---|---|---|---|
| IDLE | START | ZONE_ACTIVE | Start zone 1 and its timer |
| ZONE_ACTIVE | WATER_DONE | SOAK | Turn off valves and start soak timer |
| ZONE_ACTIVE | LAST_ZONE_DONE | IDLE | Finish the cycle; zone becomes 0 |
| SOAK | SOAK_DONE | ZONE_ACTIVE | Start the next zone and its timer |
| ZONE_ACTIVE | RAIN_ON | RAIN_HOLD | Remember the interrupted zone; close valves |
| SOAK | RAIN_ON | RAIN_HOLD | Remember the next zone; close valves |
| RAIN_HOLD | RAIN_OFF | ZONE_ACTIVE | Restart that zone's 120-second timer |
| Every state | NONE | Same state | Nothing changes |
| Other events in a state | Not used there | Same state | Ignore the event |

## Extra Decisions I Made

- The START button is a press, not a level. Holding it down only counts once.
- START during watering, soaking, or rain hold does nothing.
- Rain while IDLE leaves the system in IDLE. START cannot begin in rain.
- Rain means the rain switch is on **or** humidity is at least 90.0% RH.
- Rain has priority when a timer finishes at the same second.
- Rain during watering makes that same zone restart when it clears.
- Rain during SOAK skips the rest of the soak and restarts the next zone.
- If rain comes back, the zone must start its 120 seconds over again.
- Timers finish when the timestamp difference is at least 120 or 60 seconds.
- All valves are off unless the controller is in ZONE_ACTIVE.
- A finished three-zone cycle returns to IDLE and can be started again.

## Sensor Readings and Time

A `reading_t` has a `time_t` timestamp, temperature, and humidity.
The sensor reads the two registers from iom361. It uses the AHT20 formulas
and rounds both values to one decimal place before checking the humidity.
The scenario starts at a Unix timestamp. Tick 0 is that time, and each
following tick is one second later. All printed times use UTC.

## My Binary Search Tree (K1)

A `record_t` saves the reading, the state, and the packed status word.
The key is the unique timestamp. `record_compare` only compares timestamps.
`store_t` is opaque, so other files don't see its nodes.

I used a balanced **AVL binary search tree** in `store.c`. HW8 showed me
that adding numbers in increasing order makes a normal BST turn into a
long chain. Our timestamps always arrive in order, so I used rotations
to keep this tree short. Insert and find are O(log n) because of balancing.
An in-order walk visits the readings in timestamp order and takes O(n).
Count and height take O(1), and destroy takes O(n).

The store has create, insert, find, walk with callback, count, height,
and destroy. Duplicate timestamps are rejected. There is no delete
operation because this project never removes saved records during a run.

## My Circular Buffer (S3)

The buffer holds the most recent 16 `reading_t` values. It has a fixed
array, a `head` index for the next slot, and a count. When a new value
comes in and the array is full, it overwrites the oldest value. The head
wraps around to zero after reaching the end. Index 0 means newest,
index 1 means the one before it, and so on.

Create, add, read by newest index, count, and is_full are O(1).
Destroy is O(1). As another option, I could use a linked queue. Adding
and removing at its ends can be O(1), but finding the i-th newest entry
would take O(n) without extra links or indexing. The circular array is
simpler and only uses enough memory for 16 readings.

## My Humidity Report (Q4)

The report walks through **all** saved readings in timestamp order,
using `store_walk` from `store.h` only. It compares each humidity with
the previous second's humidity. An anomaly happens when the absolute
difference is strictly **greater than 8.0 percentage points** by default.
Both an increase and a decrease count. Exactly 8.0 does not count.
The first reading has no previous reading and never counts.

The threshold is a parameter to `report_print`, so it can be changed.
The report prints `tick`, temperature, humidity, and signed change, like:

```text
tick=2 temp=20.0 rh=76.1 change=+8.1
```

If no readings qualify, it prints `No humidity anomalies.`.
The `--report` mode prints **only** these report lines, not the full trace.

## Status Word

I used HW1's `get_field` and `set_field` ideas to pack one `uint32_t`.

- Bits 0-1: State (IDLE=0, ACTIVE=1, SOAK=2, HOLD=3)
- Bit 2: Zone 1 valve
- Bit 3: Zone 2 valve
- Bit 4: Zone 3 valve
- Bits 5-6: Current zone (0 when idle)
- Bits 7-31: Unused and always zero

## RGB Colors

- IDLE: Blue
- ZONE_ACTIVE: Green
- SOAK: Yellow
- RAIN_HOLD: Red

## The Year 2038 Problem

A signed 32-bit `time_t` would overflow on January 19, 2038. The date
could turn negative and the watering timers would stop working correctly.
A 64-bit `time_t` has enough room to avoid that problem for this project.
The program also checks for clock overflow before adding a tick.

## My Thoughts About the States

I think the four given states work well. I can tell what the controller
is doing without making lots of extra states for every zone. The tricky
part is remembering which zone to restart after rain, so I save the zone
number separately. This also makes it easier to add another zone later.

## How I Tested It

The unit tests cover the sensor, state machine, status bits, timestamp
comparison, tree, buffer, clock, report, scenario reader, and iom361 I/O.
The tree test checks count and height after 1, 2, and 100 ordered inserts.
It also checks 2,000 inserts to make sure the tree does not become a chain.

The scenarios cover normal watering, buffer wrap-around, exact thresholds,
rain interruption and recovery, unexpected switch changes in every state,
a report with 31 readings, and crossing midnight. Another scenario tests
when the report has no anomalies. Each one has expected output to compare.
The test command ends by showing the pass and fail counts.
