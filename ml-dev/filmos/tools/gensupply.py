"""The film supply that the third film mode keeps to: ML/FILMSUP.TXT.

    python3 gensupply.py --out ML/FILMSUP.TXT portra400:36:2 hp5:24:1
    python3 gensupply.py --out ML/FILMSUP.TXT --from a-list.txt      # one "key exposures count" a line

The camera reads that file when Settings > Film mode is Ultra, spends a can for every roll it loads,
and writes what it has spent to ML/FILMSUP.USE beside it. The list is what you brought; the record is
what it cost.

Writing this file again is how a supply is replaced. Deleting the record as well is how it is made
fresh: a new order. Nothing on the camera forgets the record, because the film mode that ignores the
supply altogether, Realistic, is one setting away and leaves the record where it was.

The keys are the ones the films are known by (films/films.py, and tools/catalog.py for what the shelf
shows of them), the sizes are the three the exposure chip offers, and a key the films do not have is
refused here rather than written: the camera ignores a line it cannot match, so a wrong key would
quietly leave that film out of the supply.
"""

import argparse
import difflib
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
LAB = HERE.parents[1] / "films"
sys.path.insert(0, str(LAB))
sys.path.insert(0, str(HERE))
from films import FILMS  # noqa: E402

SIZES = (36, 24, 12)          # FOS_NEXP in fos.h, fos_exposure_choices in fos_film.c
MAX_CANS = 999                # what fos_supply_load accepts
HEADER = "v1"


def parse(entry):
    """one "key:exposures:count", or "key exposures count" from a file"""
    parts = entry.replace(":", " ").split()
    if len(parts) != 3:
        raise SystemExit(f"gensupply: {entry!r} is not a film, a size and a count")
    key, exposures, count = parts[0], parts[1], parts[2]
    if key not in FILMS:
        near = difflib.get_close_matches(key, list(FILMS), n=3)
        raise SystemExit("gensupply: no film called %s%s" % (key, ("; did you mean " + ", ".join(near)) if near else ""))
    if not exposures.isdigit() or int(exposures) not in SIZES:
        raise SystemExit("gensupply: %s: the sizes are %s" % (exposures, ", ".join(str(s) for s in SIZES)))
    if not count.isdigit() or int(count) > MAX_CANS:
        raise SystemExit("gensupply: %s: the counts are 0 to %d" % (count, MAX_CANS))
    return key, int(exposures), int(count)


def main():
    ap = argparse.ArgumentParser(description="Write ML/FILMSUP.TXT, the film supply the camera keeps to.")
    ap.add_argument("--out", required=True, help="the file to write, ML/FILMSUP.TXT on the card")
    ap.add_argument("--from", dest="src", help="a file of 'key exposures count' lines, # for a comment")
    ap.add_argument("films", nargs="*", help="key:exposures:count, as many as you like")
    a = ap.parse_args()

    entries = list(a.films)
    if a.src:
        for line in Path(a.src).read_text().splitlines():
            line = line.split("#")[0].strip()
            if line and line != HEADER and not line.startswith(("key ", "film ")):
                entries.append(line)
    if not entries:
        raise SystemExit("gensupply: a supply needs at least one film")

    out, seen, cans = [], {}, 0
    for e in entries:
        key, exposures, count = parse(e)
        if (key, exposures) in seen:
            raise SystemExit("gensupply: %s in %d is already in the list; the camera keeps one line per film and size"
                             % (key, exposures))
        seen[(key, exposures)] = count
        out.append("%s %d %d" % (key, exposures, count))
        cans += count

    path = Path(a.out)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text("# the film supply, written by gensupply.py\n%s\n%s\n" % (HEADER, "\n".join(out)))
    print("%s: %d can%s of %d film%s, %d in 36, %d in 24, %d in 12" % (
        path, cans, "" if cans == 1 else "s", len(seen), "" if len(seen) == 1 else "s",
        sum(c for (k, e), c in seen.items() if e == 36),
        sum(c for (k, e), c in seen.items() if e == 24),
        sum(c for (k, e), c in seen.items() if e == 12)))


if __name__ == "__main__":
    main()
