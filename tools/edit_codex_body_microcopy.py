#!/usr/bin/env python3
"""Apply the approved truthful-status microcopy edits to Codex Body PNGs.

The artwork changes are deliberately limited to the battery-icon and footer
instruction boxes documented in assets/README.md. The 5x7 lettering keeps the
existing pixel-art treatment without resampling any artwork.
"""

from __future__ import annotations

import argparse
import binascii
import struct
import sys
import zlib
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import generate_codex_body_assets as converter  # noqa: E402


FONT = {
    "V": ("10001", "10001", "10001", "10001", "01010", "01010", "00100"),
    "I": ("11111", "00100", "00100", "00100", "00100", "00100", "11111"),
    "E": ("11111", "10000", "10000", "11110", "10000", "10000", "11111"),
    "W": ("10001", "10001", "10001", "10101", "10101", "10101", "01010"),
    "O": ("01110", "10001", "10001", "10001", "10001", "10001", "01110"),
    "N": ("10001", "11001", "11001", "10101", "10101", "10011", "10001"),
    "L": ("10000", "10000", "10000", "10000", "10000", "10000", "11111"),
    "Y": ("10001", "10001", "01010", "00100", "00100", "00100", "00100"),
    " ": ("00000",) * 7,
}

# Approved source-pixel boxes, x/y/width/height. The quota bars and all scene
# pixels are outside these regions.
BATTERY_BOX = (192, 8, 33, 21)
FOOTER_BOX = (71, 300, 98, 12)
FOOTER_TEXT = "VIEW ONLY"
FOOTER_COLOR = (185, 173, 195)


def _chunk(kind: bytes, data: bytes) -> bytes:
    body = kind + data
    return struct.pack(">I", len(data)) + body + struct.pack(">I", binascii.crc32(body) & 0xFFFFFFFF)


def encode_rgb_png(width: int, height: int, pixels: bytes) -> bytes:
    stride = width * 3
    rows = bytearray()
    for y in range(height):
        row = pixels[y * stride : (y + 1) * stride]
        above = pixels[(y - 1) * stride : y * stride] if y else bytes(stride)
        candidates = []
        for filter_type in range(5):
            filtered = bytearray(stride)
            score = 0
            for index, value in enumerate(row):
                left = row[index - 3] if index >= 3 else 0
                up = above[index]
                upper_left = above[index - 3] if index >= 3 else 0
                if filter_type == 0:
                    predictor = 0
                elif filter_type == 1:
                    predictor = left
                elif filter_type == 2:
                    predictor = up
                elif filter_type == 3:
                    predictor = (left + up) // 2
                else:
                    predictor = converter._paeth(left, up, upper_left)
                difference = (value - predictor) & 0xFF
                filtered[index] = difference
                score += min(difference, 256 - difference)
            candidates.append((score, filter_type, bytes(filtered)))
        _, filter_type, filtered = min(candidates)
        rows.append(filter_type)
        rows.extend(filtered)
    header = struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)
    return converter.PNG_SIGNATURE + _chunk(b"IHDR", header) + _chunk(b"IDAT", zlib.compress(bytes(rows), 9)) + _chunk(b"IEND", b"")


def apply(pixels: bytes) -> bytes:
    output = bytearray(pixels)

    # The header's dark pixel-art ground color; use it uniformly so the removed
    # live-looking icon cannot leave a charge indication behind.
    x, y, width, height = BATTERY_BOX
    for row in range(y, y + height):
        color = (11, 15, 23)
        for column in range(x, x + width):
            offset = (row * converter.WIDTH + column) * 3
            output[offset : offset + 3] = color

    # Remove the old Hold OK instruction and keep its pixel-art footer slot.
    x, y, width, height = FOOTER_BOX
    for row in range(y, y + height):
        for column in range(x, x + width):
            offset = (row * converter.WIDTH + column) * 3
            output[offset : offset + 3] = (11, 15, 23)

    text_width = len(FOOTER_TEXT) * 6 - 1
    start_x = (converter.WIDTH - text_width) // 2
    start_y = 302
    for char_index, character in enumerate(FOOTER_TEXT):
        glyph = FONT[character]
        for gy, row in enumerate(glyph):
            for gx, bit in enumerate(row):
                if bit != "1":
                    continue
                px = start_x + char_index * 6 + gx
                py = start_y + gy
                offset = (py * converter.WIDTH + px) * 3
                output[offset : offset + 3] = FOOTER_COLOR
    return bytes(output)


def main() -> None:
    root = Path(__file__).resolve().parents[1]
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-dir", type=Path, default=root / "assets/images/codex-body")
    args = parser.parse_args()
    for name in converter.ASSET_NAMES:
        path = args.source_dir / f"{name}.png"
        width, height, pixels = converter.png_rgb_bytes(path.read_bytes())
        path.write_bytes(encode_rgb_png(width, height, apply(pixels)))
    print("Applied bounded Codex Body microcopy edits to five 240x320 PNGs")


if __name__ == "__main__":
    main()
