# Homework 9
This program uses a hash table to keep track of how many times a number is added. Each bucket has a linked list, so different numbers can share the same bucket.

## Build and test
Open a terminal in the `hw09` folder and use these commands:

```sh
make
make test
make memcheck
make clean
```

`make` builds the test program, `make test` runs all the tests, `make memcheck` checks for memory problems using sanitizers, and `make clean` removes built programs. Each test prints PASS or FAIL.

## Why Table 2 gives those results.
    With 1000 buckets, the numbers 10, 20, 30, and so on repeat bucket numbers after 100 different buckets, so each of those buckets ends up with 10 keys. With 1009 buckets, those 1000 multiples of 10 go into different buckets because 1009 and 10 have no common factor so the longest chain is 1.
