# constant-time-lab

Timing side-channel measurement, byte-by-byte recovery, and constant-time comparison lab.

## Architecture

Contrasts early-exit byte comparisons against branchless XOR-OR accumulators in C and Python, includes a CPU-pinned median timing benchmark, a byte-at-a-time secret recovery harness, and Welch's two-sample t-test distribution analysis.

## Usage & Verification

```bash
make all
pytest -q tests/test_timing.py
```
