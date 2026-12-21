"""Offline AC69 UART frame checks for the AC6951C to AC2006C migration.

Only reads files or prints hex. No serial port access. Python 3.9+.
"""

import argparse
from pathlib import Path
import struct
import sys


SYNC = b"\xac\x69"
HEADER = struct.Struct("<2sHBBH")
OVERHEAD = HEADER.size + 2
MAX_FRAME = 1536  # Current gx_uart.c parser limit, including headers and sum.


def le16(data):
    return int.from_bytes(data, "little")


def pack(cmd, payload=b"", frame_id=0):
    size = len(payload) + OVERHEAD
    if size > MAX_FRAME:
        raise ValueError(f"frame length {size} exceeds {MAX_FRAME}")
    body = HEADER.pack(SYNC, size, frame_id, cmd, len(payload)) + payload
    return body + struct.pack("<H", sum(body) & 0xFFFF)


def check(frame):
    if len(frame) < OVERHEAD or frame[:2] != SYNC:
        return "short frame or missing sync"
    _, size, _, _, count = HEADER.unpack_from(frame)
    if size != len(frame) or not OVERHEAD <= size <= MAX_FRAME:
        return f"bad frame length {size}, got {len(frame)}"
    if count + OVERHEAD != size:
        return f"bad payload length {count}, expected {size - OVERHEAD}"
    expected = struct.pack("<H", sum(frame[:-2]) & 0xFFFF)
    if frame[-2:] != expected:
        return f"sum {frame[-2:].hex(' ')} -> {expected.hex(' ')}"
    return None


def selftest():
    def require(ok, case):
        if not ok:
            raise RuntimeError(f"failed: {case}")

    # Cross-checked against gx_ble_hid_pack_frame from the AC695 Release build.
    for expected, cmd, payload in [
        ("AC 69 0A 00 00 A4 00 00 C3 01", 0xA4, b""),
        ("AC 69 0B 00 00 08 01 00 04 2D 01", 0x08, b"\x04"),
        ("AC 69 0A 00 00 00 00 00 1F 01", 0, b""),
        ("AC 69 0B 00 00 01 01 00 02 24 01", 1, b"\x02"),
        ("AC 69 0F 00 00 0C 05 00 0A AC 69 55 FF A8 03", 0x0C, b"\x0a\xac\x69\x55\xff"),
    ]:
        require(pack(cmd, payload) == bytes.fromhex(expected), expected)
    for count in range(MAX_FRAME - OVERHEAD + 1):
        frame = pack(0xC1, b"\xff" * count)
        require(check(frame) is None and len(frame) == count + OVERHEAD, count)
    try:
        pack(0xC1, bytes(MAX_FRAME - OVERHEAD + 1))
    except ValueError:
        pass
    else:
        raise RuntimeError("oversized frame accepted")

    a = pack(0x0C, b"\x0a" + SYNC + bytes(1043))
    b = pack(0x0B, b"\x0bdata", frame_id=5)
    require(len(a) == 1056 and check(b) is None, "large frame, nonzero field")
    require(list(scan(a + b)) == [(0, a, None), (len(a), b, None)], "adjacent frames")
    bad_sum = b[:-1] + bytes([b[-1] ^ 1])
    bad_count = b[:6] + b"\x00\x00" + b[8:-2]
    bad_count += struct.pack("<H", sum(bad_count) & 0xFFFF)
    for bad in (bad_sum, bad_count, b[:-1], b"\xac\x69\x01\x06"):
        require(check(bad) is not None, "malformed frame")
        raw = b"noise" + bad + a
        result = list(scan(raw))
        require(len(result) == 2 and result[0][2] and
                result[1] == (len(raw) - len(a), a, None), "resync")
    print("PASS: 5 fixed vectors, 1527 lengths, bounds, framing, errors and resync")
    return 0


def scan(raw):
    """Walk a completed one-way binary capture, resync one byte after a bad header."""
    pos = 0
    while pos < len(raw):
        start = raw.find(SYNC, pos)
        if start < 0:
            break
        size = le16(raw[start + 2:start + 4])
        if not OVERHEAD <= size <= MAX_FRAME:
            yield start, b"", f"invalid or truncated length {size}"
            pos = start + 1
            continue
        frame = raw[start:start + size]
        problem = check(frame)
        yield start, frame, problem
        pos = start + (1 if problem else size)


def inspect_capture(path):
    raw = path.read_bytes()
    valid = used = errors = 0
    for start, frame, problem in scan(raw):
        if problem:
            print(f"@{start} {problem}")
            errors += 1
            continue
        _, size, frame_id, cmd, length = HEADER.unpack_from(frame)
        # Summarize routing only. Don't print phone numbers, MACs or handshake data.
        channel = f" ch={frame[8]:02X}" if cmd in (10, 11, 12) and length else ""
        print(f"@{start} id={frame_id:02X} cmd={cmd:02X} payload={length}{channel}")
        used += size
        valid += 1
    print(f"valid={valid} bad_candidates={errors} unframed_bytes={len(raw)-used}")
    return int(not valid or used != len(raw))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    actions = parser.add_subparsers(dest="action", required=True)
    make = actions.add_parser("pack", help="format one frame, e.g. pack 08 04")
    make.add_argument("cmd", type=lambda arg: int(arg, 16))
    make.add_argument("payload", nargs="*", help="payload as hex bytes")
    actions.add_parser("selftest", help="check AC695 framing and capture recovery")
    actions.add_parser("scan", help="inspect one raw UART direction").add_argument("path", type=Path)
    args = parser.parse_args()
    try:
        if args.action == "pack":
            print(pack(args.cmd, bytes.fromhex(" ".join(args.payload))).hex(" ").upper())
            return 0
        if args.action == "selftest":
            return selftest()
        return inspect_capture(args.path)
    except (ValueError, OSError, struct.error) as err:
        parser.error(str(err))


if __name__ == "__main__":
    sys.exit(main())
