# Canister labels

`FOSCANS.BIN` is the label of every film stock's canister on the shelf, drawn from the canister art of
M-Film for Sony (`art/canisters` in HNGSeries/mfilm-sony-film-simulation) in the film OS's own colours.
The build puts it on the card as `ML/DATA/FOSCANS.BIN`; `fos_film.c` reads a canister's label from it
when the canister is first painted. A card without it, or a film not in it, gets the labels the film OS
paints itself, so the file can be left off or be older than the films.

Made at Sony commit `ef504855e87a441f942663a215089490313a335f`, 68 films:

    python3 ml-dev/filmos/tools/gencans.py <mfilm-sony>/art/canisters ml-dev/filmos/cans/FOSCANS.BIN --preview labels.png

It needs Python 3 with Pillow and NumPy, and the Sony repository checked out; it imports that
repository's `liveries.py` and `render.py` from there rather than copying them (they are GPL-3.0, this
repository GPL-2.0; HNGSeries made the art and releases the labels it makes here under GPL-2.0 as well),
and takes the films in the order `tools/genfilms.py` gives them. Run it again when a
film is added there or its art changes. The format is in the script's opening comment.

What changes on the way: the art's colours become the nearest of the film OS's ten colour ramps (a teal
becomes a green, a pink a red), the label covers the part of the canister the camera shows from the
front round to the felt lip, and the back, the lip, the DX code, the barcode and "PROCESS" stay the film
OS's own. Canisters whose art has black caps get black caps.
