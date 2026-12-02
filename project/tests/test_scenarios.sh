#!/bin/sh
# This also works by itself after 'make'.
set -eu
for name in normal rain threshold midnight wrap unexpected; do
    ./irrigation "scenarios/$name.txt" > "scenarios/$name.actual"
    diff -u "scenarios/$name.expected" "scenarios/$name.actual"
    rm -f "scenarios/$name.actual"
    echo "PASS scenario: $name"
done
for name in report no_anomalies; do
    ./irrigation "scenarios/$name.txt" --report > "scenarios/$name.actual"
    diff -u "scenarios/$name.expected" "scenarios/$name.actual"
    rm -f "scenarios/$name.actual"
    echo "PASS report scenario: $name"
done
