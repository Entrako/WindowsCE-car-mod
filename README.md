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

Below is first what happened on this car, then a step-by-step guide for anyone with a Windows CE screen and a USB Wi-Fi adapter.

### What happened on this car (short version)

1. The adapter, sold as "USB Ethernet", turned out to be a **Realtek RTL8192CU** Wi-Fi chip (USB ID `0BDA:8178`).
2. Realtek had made a **Windows CE 6 ARM driver** for it (`RTLWFAG.DLL`, an NDIS miniport), found in an archived driver package.
3. The driver loaded, but nothing was received and the screen froze. The cause was a **bug in the car's own USB host driver**: incoming transfers only finished when the buffer filled to the exact byte, so the first shorter packet left the pipe waiting forever. USB sticks never trigger it; network adapters trigger it on the first packet.
4. A patched copy of the Realtek driver fixes that bug **in memory** when our Wi-Fi program (**WIFILINK**) asks it to, and undoes it on exit. Nothing on the car's flash changed. With that (v2.4) the car saw nearby networks on every scan.
5. WIFILINK then joins a network, runs screen sharing (VNC) and a small "file door" for sending files and running programs. Later **CARLINK** made the car dial out to a cloud relay so it can be reached from anywhere.

### Step-by-step guide

#### Step 0. What you need
- A head unit running Windows CE (this guide assumes CE 6 on ARM, the common case for 2008-2015 units)
- A USB host port on the unit
- A USB Wi-Fi adapter whose chip has a Windows CE driver (see Step 3)
- A USB stick, a USB mouse, and a computer to work on
- A Wi-Fi network for the car: a phone hotspot or a small mobile router (MiFi) that stays in the car

#### Step 1. Get to the Windows CE desktop
Most units hide Windows behind the car software. Ways in, from most to least common:
- **A hidden button combo.** On this car, holding 3 buttons (including MAP) through a restart opens the Windows CE desktop. Owners' forums for your car are the best place to find yours.
- **An auto-run file on a USB stick.** Some units run a program with a set name from the stick at start-up. Be careful: the same mechanism is used for official updates.

Once in, plug in a USB mouse. Take the stick **out** before using the combo if it holds update files, or the unit may start flashing instead.

#### Step 2. Learn your unit before changing anything
Copy every internal disk to the stick (Copy, never Cut) and study it on a computer. Find:
- **The CPU.** File names in `\Windows` usually give it away (on this car `omap2430_*.dll` = TI OMAP2430). You need the CPU family to pick a driver: almost all of these units are ARM, so you want an **ARMV4I** build.
- **The Windows CE version.** Shown in the Control Panel's System page, or in the image files. A CE 6 unit needs a CE 6 driver (CE 5 drivers often work but are not guaranteed).
- **That networking is built in.** Look for `ndis.dll`, `tcpstk.dll`, `ws2.dll` in `\Windows`. If they're there, you only need the hardware driver. A `ceconfig.h` file, if present, lists every feature built into the image.
- **What survives a restart.** On many units `\Windows` and the registry are rebuilt at every boot. Find the internal folder that keeps files (here `\DiskA3`).
- **How to start your own program at boot.** You need a program on persistent storage that runs at start-up. On this car, the start-up helper runs every `.exe` in one folder on `\DiskA3`.

#### Step 3. Identify the adapter's chip
The name on the box often says nothing about the chip inside. You need the **USB vendor and product ID (VID:PID)**:
- Easiest: plug the adapter into a computer. On a Mac: System Information > USB. On Linux: `lsusb`. On Windows: Device Manager > the device > Details > Hardware Ids.
- On the car itself: a tiny probe driver that registers for "any USB device" and logs what it sees. That is how this project found `0BDA:8178` (Realtek RTL8192CU).

Then search for a Windows CE driver for that chip. Realtek published CE drivers for several of its USB Wi-Fi chips in that era, which is why the RTL8192CU family is a good bet. If you're buying an adapter for this, pick one whose chip you have already found a CE driver for.

