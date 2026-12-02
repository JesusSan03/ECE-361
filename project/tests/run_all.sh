#!/bin/sh
# Keep checking after a failure, then print one final test count.
# Using separate unit tests means a crash in one doesn't hide the others.
passed=0
failed=0
for name in sensor fsm status compare store aux clock report scenario io; do
    if ./unit_tests "$name"; then
        passed=$((passed + 1))
    else
        echo "FAIL unit: $name"
        failed=$((failed + 1))
    fi
done
for name in normal rain threshold midnight wrap unexpected; do
    if ./irrigation "scenarios/$name.txt" > "scenarios/$name.actual" &&
       diff -u "scenarios/$name.expected" "scenarios/$name.actual"; then
        echo "PASS scenario: $name"
        passed=$((passed + 1))
    else
        echo "FAIL scenario: $name"
        failed=$((failed + 1))
    fi
    rm -f "scenarios/$name.actual"
done
for name in report no_anomalies; do
    if ./irrigation "scenarios/$name.txt" --report > "scenarios/$name.actual" &&
       diff -u "scenarios/$name.expected" "scenarios/$name.actual"; then
        echo "PASS report scenario: $name"
        passed=$((passed + 1))
    else
        echo "FAIL report scenario: $name"
        failed=$((failed + 1))
    fi
    rm -f "scenarios/$name.actual"
done
# Bad command-line options must return an error instead of pretending to work.
if ./irrigation scenarios/normal.txt --bad-option > /dev/null 2>&1; then
    echo 'FAIL: unknown option should be rejected'
    failed=$((failed + 1))
else
    echo 'PASS: unknown option rejected'
    passed=$((passed + 1))
fi
printf 'Tests passed: %s, failed: %s\n' "$passed" "$failed"
test "$failed" -eq 0
