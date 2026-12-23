"""Tests for Constant-Time Compare and Timing Lab."""

import random
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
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


def test_byte_at_a_time_recovery_and_welch_t_test():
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

    chart = format_timing_plot([(i, 10.0 * (i + 1)) for i in range(9)])
    assert "Matching Bytes" in chart
