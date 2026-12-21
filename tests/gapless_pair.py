"""Create and verify two consecutive halves of a quiet 8-second test tone."""
from pathlib import Path
import io
import math
import struct
import wave
import zipfile

RATE = 44100
CUT = 4 * RATE
FREQ = 330
PEAK = 1290  # about -28 dBFS


def make_frames():
    frames = bytearray()
    for i in range(2 * CUT):
        # Cut at a peak. No added fades or zero padding at the boundary.
        gain = min(1.0, i / (RATE / 4), (2 * CUT - 1 - i) / (RATE / 4))
        sample = round(PEAK * gain * math.cos(2 * math.pi * FREQ * i / RATE))
        frames.extend(struct.pack("<hh", sample, sample))
    return bytes(frames)


def build(path):
    frames = make_frames()
    with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED) as z:
        for index in range(2):
            buf = io.BytesIO()
            with wave.open(buf, "wb") as wav:
                wav.setparams((2, 2, RATE, 0, "NONE", "not compressed"))
                wav.writeframes(frames[index * CUT * 4:(index + 1) * CUT * 4])
            z.writestr(f"Music/Inkdisc-test/0{index+1}-Tone.wav", buf.getvalue())
        z.writestr("Test-instructions.txt",
                   "Copy the Inkdisc-test folder to Music. Set playback to In order.\n"
                   "Start low. Play 01-Tone.wav and let it advance automatically.\n"
                   "Listen for a break or click at four seconds. The two files form\n"
                   "a continuous eight-second 330 Hz tone with fades only at the start\n"
                   "and end. No signal change is expected when the title changes.\n")
    joined = bytearray()
    with zipfile.ZipFile(path) as z:
        assert z.testzip() is None
        for name in sorted(n for n in z.namelist() if n.endswith(".wav")):
            with wave.open(io.BytesIO(z.read(name)), "rb") as wav:
                assert wav.getparams()[:4] == (2, 2, RATE, CUT)
                joined.extend(wav.readframes(CUT))
    assert joined == frames and struct.unpack_from("<h", joined, CUT * 4)[0] == PEAK
    print("Verified 352800 stereo frames, no padding or fade at frame 176400.")


if __name__ == "__main__":
    build(Path("Inkdisc-1.4-gapless-test.zip"))
