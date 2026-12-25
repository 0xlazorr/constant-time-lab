"""Constant-time vs early-exit timing analysis, Welch's t-test, secret recovery, and ASCII plot."""

import hmac
import math
from typing import Callable


def naive_compare_bytes(a: bytes, b: bytes) -> bool:
    if len(a) != len(b):
        return False
    for x, y in zip(a, b):
        if x != y:
            return False
    return True


def ct_compare_bytes(a: bytes, b: bytes) -> bool:
    return hmac.compare_digest(a, b)


def recover_secret_from_oracle(
    length: int, timing_oracle: Callable[[bytes], tuple[bool, float]]
) -> bytes:
    """Recover a secret byte-by-byte: bytes 0..N-2 via timing, final byte N-1 via acceptance."""
    guess = bytearray(length)
    for pos in range(length):
        best_byte = 0
        best_time = -1.0
        for cand in range(256):
            guess[pos] = cand
            accepted, elapsed = timing_oracle(bytes(guess))
            if accepted:
                return bytes(guess)
            if elapsed > best_time:
                best_time = elapsed
                best_byte = cand
        guess[pos] = best_byte
    return bytes(guess)


def welch_t_stat(sample_a: list[float], sample_b: list[float]) -> float:
    """Compute Welch's two-sample t-statistic comparing timing distributions."""
    if len(sample_a) < 2 or len(sample_b) < 2:
        raise ValueError("Each sample needs at least 2 observations")
    na, nb = len(sample_a), len(sample_b)
    mean_a = sum(sample_a) / na
    mean_b = sum(sample_b) / nb
    var_a = sum((x - mean_a) ** 2 for x in sample_a) / (na - 1)
    var_b = sum((x - mean_b) ** 2 for x in sample_b) / (nb - 1)
    se = math.sqrt((var_a / na) + (var_b / nb))
    if se == 0.0:
        if mean_a == mean_b:
            return 0.0
        return math.copysign(math.inf, mean_a - mean_b)
    return (mean_a - mean_b) / se


def format_timing_plot(series: list[tuple[int, float]]) -> str:
    max_t = max((t for _, t in series), default=1.0) or 1.0
    lines = ["Matching Bytes | Median Time"]
    for matched, val in series:
        bar = "#" * max(1, int((val / max_t) * 32))
        lines.append(f"  {matched:12d} | {bar} ({val:.2f})")
    return "\n".join(lines)
