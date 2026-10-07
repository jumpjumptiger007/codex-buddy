import hashlib
import importlib.util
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

EXPECTED_SHA256 = {
    "offline": "c2141e1f0b48398a17c0d6e0871efdd07d76662614da86120deee00daf8bc5df",
    "idle": "6f02b44c37136091e3763ac16f54dc29c214e9b4546170528101eeffd76529c5",
    "working": "10669a323f2d2fc373e50127d42b3471858465be9209fd022cd713731c243796",
    "attention": "00cfbe15fdfff64cab6a38d37e95471ba1f0e30b7a4fdcd52c7ba7948c85b857",
    "done": "346c2ed64924507b07cbf828f102e318082dc4b2cd168b5e427195fe69297d30",
}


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
    width, height, _ = converter.png_rgb_bytes(source_data)
    assert (width, height) == (240, 320)
    generated = (GENERATED / f"codex_body_{name}.rgb565").read_bytes()
    assert len(generated) == converter.BYTES_PER_FRAME
    assert generated == converter.convert_png(source_data)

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
