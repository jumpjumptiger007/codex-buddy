#!/usr/bin/env python3
"""Convert the frozen 240x320 Codex Body PNGs to LVGL RGB565 byte maps."""

from __future__ import annotations

import argparse
import binascii
import struct
import zlib
from pathlib import Path


WIDTH = 240
HEIGHT = 320
BYTES_PER_FRAME = WIDTH * HEIGHT * 2
ASSET_NAMES = ("offline", "idle", "working", "attention", "done")
PNG_SIGNATURE = b"\x89PNG\r\n\x1a\n"


def _paeth(left: int, up: int, upper_left: int) -> int:
    estimate = left + up - upper_left
    dl = abs(estimate - left)
    du = abs(estimate - up)
    dul = abs(estimate - upper_left)
    if dl <= du and dl <= dul:
        return left
    if du <= dul:
        return up
    return upper_left


def png_rgb_bytes(payload: bytes) -> tuple[int, int, bytes]:
    """Decode non-interlaced 8-bit RGB PNG with only Python's stdlib."""
    if not payload.startswith(PNG_SIGNATURE):
        raise ValueError("not a PNG image")

    offset = len(PNG_SIGNATURE)
    width = height = bit_depth = color_type = interlace = None
    compressed = bytearray()
    saw_end = False
    while offset < len(payload):
        if offset + 12 > len(payload):
            raise ValueError("truncated PNG chunk")
        length = struct.unpack_from(">I", payload, offset)[0]
        chunk_type = payload[offset + 4 : offset + 8]
        end = offset + 12 + length
        if end > len(payload):
            raise ValueError("truncated PNG chunk data")
        chunk = payload[offset + 4 : offset + 8 + length]
        expected_crc = struct.unpack_from(">I", payload, offset + 8 + length)[0]
        if binascii.crc32(chunk) & 0xFFFFFFFF != expected_crc:
            raise ValueError("PNG chunk CRC mismatch")
        data = payload[offset + 8 : offset + 8 + length]
        if chunk_type == b"IHDR":
            if width is not None or length != 13:
                raise ValueError("invalid PNG header")
            width, height, bit_depth, color_type, compression, filtering, interlace = struct.unpack(
                ">IIBBBBB", data
            )
            if compression != 0 or filtering != 0:
                raise ValueError("unsupported PNG compression or filter method")
        elif chunk_type == b"IDAT":
            compressed.extend(data)
        elif chunk_type == b"IEND":
            saw_end = True
            break
        offset = end

    if width is None or not saw_end:
        raise ValueError("PNG is missing IHDR or IEND")
    if (width, height) != (WIDTH, HEIGHT):
        raise ValueError(f"expected {WIDTH}x{HEIGHT}, got {width}x{height}")
    if bit_depth != 8 or color_type != 2 or interlace != 0:
        raise ValueError("only non-interlaced 8-bit RGB PNG is supported")

    row_bytes = width * 3
    decoded = zlib.decompress(compressed)
    expected_size = height * (row_bytes + 1)
    if len(decoded) != expected_size:
        raise ValueError(f"invalid decompressed image size: {len(decoded)}")

    pixels = bytearray(height * row_bytes)
    source_offset = 0
    for y in range(height):
        filter_type = decoded[source_offset]
        source_offset += 1
        row_start = y * row_bytes
        for x in range(row_bytes):
            raw = decoded[source_offset + x]
            left = pixels[row_start + x - 3] if x >= 3 else 0
            up = pixels[row_start - row_bytes + x] if y else 0
            upper_left = pixels[row_start - row_bytes + x - 3] if y and x >= 3 else 0
            if filter_type == 1:
                raw += left
            elif filter_type == 2:
                raw += up
            elif filter_type == 3:
                raw += (left + up) // 2
            elif filter_type == 4:
                raw += _paeth(left, up, upper_left)
            elif filter_type != 0:
                raise ValueError(f"unsupported PNG row filter: {filter_type}")
            pixels[row_start + x] = raw & 0xFF
        source_offset += row_bytes
    return width, height, bytes(pixels)


def convert_png(payload: bytes) -> bytes:
    width, height, rgb = png_rgb_bytes(payload)
    output = bytearray(width * height * 2)
    dst = 0
    for src in range(0, len(rgb), 3):
        red, green, blue = rgb[src : src + 3]
        value = ((red >> 3) << 11) | ((green >> 2) << 5) | (blue >> 3)
        output[dst] = value & 0xFF
        output[dst + 1] = value >> 8
        dst += 2
    return bytes(output)


def generate(source_dir: Path, output_dir: Path) -> None:
    output_dir.mkdir(parents=True, exist_ok=True)
    for name in ASSET_NAMES:
        source = source_dir / f"{name}.png"
        output = output_dir / f"codex_body_{name}.rgb565"
        output.write_bytes(convert_png(source.read_bytes()))


def main() -> None:
    root = Path(__file__).resolve().parents[1]
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-dir", type=Path, default=root / "assets/images/codex-body")
    parser.add_argument("--output-dir", type=Path, default=root / "main/generated")
    args = parser.parse_args()
    generate(args.source_dir, args.output_dir)
    print(f"Generated {len(ASSET_NAMES)} RGB565 images ({BYTES_PER_FRAME} bytes each)")


if __name__ == "__main__":
    main()
