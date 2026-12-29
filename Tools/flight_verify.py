"""Cross-check saved game telemetry and stereo output, without installing packages."""
import argparse
from array import array
import csv
import math
from pathlib import Path
import re
import sys

parser = argparse.ArgumentParser()
parser.add_argument("take", type=Path)
parser.add_argument("--capture", action="store_true")
args = parser.parse_args()
root = args.take
log = root.with_suffix(".log").read_text(errors="ignore")
match = re.search(r"MINAGI FLIGHTQA checks=(\d+) failed=0 frames=(\d+) sink=(\d+)", log)
if not match or re.search(r"Fatal error|Failed to compile Material|Log(?:Temp|Material|ShaderCompilers): Error:|Set new viewmode: Unlit|Ensure condition failed|MINAGI FLIGHT TEST .+ FAIL", log):
    raise SystemExit("UE check failed, inspect " + str(root.with_suffix(".log")))
assert "MINAGI PLUNGE stereo 93360 frames" in log
n, length, contact = map(int, match.groups())
with (root / "flight.csv").open() as f:
    rows = [{k: float(v) for k, v in row.items()} for row in csv.DictReader(f)]
assert length == len(rows) and length % 2 == 0
assert all(i == r["frame"] and all(map(math.isfinite, r.values())) for i, r in enumerate(rows))
hold = rows[87:150]
for axis in ("roll", "pitch"):
    angles = [r[axis] for r in hold]
    assert max(angles)-min(angles) < .15 and min(map(abs, angles)) > 4
assert all(r["rollStick"] == r["pitchStick"] == r["altHold"] == 0 for r in hold)
assert abs(rows[232]["roll"]) < 3 and abs(rows[232]["pitch"]) < 2
under = rows[contact:697]
assert rows[contact-1]["z"] > 11 and abs(under[0]["z"]-11) < .01
assert -55 < rows[contact-1]["vz"] < 0
assert all(not r["amps"] and not r["motor"] and r["contacts"] == 1 for r in under)
# A near-shore splash must come to rest on the actual surveyed shoal.
assert all(0 <= a["z"]-b["z"] < 1.76 and a["waterTime"] < b["waterTime"] for a,b in zip(under,under[1:]))
assert all(a["z"] > b["z"] for a,b in zip(under[:43],under[1:44]))
assert -110 < under[-1]["z"] < -35 and rows[709]["phase"] == 0
assert all(r["z"] == under[-1]["z"] and r["vz"] == 0 for r in under[-60:])
wing = rows[810:]
assert all(r["wing"] and not r["toss"] and not r["contacts"] and not r["phase"] for r in wing)
assert wing[100]["motor"] > 6500 and wing[-1]["motor"] < 10 and wing[-1]["air"] > 6
assert wing[175]["chase"] and not wing[-1]["chase"]
path = sum(math.dist([a[k] for k in "xyz"], [b[k] for k in "xyz"]) for a,b in zip(wing,wing[1:]))*.01
assert path > 115
pcm = array("f")
pcm.frombytes((root / "mixer.f32").read_bytes())
if sys.byteorder != "little":
    pcm.byteswap()
assert len(pcm) == 1600 * length and all(map(math.isfinite,pcm))
peak = max(map(abs, pcm))
assert .05 < peak < .98
def rms(start, stop):
    values = pcm[1600*start:1600*stop]
    return math.sqrt(sum(v*v for v in values)/len(values))
assert rms(contact,contact+24) > .006 and rms(contact+36,contact+84) > .001
assert rms(contact+237,696) < .0001 and rms(846,944) > .005
if args.capture:
    for index in range(length//2):
        assert (root / f"{index:04d}.png").stat().st_size > 1200
else:
    for img in ("Frame0000", "Frame0120", "Frame0480", "Frame0660", "Frame0748", "Frame0960",
                "Stall", "RateMapping", "NormalRates", "SportRates", "WingSetup", "WingMotor", "WingRates"):
        image_path = root / f"{img}.png"
        with image_path.open("rb") as stream:
            assert stream.read(8) == bytes.fromhex("89504e470d0a1a0a") and image_path.stat().st_size > 1200, image_path
print(f"Engine {n} passed, {length} inputs / {length/60:.1f} s, stereo peak {peak:.3f}")
print(f"Stick released {hold[0]['roll']:.2f}° / {hold[0]['pitch']:.2f}° to {hold[-1]['roll']:.2f}° / {hold[-1]['pitch']:.2f}°")
print(f"Contact {contact/60:.2f} s at {rows[contact-1]['vz']*.01:.3f} m/s, depth {-under[-1]['z']*.01:.2f} m")
print(f"Wing {path:.1f} m, end {wing[-1]['air']:.2f} m/s at {wing[-1]['motor']:.0f} RPM, zero contacts")
