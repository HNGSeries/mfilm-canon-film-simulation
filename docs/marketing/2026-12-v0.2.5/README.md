# v0.2.5 promo carousel

Draft social carousel for the v0.2.5 release. Not posted yet: posting needs คุณเฮง's approval.

- `slides/` the five 1080×1350 PNGs, in posting order
- `post.html` the source; each slide is `post.html#s1` to `#s5`
- `img/` camera backs (from `site/img/backs`), front cutouts of the 70D, M2 and 1200D (`cam-*.png`), the M-Film logo and app screenshots
- `photos/` the cover photos (water lily, wild flower), developed from the original CR2s at 2400 px (the CR2s stay out of git)
- `img/sample-gold200.jpg` the wide cover photo, the Gold 200 sample from `site/img/samples/` (rendered by M-Film)
- `post-draft.md` captions for Instagram, Threads and X, plus what we chose not to claim

## Render again

`post.html` needs Barlow and Barlow Condensed (Google Fonts, OFL) in a `fonts/` folder next to it:
`Barlow-Medium.ttf`, `Barlow-SemiBold.ttf`, `Barlow-Bold.ttf`, `BarlowCondensed-Bold.ttf`.

```powershell
$d = "<this folder>"
foreach ($s in 1..5) {
  & "C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe" --headless=new --disable-gpu --hide-scrollbars `
    --allow-file-access-from-files --virtual-time-budget=3000 --window-size=1080,1350 `
    --screenshot="$d\slides\mfilm-0.2.5-$s.png" "file:///$($d -replace '\\','/')/post.html#s$s"
}
```

Supported camera list on slide 4 follows `ml-dev/cameras.txt` at v0.2.5.
