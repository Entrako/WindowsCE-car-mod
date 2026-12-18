# Windows CE car mod

A modern, custom user interface for an old factory car head unit, running on top of its stock Windows CE 6 system. No screen swap, no Android box, and the car's own features (AC display, car notifications, rear camera) keep working.

Built on a 2011 Hyundai HG (Grandeur / Azera), but the approach works for any head unit that runs Windows CE.

![Stock screen vs. the new home screen](docs/images/home-before-after.png)

Built by someone who had never touched a head unit and can't write a single line of code, working together with Claude.

## The story

My car is a 2011 Hyundai HG (aka Azera). I love it, but the screen felt stuck in 2011: a dated UI, a Korean voice assistant and a Korean map I couldn't use.

Everyone said the only way forward was to rip out the screen for a cheap Chinese Android unit. That means losing the AC display and every car notification, and honestly, those units look ugly. So I decided to work with the screen I already had.

After some searching I found a 3-button combo that boots into the Windows CE system behind Hyundai's UI. I copied the files, gave them to Claude on my Mac with a USB stick, and was able to swap the stock UI images for my own custom ones.

Moving files between the car and my laptop on a USB stick was painful, and I wanted Claude to be able to do the work without me in the loop. I plugged a Wi-Fi adapter I had into the head unit's port, and with a small app from Claude we found it was detected and only needed its driver. I downloaded the driver, and the screen saw the internet for the first time.

That changed everything: Claude could now see the screen and send and receive files in real time. So the plan changed too, to build a new, modern UI app that runs on top of the stock screen with my own customization and features.

## What's in it

### Home screen
- ChatGPT created the visual design of the home screen; Claude turned it into separate elements and built a Windows CE app (`HOME.EXE`) with real, clickable buttons.
- Two templates (brown and blue), switchable on the car.
- Live clock, date, outside temperature read from the car's climate system, and weather from Open-Meteo.

### Music player
- A full-screen player page (`PLAYER.EXE`), also designed by ChatGPT and built by Claude.
- Looping video backgrounds (night drive, windmills, city) under a glass top bar and dock.
- Tap the music tile on the home screen to switch its picture (`apps/player-tile-switch`).

![Music player](docs/images/music-player.png)

### The turning 3D car
The hardest part. The head unit has no usable GPU, so a real 3D model was out.
- I uploaded photos of my car to Veo 3 (image to video) and generated 360° turntable clips.
- Claude cut frames from the video by real viewing angle, removed the background, steadied and relit them, and packed them into a spin file that the home screen flips through.
- The result: my actual car turning on the home screen, and you can spin it with your finger.

![3D car lighting, before and after](docs/images/3d-car-lighting.jpg)

### Libyan map
- Replaced the Korean map with a map of Libya from OpenStreetMap: a 129 MB map uploaded to the car together with its app.
- By reverse engineering the hardware button activity, the car's MAP button now opens our map instead of the Korean one.

## How the car is reached
- Hidden service mode: hold the 3-button combo (it includes the MAP button) through a restart.
- A Wi-Fi adapter in the head unit's USB port, with its driver installed, gives the unit internet and lets Claude read the screen and move files live.

## Repo layout
| Folder | What's there |
|---|---|
| `docs/images` | Screenshots from the car |
| `apps/` | Source of the apps that run on the head unit |
| `tools/` | Build tools (make Windows CE programs without the Windows CE SDK) |

More apps and assets (home screen, music player, 3D car files, map setup) are being added.

## Hardware
| Part | Detail |
|---|---|
| Car | 2011 Hyundai HG (Grandeur / Azera) |
| Head unit | Mobis, Windows CE 6, ARM (TI OMAP2430), 800x480 touch screen |

## The point

I have no idea how head units work and can't write code, and I was still able to do this. Imagine what a skilled person could do with the same help.

## Disclaimer
This modifies a car's head unit. Do it at your own risk, keep backups of every file you replace, and never touch the screen while driving.
