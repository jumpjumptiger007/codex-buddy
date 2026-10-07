import hashlib
import importlib.util
import json
import struct
import tempfile
import zlib
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "assets/images/codex-body"
GENERATED = ROOT / "main/generated"
MODULE_SPEC = importlib.util.spec_from_file_location(
    "generate_codex_body_assets", ROOT / "tools/generate_codex_body_assets.py"
)
converter = importlib.util.module_from_spec(MODULE_SPEC)
MODULE_SPEC.loader.exec_module(converter)
EDIT_SPEC = importlib.util.spec_from_file_location(
    "edit_codex_body_microcopy", ROOT / "tools/edit_codex_body_microcopy.py"
)
microcopy = importlib.util.module_from_spec(EDIT_SPEC)
EDIT_SPEC.loader.exec_module(microcopy)
FIXTURE = json.loads(
    (ROOT / "tests/fixtures/codex_body_pixel_integrity.json").read_text()
)


def region_bytes(pixels, region):
    x, y = region["x"], region["y"]
    width, height = region["width"], region["height"]
    return b"".join(
        pixels[(row * 240 + x) * 3 : (row * 240 + x + width) * 3]
        for row in range(y, y + height)
    )


def immutable_pixel_bytes(pixels, approved_regions):
    """Return row-major RGB bytes outside the only approved edit rectangles."""
    immutable = bytearray()
    for y in range(320):
        intervals = sorted(
            (region["x"], region["x"] + region["width"])
            for region in approved_regions
            if region["y"] <= y < region["y"] + region["height"]
        )
        cursor = 0
        for start, end in intervals:
            immutable.extend(pixels[(y * 240 + cursor) * 3 : (y * 240 + start) * 3])
            cursor = end
        immutable.extend(pixels[(y * 240 + cursor) * 3 : (y * 240 + 240) * 3])
    return bytes(immutable)


def chunk(kind, data):
    body = kind + data
    return struct.pack(">I", len(data)) + body + struct.pack(">I", zlib.crc32(body))


def tiny_rgb_png(width, height, rgb=(0, 0, 0)):
    header = struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)
    row = b"\0" + bytes(rgb) * width
    return (
        converter.PNG_SIGNATURE
        + chunk(b"IHDR", header)
        + chunk(b"IDAT", zlib.compress(row * height))
        + chunk(b"IEND", b"")
    )


assert FIXTURE["canvas"] == {"width": 240, "height": 320, "format": "RGB"}
assert set(FIXTURE["assets"]) == set(converter.ASSET_NAMES)
assert {path.stem for path in SOURCE.glob("*.png")} == set(converter.ASSET_NAMES)
approved_regions = FIXTURE["approved_edit_regions"]
quota_regions = FIXTURE["quota_interiors"]
assert FIXTURE["provenance"]["immutable_pixels_from_commit"] == (
    "8e4d8568ed0f4666513f4e3f049a0c180cfadad0"
)
assert [(r["name"], r["x"], r["y"], r["width"], r["height"])
        for r in approved_regions] == [
    ("battery_status", 192, 8, 33, 21),
    ("footer_instruction", 71, 300, 98, 12),
]
assert [(r["name"], r["x"], r["y"], r["width"], r["height"])
        for r in quota_regions] == [
    ("short_quota", 77, 255, 141, 8),
    ("weekly_quota", 77, 276, 141, 8),
]

for name in converter.ASSET_NAMES:
    expected = FIXTURE["assets"][name]
    source_path = SOURCE / f"{name}.png"
    assert source_path.is_file(), f"missing source image: {source_path}"
    source_data = source_path.read_bytes()
    assert hashlib.sha256(source_data).hexdigest() == expected["source_png_sha256"]
    width, height, source_data_pixels = converter.png_rgb_bytes(source_data)
    assert (width, height) == (240, 320)

    # This hash was derived from the accepted 8e4d8568 artwork baseline while
    # excluding only the two approved microcopy rectangles. It protects every
    # other RGB pixel without requiring Git history or storing baseline PNGs.
    assert hashlib.sha256(
        immutable_pixel_bytes(source_data_pixels, approved_regions)
    ).hexdigest() == expected["immutable_pixels_sha256"]

    # Pin the approved edits themselves so removing/reverting either cue also
    # fails independently of the immutable-scene check.
    for region in approved_regions:
        expected_key = f"{region['name']}_region_sha256"
        assert hashlib.sha256(region_bytes(source_data_pixels, region)).hexdigest() == (
            expected[expected_key]
        ), f"{name}.png {region['name']} region changed"

    # Both quota interiors are separately pinned to the same accepted source
    # baseline, even though they are already covered by the immutable hash.
    for region in quota_regions:
        assert hashlib.sha256(region_bytes(source_data_pixels, region)).hexdigest() == (
            expected["quota_interior_sha256"][region["name"]]
        ), f"{name}.png {region['name']} interior changed"

    assert microcopy.apply(source_data_pixels) == source_data_pixels
    generated = (GENERATED / f"codex_body_{name}.rgb565").read_bytes()
    assert len(generated) == converter.BYTES_PER_FRAME
    assert generated == converter.convert_png(source_data)

with tempfile.TemporaryDirectory() as temporary:
    output_dir = Path(temporary)
    converter.generate(SOURCE, output_dir)
    for name in converter.ASSET_NAMES:
        assert (output_dir / f"codex_body_{name}.rgb565").read_bytes() == (
            GENERATED / f"codex_body_{name}.rgb565"
        ).read_bytes()

try:
    converter.convert_png(tiny_rgb_png(239, 320))
except ValueError as error:
    assert "expected 240x320" in str(error)
else:
    raise AssertionError("converter accepted incorrect image dimensions")

solid_red = converter.convert_png(tiny_rgb_png(240, 320, (255, 0, 0)))
solid_green = converter.convert_png(tiny_rgb_png(240, 320, (0, 255, 0)))
solid_blue = converter.convert_png(tiny_rgb_png(240, 320, (0, 0, 255)))
assert solid_red[:2] == b"\x00\xf8"  # RGB565 0xF800, little-endian bytes.
assert solid_green[:2] == b"\xe0\x07"  # RGB565 0x07E0.
assert solid_blue[:2] == b"\x1f\x00"  # RGB565 0x001F.

print("Codex Body asset conversion tests: PASS (768000 payload bytes)")
