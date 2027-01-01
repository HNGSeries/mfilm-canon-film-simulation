# Testing M-Film on your camera

M-Film was made on the **Canon EOS M**. The same code **builds** for 16 more cameras (EOS M2, 100D, 650D,
700D, 6D, 70D, 5D Mark III on two firmwares, 550D, 600D, 60D, 1100D, 1300D, 500D, 50D, 5D Mark II), and
testers have tried most of them: the [camera table](README.md#cameras) says how far each one got and
what's still wrong. If yours needs a first tester, or has a known problem you can check, you can help:
it takes about 20 minutes, and you can always go back.

> **Is it safe?** Magic Lantern runs from the card and changes nothing permanent in the camera.
> The worst that usually happens is that the camera doesn't start with the card in: take the
> battery and the card out, and it starts normally again. Still, this is untested software on your
> camera, at your own risk. Keep a fully charged battery and don't try it in the middle of a shoot.

## 1. Get the files

From the [latest release](../../releases/latest) (or the newest run under *Actions*), download
`mfilm-<your camera>-<its firmware>-<version>.zip` (the version is the release's, for example `mfilm-eosm-202-0.2.5.zip`; `_BETA` at the end, as in `mfilm-eosm2-103-0.2.5_BETA.zip`, marks a camera not yet tried, or with a known problem). Up to 0.2.4 the name was `M-Film-<version>-camera-<platform>.zip` (`M-Film-0.2.4-camera-EOSM.202.zip`), and before 0.2.4 it had no version in it:

<!-- cameras:start -->
| Camera | Canon firmware it needs | File |
|---|---|---|
| Canon EOS M | 2.0.2 | `mfilm-eosm-202-<version>.zip` |
| Canon EOS 5D Mark II | 2.1.2 | `mfilm-5d2-212-<version>.zip` |
| Canon EOS 5D Mark III (firmware 1.1.3) | 1.1.3 | `mfilm-5d3-113-<version>.zip` |
| Canon EOS 5D Mark III (firmware 1.2.3) | 1.2.3 | `mfilm-5d3-123-<version>.zip` |
| Canon EOS 6D | 1.1.6 | `mfilm-6d-116-<version>.zip` |
| Canon EOS 50D | 1.0.9 | `mfilm-50d-109-<version>.zip` |
| Canon EOS 60D | 1.1.1 | `mfilm-60d-111-<version>.zip` |
| Canon EOS 70D | 1.1.2 | `mfilm-70d-112-<version>.zip` |
| Canon EOS 100D / Rebel SL1 / Kiss X7 | 1.0.1 | `mfilm-100d-101-<version>.zip` |
| Canon EOS 500D / Rebel T1i / Kiss X3 | 1.1.1 | `mfilm-500d-111-<version>.zip` |
| Canon EOS 550D / Rebel T2i / Kiss X4 | 1.0.9 | `mfilm-550d-109-<version>.zip` |
| Canon EOS 600D / Rebel T3i / Kiss X5 | 1.0.2 | `mfilm-600d-102-<version>.zip` |
| Canon EOS 650D / Rebel T4i / Kiss X6i | 1.0.4 | `mfilm-650d-104-<version>.zip` |
| Canon EOS 700D / Rebel T5i / Kiss X7i | 1.1.5 | `mfilm-700d-115-<version>_BETA.zip` |
| Canon EOS 1100D / Rebel T3 / Kiss X50 | 1.0.5 | `mfilm-1100d-105-<version>.zip` |
| Canon EOS 1200D / Rebel T5 / Kiss X70 | 1.0.2 | `mfilm-1200d-102-<version>.zip` |
| Canon EOS 1300D / Rebel T6 / Kiss X80 | 1.1.0 | `mfilm-1300d-110-<version>_BETA.zip` |
| Canon EOS M2 | 1.0.3 | `mfilm-eosm2-103-<version>.zip` |
<!-- cameras:end -->

The firmware must match exactly (MENU → last settings tab → *Firmware ver.*).

**650D / T4i: 1.0.4 only.** Canon's newest firmware for the 650D is 1.0.5, and M-Film needs 1.0.4: don't
update to 1.0.5. From an older one (1.0.1, say), 1.0.4 is a normal update. We haven't found a Canon page
that still offers the 1.0.4 file (`v104-t4i-650d-x6i-win.zip`), and no one has told us of a 650D going
back from 1.0.5 to 1.0.4 ([#334](../../issues/334)). If you know of an official link, tell us there.

**One file a camera (since 0.2).** The film OS is a module that loads after the camera has started
(`ML/modules/filmos.mo`), on every camera: Magic Lantern then takes about as much of the camera's memory
at power on as it does alone ([MEMORY.md](ml-dev/MEMORY.md)). The 100D, 70D, 550D, 600D, 1100D, 650D and
700D have run it this way since 0.1.5. On the EOS M, 6D, 5D Mark III, 60D, 500D, 50D and 5D Mark II the
film OS was built into Magic Lantern until 0.1.6 (their module build was the `-module.zip`), so on those
0.2 is the first release that loads it: **say whether it starts**, even if all you can say is "it works".
If the film shelf doesn't appear and you see Magic Lantern's own menu instead, the module didn't load:
its line in the *Modules* tab says why. Tell us what it says.

## 2. Install

On a [Canon EOS 1300D](#canon-eos-1300d) or [Canon EOS M2](#canon-eos-m2), read its section below
first: the M2's card must not be formatted, and neither camera uses *Firmware ver.* → update.

> **Taking the card out.** Each time, switch the camera off and open the card door, then wait for
> the card light to blink and go out (or 5 seconds, even if it doesn't blink) before you take the
> card out. Opening the door wakes the camera, even switched off, and Canon's firmware can use the
> card for a few seconds without lighting the light. Taken out too soon, the camera can hang and
> drain its battery: take the battery out and put it back, and it starts again
> ([Magic Lantern's INSTALL.txt](https://github.com/reticulatedpines/magiclantern_simplified/blob/ed3e7c0dfacfdeaf3349dee73edf9e3621217462/doc/INSTALL.txt),
> [FAQ.txt](https://github.com/reticulatedpines/magiclantern_simplified/blob/ed3e7c0dfacfdeaf3349dee73edf9e3621217462/doc/FAQ.txt)).

1. Format a card **in the camera**, then copy everything from the zip to the card's root.
2. Camera off, card in, camera on. MENU → *Firmware ver.* → update (first time only: this lets the
   camera start Magic Lantern from the card).
3. Switch the camera off and on.
4. In Canon's menu set **Image quality** to **RAW** (RAW+JPEG works too) and **Image review** to
   **Off**. The in-camera darkroom develops the RAWs: frames shot as JPEG can't be developed.

### Canon EOS 1300D

> **Only Canon's internal build 4.4.6 of firmware 1.1.0.** Canon shipped 1.1.0 as at least two internal
> builds, 4.4.6 and 4.4.7, and Canon's menu shows 1.1.0 for both. Magic Lantern's 1300D port is made for 4.4.6:
> on 4.4.7 the screen stays black at power on and nothing is written to the card, not even
> `ML/FILMROLL.LOG` ([#299](../../issues/299),
> [magiclantern_simplified#310](https://github.com/reticulatedpines/magiclantern_simplified/issues/310)).
> If that happens, take the battery out, take the M-Film card out, and put the battery back: the camera
> starts without Magic Lantern again. 4.4.7 isn't supported, so keep the M-Film card out of that camera.
> To stop it looking for a Magic Lantern card at all, connect it to mlinstall and choose
> **Disable Custom Boot** ([Remove it](#4-remove-it)).

The 1300D has no `ML-SETUP.FIR`: Magic Lantern doesn't make one for it. Step 2 above is done from a
computer instead, with [mlinstall](https://github.com/petabyt/mlinstall) (free, GPL), as Magic
Lantern's developers suggest. From 0.2.4 the 1300D's zip carries it, in the folder `mlinstall-for-your-computer`
(Windows, Mac and Linux; its `README.txt` says which file is which): that folder doesn't go on the card ([magiclantern_simplified#325](https://github.com/reticulatedpines/magiclantern_simplified/issues/325)).
Magic Lantern's 1300D port is new (October 2026) and marked experimental by its authors.

The buttons below are named as in mlinstall 1.1.2, the one in the zip; other versions may word them differently.

1. **Check Canon's internal build first**, before any M-Film card goes in. Camera on, with no M-Film card in
   it, connected to the computer by USB. In mlinstall's USB tab press **Connect to Camera**, and read the line
   `Build version` in its log. Connecting only reads from the camera: nothing is installed yet.
   - `Build version: 4.4.6 …`: this is the one M-Film is made for. Go on.
   - `Build version: 4.4.7 …`, or any other number: **stop here.** M-Film doesn't start on it: the screen stays black.
   - No `Build version` line, or `Failed to get build version`: don't go on by guessing. Press Disconnect and
     connect again; if it still doesn't show, ask us in an [issue](../../issues) first.

   Canon's own menu can't tell you this: it says 1.1.0 for both.
2. Format a card in the camera and copy the zip's files to it, as in step 1 above, all but `mlinstall-for-your-computer`.
3. Camera on, connected by USB again. In mlinstall, **Connect to Camera**, then **Enable Custom Boot** (*Enable
   Boot Disk* in some versions). This tells the camera to start Magic Lantern from a card. It doesn't need
   administrator rights.
4. Camera off, card in the computer's reader. In mlinstall's **Card** tab, under *Card Boot Flags*, press
   **Enable** (*Write card boot flags* in some versions; it writes `EOS_DEVELOP` and `BOOTDISK`). This one needs
   administrator rights (Windows: *Run as administrator*; Linux: `sudo`). It writes to the first card called
   `EOS_DIGITAL` it finds: have only that card plugged in. **On a Mac, mlinstall 1.1.2 can't do this step**
   (its Card tab says so): do it on a Windows or Linux computer. The steps over USB work on a Mac.
5. Card back in the camera, camera on, then set Canon's menu as in step 4 above.

Good to know before you start:
- **Two builds called 1.1.0** (the note above). Magic Lantern can't tell them apart yet, so it starts on
  4.4.7 too and hangs there: step 1 is the only check before the card goes in.
- **Loading a roll doesn't change the camera's settings here.** Magic Lantern can't change ISO, white
  balance or picture style on the 1300D yet, so set ISO yourself. The film's look comes when the roll is
  developed, in the camera or in Darkrooms.
- **The buttons have other names here.** INFO is **DISP**, and there is no trash button: a short press
  of **Av** opens Home (0.2.4 still shows INFO and TRASH on screen; releases after it show DISP and
  AV). Av opens Home only with the dial on
  **P, Tv, Av or M**: on the green Auto square and the scene modes Magic Lantern doesn't see the Av
  button at all. In Canon's menu it doesn't work either: leave the menu first (MENU or a half-press of
  the shutter), then Av. MENU on M-Film's Home goes back to the camera, and MENU again on the shooting
  screen opens Canon's own menu.
- **Don't add Magic Lantern's RAW video modules** (`mlv_lite` and the like) to the card: Magic Lantern
  has reports of them damaging 1300Ds for good
  ([magiclantern_simplified#199](https://github.com/reticulatedpines/magiclantern_simplified/pull/199)).
  The M-Film zip leaves them out.

### Canon EOS M2

The M2 isn't in Magic Lantern's own source: M-Film builds it from a port made by Magic Lantern's
community, and its zip has no `ML-SETUP.FIR`, because none for the M2 can be traced to Magic Lantern's
developers. So step 2 above can't be done with this zip. For now it's for M2s that already start
Magic Lantern:

1. Copy everything off the card your M2 already starts Magic Lantern from, to keep it. Don't format the
   card: it has to keep its boot flags.
2. Delete `autoexec.bin` and the `ML` folder from the card, then copy everything from the zip to its root.
3. Card in, camera on: the film shelf should appear. Then step 4 above.

If your M2 has never run Magic Lantern, mlinstall may set it up as on the 1300D (steps 3 and 4 there),
but no one has tried it on an M2 yet. If you try, tell us what happened.

Canon's newest firmware for the M2 is 1.0.4, and M-Film needs 1.0.3: stay on 1.0.3, don't update to 1.0.4.

## 3. What to try, and what to tell us

Go through these and note what happens (a photo of the screen helps a lot):

- [ ] The camera starts, and the **film shelf** appears (on a DSLR, from the normal shooting screen
      with LiveView off; give it up to 15 seconds).
- [ ] **Colours** look right (shelf canisters: Portra yellow, Ektar red; Settings → Advanced → Screen colour has a chart).
- [ ] **Buttons**: the dial and arrows move along the shelf, SET loads a film, MENU goes back,
      half-shutter returns to the camera. Which buttons do nothing?
- [ ] **Trash** (a short Av press on the 1100D and 1300D, with the dial on P, Tv, Av or M) opens Home; **PLAY** opens the prints instead of Canon's playback.
- [ ] Load a roll and shoot a few frames **through the viewfinder**, and a few in **LiveView**.
      Does the frame count go up? Is the HUD drawn in LiveView?
- [ ] *Settings → Viewfinder*: try **Minimal**, **Rangefinder** and **Clean**. Is each drawn whole, and does
      the one before it leave nothing behind? Is the **battery** beside the clock right (a percentage on the
      60D, 6D, 70D, 5D Mark II and III; an icon on the others)?
- [ ] With a manual (adapted) lens, turn off *Settings → Exposure simulation*. Is LiveView bright enough
      to focus? Does the HUD's meter needle still move when you half-press?
- [ ] Finish the roll and **develop it in the camera** (Darkroom → INFO): once **Small**, once **Medium** or
      **Large** (delete the prints in between: ◀ → *Prints only*). Do prints come out at the size you chose,
      or does the camera say *Not enough memory* and make a smaller one? How long per frame at each size?
      `ML/FILMROLL.LOG` has a `dev: frame N: read ... ms, ... big print ... ms` line for each: please attach it.
- [ ] In the prints, open a frame developed Medium or Large and turn the **wheel**: does it zoom, and do the
      arrows move about? While developing, **INFO** dims the screen: does any button bring it back, and is
      the screen as bright as before once it is done?
- [ ] In the Darkroom, **◀** on a developed roll: *Delete roll* → *Prints only* → *Delete*. On a computer:
      are its JPEG folder in `DCIM` and `ML/DARKROOM/Rnnn` gone, with no empty folder left?
- [ ] Open the card in **Darkrooms** on a computer: are the rolls and films there?

Then [open an issue](../../issues/new/choose) with: your camera and firmware, what worked, what didn't,
and the file **`ML/FILMROLL.LOG`** from the card attached.

### If *Firmware ver.* says "Memory card containing firmware is required to update"

The camera found no update file it accepts on the card:
- The Canon firmware isn't exactly the one in the table: `ML-SETUP.FIR` only works on that version.
- `ML-SETUP.FIR` isn't at the top of the card. Unzipping on a Mac, or with Windows' *Extract All*, often
  makes a folder (`mfilm-eosm-202-0.2.5/`). The card's top level should show `autoexec.bin`,
  `ML-SETUP.FIR` and `ML`.
- On a Mac, hidden `._` files next to them can trip the camera. With the card in the reader, run
  `dot_clean -m /Volumes/EOS_DIGITAL` in *Terminal* (your card's name in place of `EOS_DIGITAL`),
  then eject the card before taking it out.

### If *Firmware ver.* → update stays on *Loading*

The installer started but can't go on, most often because the Canon firmware isn't the one in the table.
`ML-SETUP.FIR` isn't a Canon firmware update: it only tells the camera to start Magic Lantern from the
card, so nothing is being written to the camera while it waits.
- Take the battery out, wait a few seconds and put it back: the camera starts normally (take the card
  out if it doesn't).
- Check *Firmware ver.* with the mode dial on P or M. On the **1100D** Canon's newest firmware is 1.0.6
  and M-Film needs 1.0.5: go back with Canon's own 1.0.5 updater first ([#81](../../issues/81)), then
  install again.
- Copying the files on Linux: unmount the card (or run `sync`) before taking it out, so every file is
  written whole.
- If the firmware is right and it still stays on *Loading*, tell us: the camera, the zip, the card's size
  and whether the card light blinks ([#87](../../issues/87)).

### If the installer says the Canon firmware is the wrong version

"Incorrect firmware version", though *Firmware ver.* shows the number in the table
([#322](../../issues/322)). This comes from Magic Lantern's installer, before M-Film starts. It checks the
Canon firmware **in the camera**, not the files on the card, so copying M-Film again doesn't change it.
- Check that the zip is the one for your camera.
- What it asks for is Canon's own firmware installed again, the same version, with Canon's updater. We
  haven't tried this on every camera: it helped a 550D ([#48](../../issues/48)). Only use Canon's official
  file for your exact camera and version, with a full battery and the M-Film card out.
- If it says so again after that, stop there, and send us a photo of the message and of the *Firmware ver.*
  screen, and the zip's name.

### If the camera says "Error loading 'ML/MODULES/...sym': File does not exist"

A file is missing from `ML/modules` on the card, and without it Magic Lantern loads no modules, M-Film
included ([#320](../../issues/320)). Your pictures and rolls aren't affected.
- Copy `DCIM` and `ML/FILMROLL.LOG` to the computer first.
- From the zip of the **same M-Film version**, copy the files in `ML/modules` into `ML/modules` on the card.
  Don't replace the whole `ML` folder: `ML/DARKROOM` has your prints, `ML/SETTINGS` your settings.
- Eject the card on the computer before taking it out.

### If the camera says "ML directory not found"

Magic Lantern's installer (`ML-SETUP.FIR`, run by *Firmware ver.* → update) prints this, with
"Please copy all ML files.": it found `autoexec.bin` at the top of the card, but no `ML` folder next to
it ([#42](../../issues/42)). On a computer, the card's top level should look like this, with no folder
around it:

```
autoexec.bin
ML-SETUP.FIR
ML/
```

- Unzipping often makes a folder (`mfilm-6d-116-0.2.5/`; Windows' *Extract All* does too). Copy what
  is inside it, the `ML` folder included, not the folder itself.
- Format the card **in the camera** first, not on the computer, then copy the files onto it.
- A card bigger than 32 GB is formatted as exFAT. If a big card keeps saying this, a card of 32 GB or
  less is a good second try.

### If Canon's screen flickers over M-Film's

Some DSLRs keep drawing their own screen over M-Film's (the top plate, the HUD or a film OS page).
M-Film puts its own back as soon as it sees that. With **Settings → Advanced → Debug log** on, `ML/FILMROLL.LOG`
says what it saw. A line with "seen N times so far" is written the 1st, 51st, 101st... time: N counts
the times, not the lines.
- `hud: the plate: Canon drew over rows 22-60 (39 of them), put back; seen 51 times so far, logged every 50th`
  (`film os:` on a film OS page).
- `Canon took its screen back, held again`: Canon let go of the hold M-Film keeps on its screen.
- `Canon took its screen back 5 times in 3 s: this camera doesn't keep the hold, not taking it again
  until a restart`: on this camera the hold never sticks (the 100D, #73), so from here M-Film works as
  0.1.5 did: it only puts back what Canon draws over.
- `screen: Canon put its other buffer on the screen`: Canon showed its own copy of the screen in
  front of M-Film's, rather than drawing over it.
- `film os: open; Canon GUI mode 2 (asked 2) after 60 ms, hold taken`: how the film OS opened. A mode
  other than the one asked means Canon kept its own screen, and its buttons.
- `drawn over for 2 s on end ..., not checking for 5 s`: Canon draws there all the time, and M-Film
  stops putting its screen back for a while.

Attach the log and say when the flicker happens: when the camera is idle, when the meter moves,
after each shot, or when you switch screens.

### If M-Film's screen doesn't come up

The camera works, but when M-Film should open, Canon's screen stays, or a black one. `ML/FILMROLL.LOG`
says when the film OS opened, and what made it leave:
- `film os: open; Canon GUI mode 2 (asked 2) after 230 ms, hold taken; display off before, on at the hold
  (waited 70 ms)`: the camera's display was off when the film OS was asked for, and M-Film waited 70 ms
  more for it to come on (it waits 1 s at most). `off at the hold`: it hadn't by then.
- `film os: left after 30 ms: display off; display off, Canon GUI mode 2`: what made the film OS leave,
  then the display and Canon's mode as it let go. `shutter or REC button` and `half-press` are the
  camera's buttons, `power off` the camera being switched off, and `Canon's GUI mode` a screen of Canon's
  own. `by itself` is one of its own pages closing it, or no memory for it (an `alloc:` line says so).

Attach the log, and say what you pressed and what the screen did.

### If you turned on Magic Lantern's console

The MENU button opens M-Film, so Magic Lantern's menu (where the console is switched off) can't be
reached while M-Film runs. On a computer, open `ML/SETTINGS/magic.cfg` on the card and change
`module.console = 1` to `module.console = 0`.

### If it doesn't start

Battery out, card out. Then please tell us, because it most likely means the program is too big for
that camera's memory (on the EOS M the limit is about 727 KB at boot; with the film OS as a module
Magic Lantern takes 490–575 KB, and most cameras' limits aren't known yet). Say
which camera and firmware, and whether the card light stayed on.

## 4. Remove it

Format the card in the camera. To stop the camera looking for Magic Lantern at all, run
`ML-SETUP.FIR` again from *Firmware ver.* and choose to remove the boot flag. On the 1300D, connect it to
mlinstall and **Disable Custom Boot** (*Disable Boot Disk* in some versions). On the EOS M2, don't format
the card: it has to keep its boot flags, and M-Film's zip has no `ML-SETUP.FIR` to put them back, or to remove the camera's boot flag (no one has
tried mlinstall on an M2 yet). Instead, delete `autoexec.bin` and the `ML` folder from the card and copy
back what you kept in step 1 of [Canon EOS M2](#canon-eos-m2).

Thank you! Every camera someone tries moves it from *testing* to *working* in the
[list on the front page](README.md#cameras).

## 5. If you shoot film: a paired shot

A film stock is measured against the real film from one roll of it and the same frames on a Canon, with
a colour chart in them. How to shoot one, what to ask the lab, and what to hand over:
[docs/paired-shot.md](docs/paired-shot.md) ([ไทย](docs/paired-shot.th.md)).
