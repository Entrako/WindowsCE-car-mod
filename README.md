# Windows CE car mod

A modern custom interface for a factory car head unit, built **on top of** the stock Windows CE 6 system instead of replacing it. The car keeps everything it had (AC display, car warnings, rear camera, steering-wheel keys, radio), and gains a new home screen, a music player, a turning 3D model of the car and an offline map.

The reference car is a 2011 Hyundai HG (Grandeur / Azera), but most of what's here applies to any head unit of that era that runs Windows CE.

![Stock screen vs. the new home screen](docs/images/home-before-after.png)

## Contents
1. [Why not just buy an Android screen?](#why-not-just-buy-an-android-screen)
2. [Getting into Windows CE](#getting-into-windows-ce)
3. [Wi-Fi: how the head unit got online](#wi-fi-how-the-head-unit-got-online)
4. [What runs on the car](#what-runs-on-the-car)
5. [Home screen](#home-screen)
6. [Music player](#music-player)
7. [The turning 3D car](#the-turning-3d-car)
8. [Offline map and the MAP button](#offline-map-and-the-map-button)
9. [Building programs for the car](#building-programs-for-the-car)
10. [Rules learned the hard way](#rules-learned-the-hard-way)

## Why not just buy an Android screen?

The usual advice for an old head unit is to pull it out and fit a generic Android screen. On cars like this one that costs you the climate display, the car's own warnings and a factory look that fits the dash. The stock unit is a capable little Windows CE computer, so this project keeps it and adds a new layer of software on top.

| Part | Detail |
|---|---|
| Car | 2011 Hyundai HG (Grandeur / Azera) |
| Head unit | Mobis, Windows CE 6, ARM (TI OMAP2430), 800x480 resistive touch screen |
| Storage | `\DiskA` car software, `\DiskA3` internal flash that survives restarts (about 50 MB free), `\DiskB` USB stick |
| Ports | One USB-A port (host), iPod, AUX |

## Getting into Windows CE

Holding a 3-button combo (it includes the MAP button) through a restart drops the unit out of Hyundai's software into a normal Windows CE desktop. A USB mouse works there. From that desktop you can copy the internal disks to a USB stick, study them on a computer, and copy files back.

Two things matter early:
- Anything you install into `\Windows` or the registry is gone after a restart. Only `\DiskA3` (and the stick) keep files, so everything in this project lives on `\DiskA3`.
- The unit's start-up program runs every `.exe` in a start-up folder on `\DiskA3`. That is how the custom software starts with the car.

## Wi-Fi: how the head unit got online

This is the piece that made everything else possible. Before Wi-Fi, every change meant: build on a laptop, copy to a USB stick, walk to the car, boot into Windows, copy, test, walk back. After Wi-Fi, the AI doing the engineering could see the car screen, tap it, send files, run programs and read logs by itself, in real time.

### 1. Find out what the adapter really is

The car's USB port only ships with drivers for sticks, keyboards and mice. There is no driver for any network hardware, even though the network software itself (NDIS, TCP/IP, Winsock) is built into the system.

The adapter we had was sold as a "USB Ethernet adapter". A small read-only probe program, run from the USB stick, registered itself as a USB driver for "any device" and reported what was plugged in. The answer was a **Realtek RTL8192CU Wi-Fi chip** (USB ID `0BDA:8178`). That was good news twice over: no cable needed, and it proved we could add our own USB drivers from the stick without flashing anything.

### 2. Find a driver

Realtek did make a Windows CE 6 (ARM) driver for the RTL8192CU family. It was found in an archived driver package, downloaded on the laptop, and checked before it went near the car. The driver is an NDIS miniport DLL (`RTLWFAG.DLL`).

### 3. Load it

A Windows CE USB client driver is loaded by a registry key under `HKLM\Drivers\USB\LoadClients`, named after the vendor and product ID in decimal (`0x0BDA` = 3034, `0x8178` = 33144). In the standard Windows CE layout it looks like this:

```
HKLM\Drivers\USB\LoadClients\3034_33144\Default\Default\RTL8192CU
    DLL = RTLWFAG.DLL
```

Because the registry is rebuilt at every boot, our Wi-Fi program (started with the car) adds this key every time, before the adapter is used.

### 4. The freeze, and the real bug

The driver loaded, saw the chip, and then nothing came in. Worse, the screen froze so hard that only the button combo or the reset pinhole brought it back.

The cause was not the Wi-Fi driver. Disassembling the car's own **USB host controller driver** showed a bug in incoming (bulk IN) transfers: a transfer only completed when the buffer was filled to the exact byte. The first "short" packet, smaller than the buffer, left the pipe waiting forever. A USB stick never sends short packets, so the bug never showed in normal use. A Wi-Fi adapter sends one on the very first network packet.

### 5. The fix: patch it in memory

Flashing a modified system driver was too risky. Instead, our Wi-Fi program patches the bug **in RAM** while it runs, so short packets complete normally, and undoes the patch when it exits. Nothing on the car's flash is changed, and a restart always returns to stock. With that fix (WIFILINK v2.4) the car listed nearby networks on every scan.

### 6. Join a network

The stock system has no Wi-Fi settings screen, so WIFILINK also handles scanning and joining. The first network was an open guest network made just for the car; later versions join a normal WPA2 network (a mobile hotspot that lives in the car).

### 7. Make it useful

Once online, WIFILINK added:
- **Screen sharing (VNC):** the car screen shows on a laptop and can be clicked from there.
- **A file door:** a small command service to send files, fetch files, list folders, start and stop programs.

Later, a second program, **CARLINK**, made the car dial out to a small cloud relay. That means an AI session in the cloud can reach the car (screen, files, logs, run) without a laptop in the loop, from anywhere the car has internet.

### 8. Keep it alive

- The stock media app reacts to any USB device being plugged in, which fights the adapter. A small guard program (USBGUARD) catches those events and can re-plug the port if the adapter drops at start-up.
- The car's USB port gives about 500 mA. Behind an unpowered hub the adapter powered up but received nothing, so plug it straight into the port (or use a powered hub).
- Avoid forcing USB resets from software: on this unit a reset loop left the port dead until the next car restart.

### What you need to repeat this
- A head unit running Windows CE with a USB host port
- A USB Wi-Fi adapter whose chip has a Windows CE driver for your CPU (RTL8192CU worked here)
- A way into Windows CE (button combo, or a file the unit auto-runs from a stick)
- A way to start your own program at boot from storage that survives a restart
- On units with the same USB host bug: the in-memory patch described above

## What runs on the car

| Program | What it does |
|---|---|
| `WIFILINK.EXE` | Loads the Wi-Fi driver, patches the USB bug in RAM, joins the network, screen sharing + file door |
| `CARLINK.EXE` | Connects the car to a cloud relay so it can be reached remotely |
| `USBGUARD.EXE` | Keeps the stock media app from fighting the adapter |
| `HOME.EXE` | The custom home screen |
| `PLAYER.EXE` | Full-screen music player |
| `ARTSW.EXE` | Switches the music tile picture on the home screen ([source](apps/player-tile-switch)) |
| Map viewer | Offline map shown by the MAP button |

## Home screen

The home screen is its own Windows CE program that sits over the stock radio and Bluetooth screens. The design was drawn with an image AI, then cut into layers and placed by code, with live values drawn on top.

- Clock and date, outside temperature read from the car's own climate system, weather, and prayer times
- Phone music controls that follow the phone's real play/pause state
- Brown and blue templates, picked by holding the date
- Big touch targets, because the old resistive screen needs a firm press

## Music player

A full-screen player opened from the home screen, with looping video backgrounds (night drive, windmills, city) under a glass top bar and dock. Tapping the music tile on the home screen switches its picture.

![Music player](docs/images/music-player.png)

## The turning 3D car

The unit has no usable GPU, so a real-time 3D model was not an option. Instead the home screen flips through ready-made photos of the car, fast enough to look like a 3D model that you can spin with a finger.

1. Studio-style pictures of the real car (front, rear, sides) were made with an image AI.
2. A video AI turned them into turntable clips. Rule learned: start each clip at the front or rear and end on a side, or the AI turns the wrong way.
3. Frames were picked by real viewing angle (not by time), cut out, steadied, kept at one constant size, relit to match each template, and given a soft shadow and reflection.
4. 288 frames (one every 1.25°) are packed into one RGB565 file. Drawing a frame takes about 13 ms on the car.

![3D car lighting, before and after](docs/images/3d-car-lighting.jpg)

## Offline map and the MAP button

The factory map only covers Korea. It was replaced by an offline map built from OpenStreetMap, with Arabic place and street names drawn into the map images (the unit can't join Arabic letters by itself) and extra street-level zoom for one city.

- Off-the-shelf Windows CE map apps expect a standard GPS feed, but Hyundai's own GPS program owns the GPS chip. The viewer reads the position straight out of that program's memory instead.
- Watching how the stock software reacts to the hardware MAP button made it possible to show our map whenever MAP is pressed, usually within 0.1 to 0.45 s.
- The map is never forced always-on-top, so it can't cover the rear camera when reversing.

## Building programs for the car

[`tools/mkpe.py`](tools) builds a Windows CE ARM `.EXE` from one C file with clang, with no Windows CE SDK. Programs call Windows through a small import table. See [`apps/player-tile-switch`](apps/player-tile-switch) for a full example.

## Rules learned the hard way

- Take the USB stick out before the 3-button combo. With update files on it, the combo starts a flash instead of Windows.
- Never leave `install.exe` or `install.nfo` on the stick; the system treats them as an update.
- Copy, never Cut, and don't touch the `\Windows` folder.
- Test storage before trusting it: on this unit one internal partition returned different data than was written.
- Keep the last good build on a stick so the recovery flash can always put you back.
- Nothing you add may cover the rear camera.

## Disclaimer

This changes a car's head unit. Do it at your own risk, back up every file you replace, and never work on the screen while driving.
