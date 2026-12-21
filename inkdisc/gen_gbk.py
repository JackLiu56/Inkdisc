"""Regenerate assets/gbk.dat if needed. Python 3, no third-party dependencies."""
import struct
from pathlib import Path
with (Path(__file__).parent / "assets" / "gbk.dat").open("wb") as stream:
    for lead in range(0x81, 0xFF):
        for trail in range(0x40, 0xFF):
            if trail == 0x7F:
                continue
            try:
                code = ord(bytes((lead, trail)).decode("gbk"))
            except UnicodeDecodeError:
                code = 0
            stream.write(struct.pack("<H", code))
