# Toyota 86 GTS (Australia, 2017): Fujitsu Ten G-AVN11

Research notes for a second unit. **Nothing here has been tested on the car yet.** Each fact says how sure it is:

- **Checked**: read from this car's own map SD card on a computer (read-only).
- **Source**: from someone else's write-up, linked below. Not checked on this car.
- **Guess**: my own inference.

## The unit

| | | How sure |
|---|---|---|
| Car | 2017 Toyota 86 GTS, Australian market | Owner |
| Head unit | Toyota-branded 6.1" touchscreen. CD, USB, SD map card slot, DivX. Buttons: power/volume knob, AUDIO (DISP), voice, MAP | Owner (photo) |
| Maker / model | Fujitsu Ten (now Denso Ten), G-AVN family. The map card names the device `ften_gavn11`, sku `aus_toy` | Checked |
| Software version | **50.0811, dated 14/11/1** (1 Nov 2014). CD DSP version 1.04. From the Service Menu's *Version Information* screen | Checked (car) |
| Boot images | The card holds `EB.DAT`, `MM.DAT`, `RG.DAT`, `SS.DAT`, each labelled `11G-AVN_CBU` | Checked |
| OS | Windows CE. The boot images contain "Windows CE", "WINCE", `coredll` and CE image headers (`B000FF`, `ECEC`) | Checked (text found in the files, not seen running) |
| CE version / CPU | Windows CE 5.0 on a Hitachi SH-4 | Source: [corolla-firmware-upgrade](https://github.com/Luke-Hanna/corolla-firmware-upgrade), same `11G-AVN_CBU` label |
| Interface | The main screens are a Flash file (`Contents_10GAVN.swf`, ActionScript 2) inside `MM.DAT` | Source: same repo |
| Navigation | iGO (by NNG) with 2015 Q2 Australia + New Zealand maps, SUNA traffic. Licence file `FTEN_G-AVN_AUS_TOY@15Q2.lyc` | Checked |
| Map card | Toyota PZQ60-00554, 4 GB SDHC, paired to this car | Checked (label) |

### The map card layout (checked)

| Partition | Start | Size | What's on it |
|---|---|---|---|
| 1, FAT32 | byte 32256 (sector 63) | 3.65 GB | The four `.DAT` boot images in the root, `navigation\` (iGO maps, voices, speech, licence), `device.nng` |
| 2, type 0x0C | byte 3,645,702,144 | 303 MiB | Not readable by Windows. Starts with `FujitsuTEN_GAVN` (checked in the card image) |

The second partition matches the Corolla project's card exactly (303 MB, partition 1 at sector 63). Windows gives it a drive letter. **If Windows offers to format it, click Cancel.**

The car's software version is dated 1 Nov 2014. On the card, `MM.DAT` and `SS.DAT` are dated 19 Nov 2014, and `EB.DAT` and `RG.DAT` 31 Oct 2012. Guess: the unit is running the images on this card.

### Full card image (checked)

A full image of the whole card (both partitions, every byte) was made on 2026-12-19 with [`tools/backup-sd-card.ps1`](../tools/backup-sd-card.ps1), which only reads the card. It's 3,963,617,280 bytes, SHA-256 `ff9c6b29da151a1adf312af15850dc798692b2793025297ed8336682ed952b03`. It is kept **outside this repo**: it holds Toyota's licensed map data, and it must never be pushed. Note: the card already had Windows' `System Volume Information` folder when this image was taken. The car still accepted the card afterwards (checked on the car).

`device.nng` (in the root and in `navigation\license\`) was last written 11/12/2024, so the car itself writes to the card (guess: card pairing).

### Same family as the Corolla project, different build (checked + source)

| File | This card | Corolla project's image |
|---|---|---|
| `RG.DAT` | 714,384 bytes | 714,384 bytes |
| `EB.DAT` | 67,464 bytes | 67,120 (image size) |
| `MM.DAT` | 48,967,512 bytes | 25,199,220 (image size) |
| `SS.DAT` | 3,366,040 bytes | 3,138,908 (image size) |

The Corolla project's sizes are image sizes without the 512-byte header, so only `RG.DAT` clearly matches. Treat this card as **the same platform, but a different software build**. Never write the Corolla project's files to this card.

## What this means for the guides in this repo

The reference car (Hyundai, CE 6, ARM) and this unit (CE 5, SH-4, Flash interface) are very different.

| Guide | Does it carry over? |
|---|---|
| 00 Safety | Yes, but the recovery stick is **the original map card plus a full image of it** (see below). No official update stick for this unit is known. |
| 01 Get into Windows CE | **No.** The Hyundai 3-button combo doesn't apply. No known way to a CE desktop on this unit. |
| 02 Wi-Fi | **No.** The Realtek driver and `musbhcd.dll` fix are ARM and Hyundai-specific. Unknown if this unit's USB port can host a Wi-Fi adapter. |
| 03 Build programs | **No.** `tools/mkpe.py` builds ARM programs. This unit needs SH-4 programs, and there is no SH-4 Windows CE toolchain in either repo. |
| 04 to 07 | Not as written. On this unit, a new home screen would most likely mean changing the Flash interface, not running `.exe` programs. |

## What's known about getting in

Nobody has published a working way to a Windows CE desktop, a file browser, or running your own program on a G-AVN unit.

- **Card contents**: no `.exe` files and no option to launch another app (Source: [NaviTotal thread](https://www.navitotal.com/general-discussions-about-igo-core/toyota-fujitsu-ten-head-units-2012-t12494.html), 2013, same `ften_gavn11` / `aus_toy` unit; Checked on this card).
- **Changing the card**: removing or swapping the iGO licence file stops the system booting properly. Adding a newer map is shown as "inactive content" and ignored (Source: NaviTotal thread).
- **Copying the card**: one owner said an image copy worked. Another (2015) got a "check card" message from a cloned microSD. **Unclear whether a copy works in this car** (Source: NaviTotal thread).
- **Boot images on the card**: the unit's OS images live on the SD card, not only in the unit. They carry a CRC-32 checksum, and `RG.DAT` holds "boot/validation code" (Source: Corolla project, `docs/FORMAT.md`). Guess: a changed image may be rejected or may stop the unit booting until the original card goes back in. The Corolla project has **never** been tested on a car.
- **Customising**: the Corolla project's only suggested route is changing the Flash interface and files inside `MM.DAT`. That needs repacking an image and writing it to a card, which is exactly the untested, risky part.

### Hidden menus found on this car (checked, from the owner's photos)

The owner reached two menus. Both are in the car's service book, so they are meant to be used. The three physical buttons on the left of the screen are, top to bottom: **AUDIO**, **voice**, **MAP**.

| Menu | How to open it (checked on the car) |
|---|---|
| **Line Diag** | Press and hold **all three** left buttons (AUDIO + voice + MAP) together for a few seconds |
| **Service Menu** | Press and hold the **bottom two** (voice + MAP) for about 1 second, then also press and hold **AUDIO**. It opens after a couple of seconds |

On the Hyundai reference car, holding 3 buttons (including MAP) through a restart opens Windows CE. On this unit, holding all three opens Line Diag instead. Holding them **through a restart** has not been tried. Don't try it without a reason: on some units that kind of combo starts recovery or update modes.

**Service Menu** (green title bar):
- *Failure Diagnosis*: System Check, Diagnosis Recorder.
- *Function Check/Setting* (page 1): Panel&Steering Switch, Touch Switch, Microphone Check, Color Bar, GPS&Vehicle Sensors, Vehicle Signal, HF Voice Quality Setting. *Next Page* is empty (checked).
- *Service Information*: Program Update, Version Information (Fujitsu TEN, 50.0811 14/11/1, CD DSP 1.04).
- *Program Update* shows "Press OK to updating program", **blank** current and update versions, and "Please do not turn off ACC", with OK / CANCEL. **Always press CANCEL.** Guess: with nothing to update from, OK might do nothing, but it's the screen most able to brick the unit.

**Line Diag** (blue title bar, a factory test screen):
- *Connectivity Check*: GPS OK, MIC NG, Rr_CAM OK, AUX NG, USB NG. Guess: NG (no good) here likely just means no test device was plugged in, not a fault.
- *Vehicle Signal Check*: ILL+ (lights) OFF, SPD (speed) OFF, PKB (parking brake) ON, REV (reverse) OFF. So the unit reads the reverse, park brake and speed signals. Any future mod must respect REV for the rear camera.
- *Audio Check*: MODE / SEEK DOWN / SEEK UP, AM/FM readout, Speaker Check ON.
- *Setting* → *Camera Setting*: G-4D (selected), G-5D, G-XUV, S, WR, Y, E1, E2. Guess: these pick the reverse camera's guide lines for each car body. **Leave it on G-4D.**

The photos are kept locally by the owner, next to the card image, not in the repo.

### Service menus from other units

These are from **other** Fujitsu Ten units. They may do nothing on the 86, or open a dealer menu.

1. **Hilux, "Fujitsu Ten head unit"** ([NewHilux.net](https://www.newhilux.net/phpbb/viewtopic.php?t=32214), 2021): ignition on (engine off is fine), press and hold **AUDIO**, then switch the headlights on and off **four times**. The service menu should appear. Turn the ignition off to leave.
2. **Subaru F10 Display Audio** (Subaru bulletin quoted in the Corolla project): hold **HOME** and press **AUDIO/TUNE** five times. The 86 has no HOME button, so this probably doesn't apply.

Rules if you try menu 1: parked, handbrake on. **Only look and take photos.** Never press anything like *Memory Initialization*, *Program Update* or *Reset*. The useful result is the **software version** and **model code** it shows.

## Safe next steps, in order

Stop after any step that fails or looks wrong, and bring the result back to your AI.

1. ~~Check the car still accepts the card~~ **Done.** The first read was done with the lock off, so Windows added a hidden `System Volume Information` folder (2 tiny files) to partition 1. It's left in place, and the car still accepts the card.
2. ~~Make a full image of the whole card~~ **Done** (see *Full card image*). Keep a second copy somewhere else (another drive or cloud storage you control). This is your only way back, since no official update stick is known.
3. ~~Find a service menu~~ **Done** (see *Hidden menus found on this car*).
4. **Study copies on the computer only.** Using copies of this card's `.DAT` files, check the 512-byte header and the checksum against the Corolla project's `docs/FORMAT.md`, and list the programs and files inside this build. Use a small read-only reader written for this repo, not the Corolla project's `gavn.py` (unknown author, untested: read its notes, don't run its code). No writing to any card.
5. **The first real car test, only if you decide to go further**: write the untouched full image to a **spare** card and see if the car accepts it. If a clone is rejected (card pairing), any card-based mod is a dead end, and the original card must never be changed.
6. **Ask the community** with the exact names: Fujitsu Ten G-AVN, `ften_gavn11`, `11G-AVN_CBU`, Windows CE 5, SH-4. Best places: Australian 86/BRZ forums, Toyota/Subaru Fujitsu Ten threads, and the Corolla project's author.

If no one has a way in and a cloned card is rejected, an aftermarket CarPlay / Android Auto unit is the practical way to a modern interface. Keep the factory unit and map card to put back.

## Sources

- [Luke-Hanna/corolla-firmware-upgrade](https://github.com/Luke-Hanna/corolla-firmware-upgrade): `11G-AVN_CBU_DA` card format, CE 5.0 / SH-4, Flash interface, `gavn.py`. Offline only; never tested on a car.
- [NaviTotal: Toyota - Fujitsu Ten head units 2012](https://www.navitotal.com/general-discussions-about-igo-core/toyota-fujitsu-ten-head-units-2012-t12494.html): same `ften_gavn11` / `aus_toy` card. Licence, map and copy behaviour.
- [NewHilux.net: Fujitsu Ten head unit secret menu](https://www.newhilux.net/phpbb/viewtopic.php?t=32214): service menu sequence (Hilux).
- [Toyota bulletin: map SD card VIN lock](https://static.nhtsa.gov/odi/tsbs/2018/MC-10129980-9999.pdf) and [card pairing](https://static.nhtsa.gov/odi/tsbs/2017/MC-10142491-9999.pdf) (US models, same principle likely).
- [Toyota bulletin: map card update on Fujitsu Ten units](https://static.nhtsa.gov/odi/tsbs/2018/MC-10129979-9999.pdf): a card can start a software update when inserted.
- Not readable: [FJ Cruiser Club AU thread](https://fjcc.com.au/forum_fjcc/index.php?topic=11047.0) (blocked), [Subaru XV forum: SatNav tips and hacks](https://www.subaruxvforum.com/threads/satnav-tips-and-hacks.1231/page-5) (redirected to a paywall gateway). Worth reading in a browser.
