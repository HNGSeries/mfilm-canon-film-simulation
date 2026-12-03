# A locked lab scan (#168): what it would print at

**Provisional.** Nothing here is decided, and nothing on the camera uses it yet. The camera has no
setting for a locked scan; the darkroom can make one (`fos_dev_scan` in `ml-dev/filmos/fos_dev.c`) and
the computer build shows it (`devtest -L ev`). The numbers below are a starting point to decide from,
not measured values for any body.

## What is there

On a negative film stock, the darkroom's scanner takes every frame's log-average brightness to the same
key (`ml-dev/DEVELOPING.md`, step 5), so a bracket of −2 to +2 EV prints alike. A locked scan gives the
whole roll one exposure, `ev` stops before the film stock's own offset, so a frame under-exposed prints
darker and one over-exposed brighter. A slide film stock follows its exposure either way.

`ml-dev/filmos/sim/scantest.py` (run by `cardtest.sh`, so by CI) checks both on a made-up average
scene, its log-average a mid grey as a meter sets it, on the EOS M's sensor:

| | −2 EV | −1 EV | 0 EV | +1 EV | +2 EV |
|---|---|---|---|---|---|
| Automatic | 100.0 | 100.0 | 99.9 | 100.3 | 100.3 |
| Locked at −0.162 EV | 46.6 | 70.6 | 99.9 | 130.9 | 157.6 |

(the mean of the print's 8-bit values, Kodak Portra 400). Locked at the EV Automatic picks for the 0 EV
frame prints that frame as Automatic does, and every stop of the bracket 24 to 31 levels apart. A Fujichrome
Velvia 50 frame prints byte for byte the same either way. With no locked scan asked for, the prints are
byte for byte what they were before it existed (24 prints and JPEGs, three RAWs, four film stocks, two
sizes, against `main`).

## The one number: what a body's locked scan should be

What Automatic picks for a correctly metered frame of an average scene is the locked EV that prints such
a frame as Automatic does, which is what #168 asks of it. Metering puts a grey at the same raw value at
every ISO (the note above `white_row` in `fos_dev.c`), so one number per body should do.

Three ways to a number, none of them measured on a body yet:

| | EV | from |
|---|---|---|
| A | −0.16 | the simulator: `mkcr2` puts a metered grey about 3 stops under white, and an average scene there gets −0.162 |
| B | +0.5 | real frames: the median of what Automatic picked on 11 frames from 8 of M-Film's bodies, shot in an automatic exposure mode (below) |
| C | +1.0 | what a slide film stock is scanned at today |

B is the nearest to what people shoot, but its frames are of different scenes, and the scene moves the
number by more than a stop: two frames from the same 650D give −0.67 and +0.45. A per-body number needs
frames made for it (below).

### Proposed per body (provisional: B for every body until each is measured)

| body | locked EV (provisional) | real frames here, automatic exposure | what Automatic picked |
|---|---|---|---|
| EOS M | +0.5 | none (one in manual, not used) | — |
| EOS M2 | +0.5 | none | — |
| 100D | +0.5 | none (one in manual, not used) | — |
| 650D | +0.5 | 2 | +0.45; −0.67 (shot at −2, +1.33 picked) |
| 700D | +0.5 | 2 | +1.00; +1.67 (shot at −0.67, +2.34 picked) |
| 6D | +0.5 | none (one in manual, not used) | — |
| 70D | +0.5 | none | — |
| 5D Mark III | +0.5 | none | — |
| 550D | +0.5 | none (one in manual, not used) | — |
| 600D | +0.5 | 1 | +0.57 |
| 60D | +0.5 | 1 | −0.53 |
| 1100D | +0.5 | 2 | +0.52; +1.10 |
| 1300D | +0.5 | 1 | +0.31 |
| 500D | +0.5 | 1 | +0.32 |
| 50D | +0.5 | 1 | +1.97 (shot at −0.5, +2.47 picked) |
| 5D Mark II | +0.5 | none (one in manual, not used) | — |

A frame shot with exposure compensation counts as what Automatic would have picked without it (the
compensation added back). The frames are raw.pixls.us samples (CC0), one scene each, developed by
`devtest` with Kodak Portra 400 at each body's own scale; frames in manual exposure are left out, as
nothing metered them. The 11, in the table's order: the camera raw.pixls.us files each under, and its
file there (`https://raw.pixls.us/getfile.php/<n>/nice/...`):

| body | raw.pixls.us camera | getfile n | exposure compensation | Automatic picked | counted as |
|---|---|---|---|---|---|
| 650D | EOS Rebel T4i | 2203 | 0 | +0.45 | +0.45 |
| 650D | EOS 650D | not recorded | −2 | +1.33 | −0.67 |
| 700D | EOS Rebel T5i | 2651 | 0 | +1.00 | +1.00 |
| 700D | EOS 700D | 1474 | −0.67 | +2.34 | +1.67 |
| 600D | EOS 600D | 1586 | 0 | +0.57 | +0.57 |
| 60D | EOS 60D | 993 | 0 | −0.53 | −0.53 |
| 1100D | EOS 1100D | 1744 | 0 | +0.52 | +0.52 |
| 1100D | EOS Rebel T3 | 3920 | 0 | +1.10 | +1.10 |
| 1300D | EOS 1300D | 1555 | 0 | +0.31 | +0.31 |
| 500D | EOS 500D | 911 | 0 | +0.32 | +0.32 |
| 50D | EOS 50D | 1792 | −0.5 | +2.47 | +1.97 |

The median of the last column is +0.52, rounded to +0.5.

### How a body's number would be measured

1. On the body, at its lowest ISO, in Av with evaluative metering and no exposure compensation, fill the
   frame with an evenly lit grey card (or a plain wall), at f/8 and out of focus so no texture is
   left, and shoot RAW. Three frames.
2. `FOS_MIX=1 ./out/devtest -f portra400 frame.CR2 out.fop` prints `scanner: key K, E EV`.
3. The mean of the three `E` is that body's locked EV.

## Still to decide (#168)

- Where the setting lives: for the whole camera, or per roll, and whether it is kept with the roll so
  developing again gives the same prints.
- The EV per body: one of A, B, C for now, and measured per body as above, or another way.
- Whether Locked also changes what the film stock's curve sees, so over- and under-exposure look like
  film and not only darker or brighter (with #121).
- Darkrooms has to offer the same choice and give the same prints (#132).

Until those are decided there is no menu for it on the camera.
