import hashlib
import importlib.util
import struct
import subprocess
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

EXPECTED_SHA256 = {
    "offline": "690335f970af9a61c127eabff973c15c830fcd95eff919ec30670f31791e5a09",
    "idle": "bb91eedee94b618bd77191c302bf14c22b8e53d0e28f4e5b09b57eb9171ad0b0",
    "working": "3c7872d8604a53204383295c1954f7468f88febec02e2a1d10ef5edd11e4f381",
    "attention": "b24dd2e189ab5ba6af0c3629e1be50da134a70be70a4537ef5da411a59c2b5e1",
    "done": "78be728c70e8b99b71f5bcabe1406ec5c4bb45fd85fe124e21d08512508d238b",
}

BASE_SHA = "8e4d8568ed0f4666513f4e3f049a0c180cfadad0"
ALLOWED_PIXEL_BOXES = ((192, 8, 33, 21), (71, 300, 98, 12))
QUOTA_INTERIORS = ((77, 255, 141, 8), (77, 276, 141, 8))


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


for name, expected_hash in EXPECTED_SHA256.items():
    source_path = SOURCE / f"{name}.png"
    assert source_path.is_file(), f"missing source image: {source_path}"
    source_data = source_path.read_bytes()
    assert hashlib.sha256(source_data).hexdigest() == expected_hash
    width, height, source_data_pixels = converter.png_rgb_bytes(source_data)
    assert (width, height) == (240, 320)
    generated = (GENERATED / f"codex_body_{name}.rgb565").read_bytes()
    assert len(generated) == converter.BYTES_PER_FRAME
    assert generated == converter.convert_png(source_data)

    baseline_data = subprocess.check_output(
        ["git", "show", f"{BASE_SHA}:assets/images/codex-body/{name}.png"],
        cwd=ROOT,
    )
    base_width, base_height, base_pixels = converter.png_rgb_bytes(baseline_data)
    assert (base_width, base_height) == (240, 320)
    assert microcopy.apply(base_pixels) == source_data_pixels
    changed_pixels = 0
    for y in range(320):
        for x in range(240):
            offset = (y * 240 + x) * 3
            if source_data_pixels[offset : offset + 3] != base_pixels[offset : offset + 3]:
                changed_pixels += 1
                assert any(
                    bx <= x < bx + bw and by <= y < by + bh
                    for bx, by, bw, bh in ALLOWED_PIXEL_BOXES
                ), f"{name}.png changed outside approved microcopy boxes at {x},{y}"
    assert changed_pixels > 0

    for x, y, width, height in QUOTA_INTERIORS:
        for row in range(y, y + height):
            start = (row * 240 + x) * 3
            end = (row * 240 + x + width) * 3
            assert source_data_pixels[start:end] == base_pixels[start:end]

with tempfile.TemporaryDirectory() as temporary:
    output_dir = Path(temporary)
    converter.generate(SOURCE, output_dir)
    for name in EXPECTED_SHA256:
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
