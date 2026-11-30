#!/usr/bin/env python3
"""Hardware regression test for Phase 7.22 RPN error handling.

Usage (close the PlatformIO monitor first):
    python tests/rpn_error_serial_test.py COM5

WARNING: Sends 'clr' and changes the calculator's current RPN stack.
Requires pyserial (already available in PlatformIO's Python environment).
"""
import argparse
import re
import sys
import time
from decimal import Decimal

try:
    import serial
except ImportError:
    sys.exit("pyserial is required (try PlatformIO's penv/Scripts/python.exe)")

STATUS = re.compile(
    r"X=(\S+)\s+Y=(\S+)\s+Z=(\S+)\s+T=(\S+)\s+\|\s+step=(\d+)"
)


def assert_state(output, expected_values, expected_step, error=None):
    matches = STATUS.findall(output)
    if not matches:
        raise AssertionError("No stack status in serial response:\n" + output)
    latest = matches[-1]
    values = tuple(Decimal(x) for x in latest[:4])
    step = int(latest[4])
    assert values == tuple(Decimal(x) for x in expected_values), (values, expected_values)
    assert step == expected_step, (step, expected_step)
    if error is not None:
        assert (" ERROR" in output) == error, output
    return values, step


def command(port, line):
    port.write((line + "\n").encode("ascii"))
    port.flush()
    reply = bytearray()
    until = time.monotonic() + 10
    while time.monotonic() < until:
        incoming = port.read(port.in_waiting or 1)
        if incoming:
            reply.extend(incoming)
            if reply.endswith(b"> "):
                return reply.decode("utf-8", errors="replace")
    raise TimeoutError("Timed out waiting for prompt after " + repr(line))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port", help="e.g. COM5")
    args = parser.parse_args()
    print("WARNING: This test resets and replaces the current calculator stack.")
    try:
        with serial.Serial(args.port, baudrate=115200, timeout=0.2) as uart:
            time.sleep(0.3)
            uart.reset_input_buffer()
            command(uart, "clr")
            start = command(uart, "2 3 *")
            values, step = assert_state(start, ["6", "0", "0", "0"], 3)
            print("PASS: baseline calculation (2 3 * = 6)")

            failed_literal = command(uart, "1e2")
            assert "Invalid decimal literal" in failed_literal, failed_literal
            assert_state(failed_literal, values, step, error=True)
            status = command(uart, "stack")
            assert_state(status, values, step, error=True)
            print("PASS: invalid literal and status preserve stack and step")

            dismissed = command(uart, "*")
            assert_state(dismissed, values, step, error=False)
            print("PASS: next calculator key dismisses error without multiplication")

            unsupported = command(uart, "e2")
            assert "Unsupported command" in unsupported, unsupported
            assert_state(unsupported, values, step, error=True)
            dismissed = command(uart, "*")
            assert_state(dismissed, values, step, error=False)
            print("PASS: unsupported command and acknowledgment preserve stack")

            resumed = command(uart, "4 +")
            assert_state(resumed, ["10", "0", "0", "0"], 5, error=False)
            print("PASS: valid subsequent calculation (6 + 4 = 10)")
    except (OSError, AssertionError, TimeoutError) as exc:
        print("FAIL:", exc, file=sys.stderr)
        return 1

    print("PASS: all RPN error-handling hardware regressions")
    return 0


if __name__ == "__main__":
    sys.exit(main())
