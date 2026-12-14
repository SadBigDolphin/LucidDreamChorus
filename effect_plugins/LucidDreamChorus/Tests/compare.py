"""Combine the three renders from LucidDreamChecks at equal stereo RMS."""
from math import sqrt
from pathlib import Path
import wave

root = Path(__file__).resolve().parents[1] / "Audition"
renders = ("01 Dry.wav", "02 Moonlit Glass.wav", "03 Northern Lights.wav")
with wave.open(str(root / "Lucid Dream Chorus - Comparison.wav"), "wb") as target:
    target.setparams((2, 3, 48000, 0, "NONE", "not compressed"))
    for name in renders:
        with wave.open(str(root / name)) as source:
            assert source.getparams()[:4] == (2, 3, 48000, 432000)
            buf = source.readframes(source.getnframes())
        samples = [int.from_bytes(buf[i:i+3], "little", signed=True)
                   for i in range(0, len(buf), 3)]
        rms = sqrt(sum(x*x for x in samples) / len(samples))
        gain = 2**23 * 10**(-23/20) / rms
        assert max(map(abs, samples)) * gain < 2**23 - 1
        target.writeframes(b"".join(round(x * gain).to_bytes(3, "little", signed=True)
                                    for x in samples))
