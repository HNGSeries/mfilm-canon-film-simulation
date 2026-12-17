# M-Film Sony: published files

M-Film Sony is an in-camera app for Sony PlayMemories Camera Apps bodies (a5000, a5100, a6000, a6300,
a6500). Its source is private (`HNGSeries/mfilm-sony-film-simulation`); this folder holds what is
published, so mfilm.app can link to it:

| Path | What |
|---|---|
| `apk/mfilm-sony-<version>.apk` | The signed app (exactly one). Same signing key as every earlier test build, so it installs over them. |
| `installer/` | Copy of the private repo's `installer/` (the one-click installer: a Tk window around Sony-PMCA-RE by ma1co, MIT). `make_icons.py` reads `../icon-512.png` here. |
| `icon-512.png` | The app's launcher icon, for the installer's icons. |

`.github/workflows/sony.yml` builds the installer for Windows, Mac Apple Silicon and Mac Intel and
self-tests it on every push here. Run it from Actions on `main` with a tag (e.g. `sony-v0.1.3-beta`) to put
the three installers, the APK and `SHA256SUMS.txt` on that pre-release. It is a pre-release so it never
becomes "latest" (the Canon EOS `v*` releases keep that). The site links to the files by name:
`CFG.sony` in `site/assets/js/config.js`.

New app version: replace the APK in `apk/` (keep one), bump `CFG.sony.version`, `tag` and `files.apk`,
merge, run the workflow with the new tag. When `installer/` changes in the private repo, copy it here.
