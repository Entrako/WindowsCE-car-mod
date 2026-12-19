# Windows CE car mod

**Give an old factory car screen a modern interface, without replacing it, and without knowing how to code.**

Lots of 2005-2015 cars have a factory screen running Windows CE. The usual advice is to rip it out for a generic Android screen, which loses the climate display, the car's own warnings and the factory look. This project keeps the original screen and adds new software on top of it: a new home screen, a music player, a 3D model of your car and an offline map. Everything stock keeps working.

It was built on a 2011 Hyundai HG (Grandeur / Azera) by someone who doesn't write code, working with an AI assistant. This repo is written so you can do the same: follow the guides, and hand the technical parts to your AI.

![Stock screen vs. the new home screen](docs/images/home-before-after.png)

## Will this work on my car?

You're a good fit if:
- [ ] Your factory screen runs **Windows CE** (search your car + "head unit Windows CE")
- [ ] There's a **known way into the Windows desktop** (a button combo, engineering menu or USB auto-run)
- [ ] The unit has a **USB port**
- [ ] You have a **way to get it online**: easiest with a USB Wi-Fi adapter that has a Windows CE driver, but not required. An Android phone on the USB cable, or a driver your AI writes, can work too (see [guide 02](guides/02-wifi-adapter.md))
- [ ] You're OK spending evenings in a parked car

If you tick the first two, you can start. The rest you'll find out along the way.

## Start here

1. **Read [00. Safety and undo](guides/00-safety-and-undo.md)** and make a recovery stick.
2. **Open this repo with your AI.** An AI coding tool (Claude Code, Cursor, Codex...) reads [`AGENTS.md`](AGENTS.md) by itself. In a plain chat, paste the intro from [`prompts/`](prompts/README.md).
3. **Follow the guides in order.** Each one says what you do, what your AI does, and how you know it worked. Each has ready-to-paste prompts.

| # | Guide | What you get |
|---|---|---|
| 00 | [Safety and undo](guides/00-safety-and-undo.md) | Your way back if anything goes wrong |
| 01 | [Get into Windows CE](guides/01-get-into-windows-ce.md) | The Windows desktop, and a full copy of your unit to study |
| 02 | [Wi-Fi](guides/02-wifi-adapter.md) | **The key step.** The car goes online and your AI can work on it directly |
| 03 | [Build and send programs](guides/03-build-car-programs.md) | Your AI's programs running on the car |
| 04 | [Home screen](guides/04-home-screen.md) | Your own design as the main screen |
| 05 | [Music player](guides/05-music-player.md) | Full-screen player with video backgrounds |
| 06 | [The turning 3D car](guides/06-3d-car.md) | Your real car, spinning under your finger |
| 07 | [Offline map](guides/07-map.md) | A map of your country on the MAP button |

Stuck on a word? See the [glossary](GLOSSARY.md). Something broke? [This prompt](prompts/99-something-broke.md).

## Why Wi-Fi matters most

Without Wi-Fi, every change is: build on your laptop, copy to a USB stick, walk to the car, boot into Windows, copy, test, walk back. With a USB Wi-Fi adapter in the car's port, your AI can see the car screen, tap it, send programs and read logs by itself while you stay inside. On this car that took finding the right driver and fixing a bug in the car's own USB driver. [Guide 02](guides/02-wifi-adapter.md) has every step.

## What's in the repo

| Folder | What's there |
|---|---|
| [`guides/`](guides) | Step-by-step guides, in order |
| [`prompts/`](prompts) | Prompts to paste into your AI for each guide |
| [`apps/`](apps) | Programs that run on the car: [music player](apps/player), [home screen layout](apps/home), [tile switch](apps/player-tile-switch) |
| [`tools/`](tools) | Build programs for the car without the Windows CE SDK, and send them over Wi-Fi |
| [`AGENTS.md`](AGENTS.md) | Rules and facts your AI reads automatically |

![Music player](docs/images/music-player.png)

## The reference car

| | |
|---|---|
| Car | 2011 Hyundai HG (Grandeur / Azera) |
| Head unit | Mobis, Windows CE 6, TI OMAP2430 (ARM), 800x480 touch screen |
| Wi-Fi adapter | Realtek RTL8192CU |

## Other units

| Unit | Status |
|---|---|
| [Toyota 86 GTS (Australia, 2017), Fujitsu Ten G-AVN11](units/toyota-86-au-fujitsu-ten-gavn11.md) | Research only. Windows CE 5 on SH-4, no known way in yet |

## Disclaimer

This changes your car's head unit. You do it at your own risk. Keep backups, test while parked, and never work on the screen while driving.
