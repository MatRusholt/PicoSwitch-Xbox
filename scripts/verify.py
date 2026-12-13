"""Verify UF2 blocks against the linked image and reserved BTstack storage."""
from pathlib import Path
import hashlib
import struct
import sys

base = Path(sys.argv[1]) / "PicoSwitchWGA"
data = base.with_suffix(".uf2").read_bytes()
raw = base.with_suffix(".bin").read_bytes()
assert len(data) % 512 == 0 and len(data) // 512 == (len(raw) + 255) // 256
for i in range(len(data) // 512):
    block = data[i*512:(i+1)*512]
    assert struct.unpack_from("<8I", block) == (
        0x0A324655, 0x9E5D5157, 0x2000, 0x10000000 + i*256,
        256, i, len(data)//512, 0xe48bff56)
    assert struct.unpack_from("<I", block, 508)[0] == 0xab16f30
    chunk = raw[i*256:(i+1)*256]
    assert chunk == block[32:32+len(chunk)]
assert len(data) // 2 <= 2*1024*1024 - 8192
assert not any(path in raw.lower() for path in (b"/users/", b"\\users\\", b"/home/"))
assert b"PICOSWITCH CONTROLLER" in raw and b"2.0.0-rc.1" in raw
assert bytes.fromhex("12 01 00 02 00 00 00 40 0D 0F 92 00 00 02 01 02 00 01") in raw
print(len(data)//512, "verified blocks.", hashlib.sha256(data).hexdigest())
