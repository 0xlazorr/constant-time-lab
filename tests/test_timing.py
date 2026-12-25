"""Tests for Constant-Time Compare and Timing Lab (Python + compiled C binaries/shared library)."""

import ctypes
import math
import random
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT))
from plot import (
    ct_compare_bytes,
    format_timing_plot,
    naive_compare_bytes,
    recover_secret_from_oracle,
    welch_t_stat,
)


def test_compare_correctness_equal_unequal_and_different_lengths():
    for fn in (naive_compare_bytes, ct_compare_bytes):
        assert fn(b"secret12", b"secret12") is True
        assert fn(b"secret12", b"secret13") is False
        assert fn(b"short", b"longer") is False
        assert fn(b"", b"") is True


def test_c_compare_shared_library_lengths_0_to_64_and_null(tmp_path: Path):
    so_path = tmp_path / "libcompare.so"
    subprocess.run(
        [
            "gcc",
            "-std=c11",
            "-O2",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-shared",
            "-fPIC",
            str(ROOT / "naive.c"),
            str(ROOT / "ct.c"),
            "-o",
            str(so_path),
        ],
        check=True,
    )

    lib = ctypes.CDLL(str(so_path))
    for name in ("naive_compare", "ct_compare"):
        fn = getattr(lib, name)
        fn.argtypes = [ctypes.c_char_p, ctypes.c_size_t, ctypes.c_char_p, ctypes.c_size_t]
        fn.restype = ctypes.c_int

        # NULL pointers with length 0 -> equal (1); with positive length -> unequal (0)
        assert fn(None, 0, None, 0) == 1
        assert fn(None, 4, b"abcd", 4) == 0
        assert fn(b"abcd", 4, None, 4) == 0
        assert fn(None, 4, None, 4) == 0

        # Exhaustive length 0..64 checks: equal, first/mid/last byte flipped, length mismatch
        for length in range(0, 65):
            a = bytes((i * 37 + 11) & 0xFF for i in range(length))
            assert fn(a, length, a, length) == 1
            assert fn(a, length, a + b"\x00", length + 1) == 0
            if length > 0:
                for pos in {0, length // 2, length - 1}:
                    b = bytearray(a)
                    b[pos] ^= 0x01
                    assert fn(a, length, bytes(b), length) == 0


def test_c_bench_and_guess_compile_cleanly_under_c11_and_run(tmp_path: Path):
    bench_bin = tmp_path / "bench"
    guess_bin = tmp_path / "guess"

    subprocess.run(
        [
            "gcc",
            "-std=c11",
            "-O2",
            "-Wall",
            "-Wextra",
            "-Werror",
            str(ROOT / "naive.c"),
            str(ROOT / "ct.c"),
            str(ROOT / "bench.c"),
            "-o",
            str(bench_bin),
        ],
        check=True,
    )
    subprocess.run(
        [
            "gcc",
            "-std=c11",
            "-O2",
            "-Wall",
            "-Wextra",
            "-Werror",
            str(ROOT / "naive.c"),
            str(ROOT / "guess.c"),
            "-o",
            str(guess_bin),
        ],
        check=True,
    )

    res_bench = subprocess.run([str(bench_bin), "50"], capture_output=True, text=True, check=True, timeout=10)
    lines = res_bench.stdout.strip().splitlines()
    assert lines[0] == "match_bytes,naive_median_ns,ct_median_ns"
    assert len(lines) == 10  # header + 0..8 matching bytes

    res_guess = subprocess.run([str(guess_bin)], capture_output=True, text=True, check=True, timeout=10)
    assert res_guess.stdout.startswith("Recovered: ")


def test_byte_at_a_time_recovery_and_welch_t_test_edge_cases():
    secret = b"TIMING42"
    rng = random.Random(42)

    def leaky_oracle(probe: bytes) -> tuple[bool, float]:
        if len(probe) != len(secret):
            return False, 1.0
        steps = 0
        matched = True
        for x, y in zip(secret, probe):
            steps += 1
            if x != y:
                matched = False
                break
        return matched, steps * 10.0 + rng.gauss(0.0, 0.2)

    def constant_oracle(probe: bytes) -> tuple[bool, float]:
        ok = ct_compare_bytes(secret, probe)
        return ok, 80.0 + rng.gauss(0.0, 0.2)

    # Attacker recovers all 8 secret bytes in <= 8 * 256 queries instead of 256^8
    assert recover_secret_from_oracle(8, leaky_oracle) == secret

    # Welch's t-test: significant difference for leaky oracle (|t| >> 4.5), flat for constant-time
    leaky_first_wrong = [leaky_oracle(b"X" + secret[1:])[1] for _ in range(200)]
    leaky_last_wrong = [leaky_oracle(secret[:-1] + b"X")[1] for _ in range(200)]
    assert abs(welch_t_stat(leaky_last_wrong, leaky_first_wrong)) > 50.0

    ct_first_wrong = [constant_oracle(b"X" + secret[1:])[1] for _ in range(200)]
    ct_last_wrong = [constant_oracle(secret[:-1] + b"X")[1] for _ in range(200)]
    assert abs(welch_t_stat(ct_last_wrong, ct_first_wrong)) < 3.5

    # Zero-variance edge cases: equal means -> 0.0; unequal means -> +/- inf
    assert welch_t_stat([5.0, 5.0, 5.0], [5.0, 5.0, 5.0]) == 0.0
    assert math.isinf(welch_t_stat([10.0, 10.0], [5.0, 5.0])) and welch_t_stat([10.0, 10.0], [5.0, 5.0]) > 0
    assert math.isinf(welch_t_stat([5.0, 5.0], [10.0, 10.0])) and welch_t_stat([5.0, 5.0], [10.0, 10.0]) < 0
    with pytest.raises(ValueError, match="at least 2"):
        welch_t_stat([1.0], [1.0, 2.0])

    chart = format_timing_plot([(i, 10.0 * (i + 1)) for i in range(9)])
    assert "Matching Bytes" in chart
