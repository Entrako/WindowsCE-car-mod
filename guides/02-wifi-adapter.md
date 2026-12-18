# 02. Wi-Fi: get the head unit online

> **In plain words:** you plug a USB Wi-Fi stick into the car's USB port, give Windows CE the right driver, and the car joins a hotspot. From then on your AI can see the screen and send files to the car without you walking out with a USB stick. This is the most important step in the whole project.
>
> **Time:** an evening or two if your adapter has a driver; longer if you hit the USB bug in Step 7.
> **You do:** plug things in, press buttons in the car, copy files with the stick until Wi-Fi works.
> **Your AI does:** reads the files, checks the driver, writes the Wi-Fi program.
> **Prompts for this guide:** [prompts/02-wifi-adapter.md](../prompts/02-wifi-adapter.md)


This is the piece that made everything else possible. Before Wi-Fi, every change meant: build on a laptop, copy to a USB stick, walk to the car, boot into Windows, copy, test, walk back. After Wi-Fi, the AI doing the engineering could see the car screen, tap it, send files, run programs and read logs by itself, in real time.

Below is first what happened on this car, then a step-by-step guide for anyone with a Windows CE screen and a USB Wi-Fi adapter.

## What happened on this car (short version)

1. The adapter, sold as "USB Ethernet", turned out to be a **Realtek RTL8192CU** Wi-Fi chip (USB ID `0BDA:8178`).
2. Realtek had made a **Windows CE 6 ARM driver** for it (`RTLWFAG.DLL`, an NDIS miniport), found in an archived driver package.
3. The driver loaded, but nothing was received and the screen froze. The cause was a **bug in the car's own USB host driver**: incoming transfers only finished when the buffer filled to the exact byte, so the first shorter packet left the pipe waiting forever. USB sticks never trigger it; network adapters trigger it on the first packet.
4. A patched copy of the Realtek driver fixes that bug **in memory** when our Wi-Fi program (**WIFILINK**) asks it to, and undoes it on exit. Nothing on the car's flash changed. With that (v2.4) the car saw nearby networks on every scan.
5. WIFILINK then joins a network, runs screen sharing (VNC) and a small "file door" for sending files and running programs. Later **CARLINK** made the car dial out to a cloud relay so it can be reached from anywhere.

## Step-by-step guide