#### Step 4. Get and check the driver
- The driver should be a DLL built for **Windows CE, ARM**. You can check it on a computer: in the PE header the machine type is `0x01C0` or `0x01C2` (ARM / ARM Thumb). An x86 or desktop Windows driver will not load.
- Driver packages usually include a `.reg` file with the registry settings. Keep it: you need it in Step 5.
- Inspect it before putting it on the car. A bad driver can freeze the unit (the reset pinhole or a full power cycle gets you back).

#### Step 5. Install the driver
Windows CE loads a USB driver when it finds a registry key under `HKLM\Drivers\USB\LoadClients` that matches the device. The key is named after the vendor and product ID **in decimal**. For `0BDA:8178` that is `3034_33144`. These are the keys our Wi-Fi program writes on this car:

```
HKLM\Drivers\USB\LoadClients\3034_33144\Default\Default\RTL8192CU
    DLL = <the driver DLL>
HKLM\Drivers\USB\ClientDrivers\RTL8192CU          (USB client driver settings)
HKLM\Comm\RTL8192CU                                  (the NDIS miniport: DisplayName, Group, ImagePath, Linkage\Route)
HKLM\Comm\RTL8192CU1\Parms                          (the adapter instance: BusType, ...)
HKLM\Comm\RTL8192CU1\Parms\TcpIp                   (EnableDHCP = 1, or a fixed IpAddress / Subnetmask / DefaultGateway)
HKLM\Comm\Tcpip\Linkage   Bind  += RTL8192CU1       (tells TCP/IP to use the adapter)
```

The values come from the `.reg` file in the driver package. Check yours against it.

Then:
1. Copy the DLL to persistent storage, and to `\Windows` (or reference it by full path) so the system can find it.
2. Write the registry keys.
3. Plug in the adapter **directly** into the port (no hub at first).

If your unit rebuilds the registry at every boot (most do), your start-up program has to write these keys and copy the DLL **every time the car starts**, before the adapter is used. On this car WIFILINK does that.

#### Step 6. Check that it works
Signs that the driver loaded: the adapter's LED comes on, and a network adapter appears to Windows (a test program can list adapters with `GetAdaptersInfo` and show the adapter's MAC address).

Then try a scan. If you see nearby networks, skip to Step 8.

#### Step 7. If it loads but receives nothing, or the screen freezes
This is what happened here. Typical signs:
- The adapter is found and its MAC address is read, but the scan list stays empty and the receive counter stays at 0.
- The screen freezes hard shortly after the driver starts.

If that matches, the unit's USB host controller driver may have the same **short-packet bug**. A USB stick never sends a bulk-IN packet smaller than the buffer, so the bug never shows in normal use, but network adapters do it all the time.

How it was solved here:
1. Disassemble the unit's USB host controller driver (here `musbhcd.dll`, for the Mentor MUSB controller) and find where bulk-IN transfers are marked as complete.
2. Confirm it only completes when the byte count equals the buffer size, and ignores a short packet.
3. Put the fix in a **patched copy of the Wi-Fi driver**. A driver runs inside the system, so it can reach the host controller driver's code in memory. When the Wi-Fi program asks it to (a private driver request), it changes those few instructions so a short packet also completes the transfer.
4. Undo it again when the Wi-Fi program exits, or from the driver's unplug handler if the adapter is pulled out. The Wi-Fi program logs whether the fix is on, off or was left on by an earlier run.

The exact bytes and addresses are specific to each unit's driver build, so this is a method, not a copy-paste fix. Patching in memory instead of on flash means a restart always brings the stock driver back, which keeps the risk low.

#### Step 8. Join a network
These units usually have no Wi-Fi settings screen, so your program has to do it:
- Talk to the driver through **NDISUIO** (the NDIS user-mode I/O driver built into CE): request a scan, read the list of networks, and set the SSID to join. Our program also reads back the current SSID and BSSID to confirm the join.
- Start simple: an **open network** made just for the car (most phone hotspots and MiFi routers can create a guest network). This rules out password problems while testing.
- Once that works, move to a normal WPA2 network.
- Use **2.4 GHz**. Many adapters of that era don't do 5 GHz.
- The built-in TCP/IP stack gets an address by DHCP once the link is up. Test with a ping or a small HTTP request.

