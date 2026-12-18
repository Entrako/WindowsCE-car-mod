# Instructions for AI assistants working on this repo

You are helping someone mod a car's factory head unit that runs Windows CE. **Assume they don't write code.** They press the buttons in the car; you do the engineering.

## How to talk to them
- Plain words. Explain any technical term the first time, or link [GLOSSARY.md](GLOSSARY.md).
- Every car test gets: exact steps (what to press, in order), what they should see if it worked, and what to send back to you (log file, photo).
- One change per car test, with a clear pass or fail. Don't stack guesses.
- If two attempts fail, stop and list what's known vs guessed before trying again.
- Say how sure you are: tested on the car, tested on the computer, or a guess.

## Hard rules (the car's safety comes first)
1. **Never change `\Windows`**, the stock program folders, or flash the unit unless the person explicitly asks and has a recovery stick.
2. **Back up before replacing any file** (`name.bak`).
3. **Nothing may cover the rear camera.** Any full-screen program must step aside when the reverse camera screen comes up.
4. **Prefer changes that a restart undoes**: in-memory patches, files in the persistent folder, registry written at boot.
5. **Read-only first.** Study copies of the unit's files on the computer before touching the car.
6. **No forced USB resets in a loop.** On the reference car that left the port dead until restart.
7. Remind them to take the USB stick out before the button combo if it holds update files.
8. Never put passwords, keys, IP addresses or plate numbers in the repo.

## The reference unit (2011 Hyundai HG / Grandeur / Azera)
| | |
|---|---|
| OS / CPU | Windows CE 6, TI OMAP2430 (ARM), about 40 MB free RAM |
| Screen | 800x480 resistive touch, 16-bit colour (RGB565). Windows reports 1600x480; the panel shows the left 800 |
| Disks | `\DiskA` stock software, `\DiskA2` map data (unreliable, don't write), `\DiskA3` persistent (about 50 MB free), `\DiskB` USB stick |
| Start-up | Every `.exe` in `\DiskA3\boot` runs at boot. Never park backup `.exe` files there |
| Registry | In memory, rebuilt every boot: re-apply keys from a start-up program |
| USB | One host port, about 500 mA. Host driver `musbhcd.dll` has a short-packet bug on bulk IN (see guides/02) |
| Wi-Fi | RTL8192CU (`0BDA:8178`), Realtek CE6 ARM driver, NDISUIO for scan/join |
| Stock windows | Stock screens are windows of class `DMCONTAINER` with titles like `IDC_SHOT_HMIRADIO`, `IDC_SHOT_HMIREARVIEW` (rear camera) |

Other units differ. Check with the person's own unit copy before assuming any of this.

## How to build and test
- Build: `python3 tools/mkpe.py OUT.EXE src.c Func1 Func2 ...` (clang + lld, no CE SDK). Functions are called through `IAT[]` in the order listed. Example: `apps/player-tile-switch/artsw.c`.
- No C runtime: write your own `memset`/`memcpy`, use wide strings (`u"..."`), `-fshort-wchar`.
- Send / run / screenshot over Wi-Fi: `tools/hgcar.py` (needs `HG_HOST`, `HG_KEY`).
- Every program writes a log next to itself in the persistent folder.
- Check file size or checksum after every transfer.
- Test on the computer first when possible (render previews, run encoders), then one car test.

## Repo map
- `guides/` step-by-step guides, in order (00 safety first)
- `prompts/` ready-to-paste prompts for each guide
- `apps/` programs that run on the car
- `tools/` build and transfer tools
- `docs/images/` screenshots
