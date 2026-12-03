#!/usr/bin/env python3
"""The lab's scan of a negative, automatic and locked (#168).

    python3 scantest.py MKCR2 DEVTEST DIR

A bracket of -2, -1, 0, +1 and +2 EV of an average scene (its log-average a
mid grey, which is what a meter sets), developed on a negative film stock:

  Automatic   the five prints come out about as bright as each other: the
              scanner takes each frame's brightness to the same key, as a
              lab's everyday scan does
  Locked      one exposure for the roll: each print brighter than the one
              before, and the 0 EV frame about as bright as Automatic prints
              it when the lock is the EV Automatic picked for that frame
  a slide     follows its exposure either way: Locked changes nothing

The locked EV here is what Automatic picked for the 0 EV frame, so the test
holds whatever a body's own value turns out to be (docs/locked-scan.md).
Only the standard library: CI runs it from cardtest.sh.
"""

import os
import re
import struct
import subprocess
import sys

NEG, SLIDE = "portra400", "velvia50"
BRACKET = (-2, -1, 0, 1, 2)
SAME = 4.0          # Automatic: the brightest and the darkest print, at most this far apart (0..255)
STEP = 16.0         # Locked: each stop at least this much brighter than the one under it
NEAR = 1.0          # Locked at Automatic's EV: the 0 EV print within this of Automatic's

fails = 0


def check(ok, what):
    global fails
    print(("ok    " if ok else "FAIL  ") + what)
    if not ok:
        fails += 1


def average_scene(path, w=96, h=64):
    """Linear sRGB with a log-average of 0.18: steps from 2.5 stops under a mid
    grey to 2.5 over, left to right, each row a little warm or cool"""
    tints = ((1.08, 1.0, 0.9), (0.92, 1.0, 1.1), (1.0, 1.0, 1.0), (1.1, 0.97, 0.95))
    rows = []
    for y in range(h):
        t = tints[(y * 8 // h) % len(tints)]
        row = []
        for x in range(w):
            v = 0.18 * 2 ** (5.0 * (x + 0.5) / w - 2.5)
            row += [v * t[0], v * t[1], v * t[2]]
        rows.append(row)
    with open(path, "wb") as f:
        f.write(b"PF\n%d %d\n-1.0\n" % (w, h))
        for row in reversed(rows):              # PFM: bottom row first
            f.write(struct.pack("<%df" % len(row), *row))


def mean(ppm):
    with open(ppm, "rb") as f:
        data = f.read()
    m = re.match(rb"P6\s+(\d+)\s+(\d+)\s+255\s", data)
    w, h = int(m.group(1)), int(m.group(2))
    px = data[m.end():m.end() + w * h * 3]
    return sum(px) / len(px)


def develop(devtest, film, cr2, out, locked=None):
    args = [devtest, "-f", film] + (["-L", "%.4f" % locked] if locked is not None else []) + [cr2, out + ".fop", out + ".ppm"]
    r = subprocess.run(args, capture_output=True, text=True, env=dict(os.environ, FOS_MIX="1"), timeout=120)
    if r.returncode != 0:
        print("FAIL  %s: %s" % (" ".join(args), (r.stderr.strip().splitlines() or ["exit %d" % r.returncode])[-1]))
        sys.exit(1)
    auto = re.search(r"scanner: key [\d.]+, (-?[\d.]+) EV", r.stderr)
    return mean(out + ".ppm"), float(auto.group(1)) if auto else None


def main():
    mkcr2, devtest, d = sys.argv[1:4]
    os.makedirs(d, exist_ok=True)
    scene = os.path.join(d, "average.pfm")
    average_scene(scene)
    frames = {}
    for ev in BRACKET:
        frames[ev] = os.path.join(d, "ev%+d.CR2" % ev)
        subprocess.run([mkcr2, frames[ev], "--small", "--seed", "7", "--image", scene, "--ev", str(ev)],
                       check=True, capture_output=True)

    auto = {ev: develop(devtest, NEG, frames[ev], os.path.join(d, "auto%+d" % ev)) for ev in BRACKET}
    lock_ev = auto[0][1]
    locked = {ev: develop(devtest, NEG, frames[ev], os.path.join(d, "lock%+d" % ev), lock_ev)[0] for ev in BRACKET}
    a = [auto[ev][0] for ev in BRACKET]
    l = [locked[ev] for ev in BRACKET]
    print("      automatic: " + "  ".join("%+d EV %.1f" % (ev, auto[ev][0]) for ev in BRACKET))
    print("      locked at %.3f EV: " % lock_ev + "  ".join("%+d EV %.1f" % (ev, locked[ev]) for ev in BRACKET))

    check(max(a) - min(a) <= SAME, "Lab scan, Automatic: a bracket of -2..+2 EV prints alike (%.1f apart, at most %.0f)"
          % (max(a) - min(a), SAME))
    steps = [l[i + 1] - l[i] for i in range(len(l) - 1)]
    check(min(steps) >= STEP, "Lab scan, Locked: each stop of the bracket prints brighter (steps %s, each at least %.0f)"
          % (" ".join("%.1f" % s for s in steps), STEP))
    check(abs(locked[0] - auto[0][0]) <= NEAR, "Lab scan, Locked at Automatic's EV: the 0 EV frame prints as Automatic does "
          "(%.1f against %.1f)" % (locked[0], auto[0][0]))

    for ev in (-2, 2):
        s_auto = os.path.join(d, "slide-auto%+d" % ev)
        s_lock = os.path.join(d, "slide-lock%+d" % ev)
        develop(devtest, SLIDE, frames[ev], s_auto)
        develop(devtest, SLIDE, frames[ev], s_lock, lock_ev)
        with open(s_auto + ".fop", "rb") as f1, open(s_lock + ".fop", "rb") as f2:
            check(f1.read() == f2.read(), "Lab scan, a slide film at %+d EV: Locked prints it as Automatic does" % ev)

    # the lock is kept between -4 and +6 stops, and what is not a number is not taken for one
    for arg, want in (("99", "6.000"), ("-99", "-4.000"), ("nan", "-4.000")):
        r = subprocess.run([devtest, "-f", NEG, "-L", arg, frames[0], os.path.join(d, "clamp.fop")],
                           capture_output=True, text=True, env=dict(os.environ, FOS_MIX="1"), timeout=120)
        got = re.search(r"scanner: locked, (-?[\d.]+|-?nan) EV", r.stderr)
        check(r.returncode == 0 and got and got.group(1) == want, "Lab scan, Locked at %s EV: held at %s EV (%s)"
              % (arg, want, got.group(1) if got else "exit %d" % r.returncode))
    r = subprocess.run([devtest, "-f", NEG, "-L", "abc", frames[0], os.path.join(d, "bad.fop")],
                       capture_output=True, text=True, env=dict(os.environ, FOS_MIX="1"), timeout=120)
    check(r.returncode == 2 and "not a number" in r.stderr, "Lab scan, -L abc: refused, not taken as 0 EV")

    print("scantest: all passed" if not fails else "scantest: %d failed" % fails)
    sys.exit(1 if fails else 0)


main()