#### Step 9. Start it with the car
Put your Wi-Fi program in the folder your unit runs at start-up. On this car the Wi-Fi joins about 3 seconds after the adapter is ready, and the remote link is online about 30 seconds after the car starts.

#### Step 10. Make it useful
On this car, once the network was up:
- **Screen sharing (VNC):** the car screen appears on the laptop (on a Mac: Finder > Go > Connect to Server, `vnc://<car address>`), and you can click on it. Protect it with a password.
- **A file door:** a small service on the car (port 8080, protected by a key) that can send a file, fetch a file, list a folder, start and stop a program, take a screenshot and tap the screen. [`tools/hgcar.py`](tools/hgcar.py) is the computer side. This replaces the USB stick.
- **A cloud relay:** the car connects out to a small relay on the internet, so it can be reached from anywhere without opening ports on the network.

### Wi-Fi adapter or an Android phone on a cable?

This car was later also connected to the internet a second way: an Android phone plugged into the USB port, sharing its connection over the cable through our own small USB driver. Both ways ended up passing full car-restart tests. Here is how they compare:

| | USB Wi-Fi adapter | Android phone on the USB cable |
|---|---|---|
| What you need | An adapter whose chip has a Windows CE driver for your CPU | Any Android phone with USB debugging on, plus a custom driver on the car and a small app on the phone |
| Hardest part | Finding a driver for that exact chip, CPU and CE version | Writing the car-side USB driver (this one took many versions) |
| What you get | A real network: every program on the car can use it as is | Only the connections the driver forwards; anything else needs extra work |
| Time to online after start | About 30 s | About 75 s |
| Moving parts | Adapter + hotspot | Phone, phone app, USB debugging permission, forwarder |
| Power | Adapter draws from the car's port (about 500 mA) | Phone has its own battery and charges from the car |
| Carries over to other units | Only if your unit's CPU/CE version has a driver for an adapter you can buy | Better: it uses the standard CE USB stack, not a chip driver |
| Bugs we hit | Car's USB host froze on short incoming packets | Car's USB host froze on large outgoing writes |

**Which to pick:** start with the **Wi-Fi adapter** if you can find a supported chip (the RTL8192CU family worked here). It is fewer pieces, comes online faster, and gives the whole car a normal network. Go with the **Android phone** when no adapter driver exists for your unit, or when you want a phone living in the car anyway.

### Troubleshooting

| Symptom | Likely cause | What to do |
|---|---|---|
| Nothing happens when plugged in | No registry key, wrong VID:PID, or the DLL isn't found | Check the decimal key name and the DLL path |
| Driver fails to load | Wrong CPU or CE version | Get an ARMV4I build for your CE version |
| MAC read, but 0 networks and 0 received | USB host short-packet bug (Step 7), or not enough power | Try the in-memory fix; plug straight into the port |
| Works on the port, not behind a hub | The port gives about 500 mA for everything | Use a powered hub or no hub |
| Car's media screen jumps up when the adapter connects | The stock media app reacts to every USB device | A small guard program can catch those events (here USBGUARD) |
| Port stops working until the next restart | Repeated USB resets from software | Don't force resets in a loop |
| Everything is gone after a restart | Registry and `\Windows` are rebuilt at boot | Re-apply the driver and keys from your start-up program |

## What runs on the car

| Program | What it does |
|---|---|
| `WIFILINK.EXE` | Loads the Wi-Fi driver, patches the USB bug in RAM, joins the network, screen sharing + file door |
| `CARLINK.EXE` | Connects the car to a cloud relay so it can be reached remotely |
| `USBGUARD.EXE` | Keeps the stock media app from fighting the adapter |
| `HOME.EXE` | The custom home screen ([layout](apps/home)) |
| `PLAYER.EXE` | Full-screen music player ([source](apps/player)) |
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
