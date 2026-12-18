# 01. Get into Windows CE

> **In plain words:** behind Hyundai's screens there's a normal (old) Windows computer. This guide gets you to its desktop, copies everything off it, and has your AI study it.
>
> **Time:** an evening. **You do:** button combos, copying with a USB stick. **Your AI does:** reads the copied files and tells you what your unit is.
> **Prompts for this guide:** [prompts/01-get-into-windows-ce.md](../prompts/01-get-into-windows-ce.md)

## Step 1. Find your way in
Most units hide Windows behind the car software. Common ways in:
- **A hidden button combo.** On the 2011 Hyundai HG, hold 3 buttons (including MAP) **through a restart**, and keep holding until Windows appears. Pressing too briefly just boots normally. Search your car's owners' forums for "Windows CE mode", "engineering mode" or "desktop".
- **An auto-run file on a USB stick.** Some units run a program with a fixed name from the stick at start-up. This is how official updates work, so be careful with it.

Take the stick out first if it has update files on it ([safety rules](00-safety-and-undo.md)).

## Step 2. Look around
Plug a USB mouse into the car. You should see a Windows desktop and an Explorer window. Note:
- The disk names (`\DiskA`, `\DiskA2`, `\DiskA3`, `\DiskB` = your USB stick on this car)
- Whether there's an on-screen keyboard (often hidden)

## Step 3. Copy everything to a stick
Copy (never Cut) every internal disk and the `\Windows` folder onto a USB stick with plenty of space. Then copy that to your computer. This copy is your map of the unit. Give it to your AI.

## Step 4. Let your AI answer four questions
Use the prompts file. You need to know:
1. **The CPU.** File names in `\Windows` give it away (here `omap2430_*.dll` = TI OMAP2430, ARM).
2. **The Windows CE version** (here CE 6).
3. **Which folder survives a restart.** Here `\DiskA3`. `\Windows` and the registry are rebuilt at every boot.
4. **How to start your own program at boot.** Here, a start-up helper runs every `.exe` in `\DiskA3\boot`. On your unit it might be a `StartUp` folder, a registry `Launch` key, or a program the car already runs from a writable folder.

## What we found on the HG (for comparison)
- 800x480 touch screen, Windows CE 6, TI OMAP2430 (ARM), about 40 MB free memory
- All the stock UI is plain bitmap pictures inside pack files, with no signature check
- Networking software (NDIS, TCP/IP) is built in, but no driver for any network hardware
- The registry lives in memory and is rebuilt at every boot

## Done when
- [ ] You can reach the Windows CE desktop on purpose
- [ ] You have a full copy of the internal disks on your computer
- [ ] You know your CPU, CE version, persistent folder and start-up method

Next: [02. Wi-Fi](02-wifi-adapter.md)