### Step 0. What you need
- A head unit running Windows CE (this guide assumes CE 6 on ARM, the common case for 2008-2015 units)
- A USB host port on the unit
- A USB Wi-Fi adapter. Easiest if its chip already has a Windows CE driver (see Step 3). If not, see [No Windows CE driver?](#no-windows-ce-driver-you-still-have-options)
- A USB stick, a USB mouse, and a computer to work on
- A Wi-Fi network for the car: a phone hotspot or a small mobile router (MiFi) that stays in the car

### Steps 1-2. Get in and learn your unit
Do [01. Get into Windows CE](01-get-into-windows-ce.md) first. By the end of it you know your CPU, your Windows CE version, which folder survives a restart, and how to start a program at boot. You need all four here.

### Step 3. Identify the adapter's chip
The name on the box often says nothing about the chip inside. You need the **USB vendor and product ID (VID:PID)**:
- Easiest: plug the adapter into a computer. On a Mac: System Information > USB. On Linux: `lsusb`. On Windows: Device Manager > the device > Details > Hardware Ids.
- On the car itself: a tiny probe driver that registers for "any USB device" and logs what it sees. That is how this project found `0BDA:8178` (Realtek RTL8192CU).

Then search for a Windows CE driver for that chip. Realtek published CE drivers for several of its USB Wi-Fi chips in that era, which is why the RTL8192CU family is a good bet. If you're buying an adapter for this, one with a known CE driver saves the most time. If your adapter has none, it isn't the end: see [No Windows CE driver?](#no-windows-ce-driver-you-still-have-options)

### Step 4. Get and check the driver
- The driver should be a DLL built for **Windows CE, ARM**. You can check it on a computer: in the PE header the machine type is `0x01C0` or `0x01C2` (ARM / ARM Thumb). An x86 or desktop Windows driver will not load.
- Driver packages usually include a `.reg` file with the registry settings. Keep it: you need it in Step 5.
- Inspect it before putting it on the car. A bad driver can freeze the unit (the reset pinhole or a full power cycle gets you back).

### Step 5. Install the driver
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

### Step 6. Check that it works
Signs that the driver loaded: the adapter's LED comes on, and a network adapter appears to Windows (a test program can list adapters with `GetAdaptersInfo` and show the adapter's MAC address).

Then try a scan. If you see nearby networks, skip to Step 8.

### Step 7. If it loads but receives nothing, or the screen freezes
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

### Step 8. Join a network
These units usually have no Wi-Fi settings screen, so your program has to do it:
- Talk to the driver through **NDISUIO** (the NDIS user-mode I/O driver built into CE): request a scan, read the list of networks, and set the SSID to join. Our program also reads back the current SSID and BSSID to confirm the join.
- Start simple: an **open network** made just for the car (most phone hotspots and MiFi routers can create a guest network). This rules out password problems while testing.
- Once that works, move to a normal WPA2 network.
- Use **2.4 GHz**. Many adapters of that era don't do 5 GHz.
- The built-in TCP/IP stack gets an address by DHCP once the link is up. Test with a ping or a small HTTP request.

### Step 9. Start it with the car
Put your Wi-Fi program in the folder your unit runs at start-up. On this car the Wi-Fi joins about 3 seconds after the adapter is ready, and the remote link is online about 30 seconds after the car starts.

### Step 10. Make it useful
On this car, once the network was up:
- **Screen sharing (VNC):** the car screen appears on the laptop (on a Mac: Finder > Go > Connect to Server, `vnc://<car address>`), and you can click on it. Protect it with a password.
- **A file door:** a small service on the car (port 8080, protected by a key) that can send a file, fetch a file, list a folder, start and stop a program, take a screenshot and tap the screen. [`tools/hgcar.py`](../tools/hgcar.py) is the computer side. This replaces the USB stick.
- **A cloud relay:** the car connects out to a small relay on the internet, so it can be reached from anywhere without opening ports on the network.

## Wi-Fi adapter or an Android phone on a cable?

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

## No Windows CE driver? You still have options

A ready-made driver is the easy path, not the only one. This car went online without any stock driver in two ways, and both started from "there's no driver for this":
- **Android phone on the USB cable.** No Wi-Fi chip driver at all: a small USB driver on the car (written with AI help) talks to the phone, and the phone shares its internet. See the comparison table above.
- **Write or port a driver.** The car's USB stack is standard Windows CE, so a driver can be written for it. The Linux drivers for most USB Wi-Fi chips are open source and can guide your AI. It's more work than a ready driver, but it's the same kind of work this project already did for the phone link.
- **Swap the adapter.** Cheap adapters with older Realtek chips (RTL8192CU / RTL8188CUS family) are still sold and are the quickest fix if you just want it working.

## Troubleshooting

| Symptom | Likely cause | What to do |
|---|---|---|
| Nothing happens when plugged in | No registry key, wrong VID:PID, or the DLL isn't found | Check the decimal key name and the DLL path |
| Driver fails to load | Wrong CPU or CE version | Get an ARMV4I build for your CE version |
| MAC read, but 0 networks and 0 received | USB host short-packet bug (Step 7), or not enough power | Try the in-memory fix; plug straight into the port |
| Works on the port, not behind a hub | The port gives about 500 mA for everything | Use a powered hub or no hub |
| Car's media screen jumps up when the adapter connects | The stock media app reacts to every USB device | A small guard program can catch those events (here USBGUARD) |
| Port stops working until the next restart | Repeated USB resets from software | Don't force resets in a loop |
| Everything is gone after a restart | Registry and `\Windows` are rebuilt at boot | Re-apply the driver and keys from your start-up program |


## Done when
- [ ] The car lists nearby networks
- [ ] The car joins your hotspot and gets an address
- [ ] You can see the car screen from your computer, or send it a file

Next: [03. Build and send programs to the car](03-build-car-programs.md)
