#!/usr/bin/env python3
"""Appends the built-in menu state to the port's executable (host/boot_state.cpp).

The release runner boots straight to the game's menu when the player has no save.
The state that opens it is carried inside the executable: the last bytes are

    <raw deflate stream>  'PS2BOOT1'  <compressed size, u64 LE>  <plain size, u64 LE>

and host/boot_state.cpp looks for that trailer, decodes the stream and loads the
state from memory. Nothing on disk names the state, so a player cannot edit or
remove it: a broken trailer only makes the port boot normally.

Usage:
    embed_boot_state.py --exe CrashNitroKart.exe --state quick_...state
    embed_boot_state.py --exe CrashNitroKart.exe --blob boot_state.z --plain-size 46251939
    embed_boot_state.py --exe CrashNitroKart.exe --check

Re-running replaces a trailer that is already there, so a build can embed after
every rebuild without growing the file.
"""

import argparse
import os
import struct
import sys
import zlib

MAGIC = b"PS2BOOT1"
TRAILER = 8 + 8 + 8  # magic, compressed size, plain size


def strip_existing(data: bytes) -> bytes:
    """Removes a trailer this tool wrote earlier, if there is one."""
    if len(data) >= TRAILER and data[-TRAILER:-TRAILER + 8] == MAGIC:
        compressed, plain = struct.unpack_from("<QQ", data, len(data) - 16)
        start = len(data) - TRAILER - compressed
        if 0 <= start < len(data) - TRAILER:
            return data[:start]
    return data


def compress(raw: bytes) -> bytes:
    compressor = zlib.compressobj(9, zlib.DEFLATED, -15)
    return compressor.compress(raw) + compressor.flush()


def read_trailer(data: bytes):
    """Returns (deflate bytes, plain size) for an executable that carries a state, else None."""
    if len(data) < TRAILER or data[-TRAILER:-TRAILER + 8] != MAGIC:
        return None
    compressed, plain = struct.unpack_from("<QQ", data, len(data) - 16)
    start = len(data) - TRAILER - compressed
    if start < 0 or compressed == 0:
        return None
    return data[start:len(data) - TRAILER], plain


def main() -> int:
    parser = argparse.ArgumentParser(description="Embed or inspect the built-in menu state.")
    parser.add_argument("--exe", required=True)
    parser.add_argument("--state", help="uncompressed .state file (compressed here)")
    parser.add_argument("--blob", help="raw-deflate stream already compressed")
    parser.add_argument("--plain-size", type=int, help="plain size for --blob")
    parser.add_argument("--check", action="store_true", help="only verify what the executable carries")
    args = parser.parse_args()

    with open(args.exe, "rb") as handle:
        image = handle.read()

    if args.check:
        found = read_trailer(image)
        if not found:
            print(f"{args.exe}: no built-in state")
            return 1
        stream, plain = found
        raw = zlib.decompress(stream, -15)
        if len(raw) != plain:
            print(f"{args.exe}: the state does not decode ({len(raw)} of {plain} bytes)")
            return 1
        print(f"{args.exe}: built-in state OK ({plain} bytes plain, {len(stream)} compressed)")
        return 0

    if args.state:
        with open(args.state, "rb") as handle:
            raw = handle.read()
        stream = compress(raw)
        plain = len(raw)
    elif args.blob:
        with open(args.blob, "rb") as handle:
            stream = handle.read()
        if not args.plain_size:
            parser.error("--blob needs --plain-size")
        plain = args.plain_size
    else:
        parser.error("give --state, --blob/--plain-size, or --check")

    if zlib.decompress(stream, -15).__len__() != plain:
        print("the compressed blob does not hold the stated plain size", file=sys.stderr)
        return 1

    base = strip_existing(image)
    out = base + stream + MAGIC + struct.pack("<QQ", len(stream), plain)
    with open(args.exe, "wb") as handle:
        handle.write(out)
    print(f"{args.exe}: embedded {plain} bytes of state ({len(stream)} compressed), "
          f"file {len(image)} -> {len(out)} bytes")
    return 0


if __name__ == "__main__":
    sys.exit(main())
