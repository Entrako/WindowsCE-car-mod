# 00. Safety and undo (read this first)

> **In plain words:** almost everything in this project can be undone by restarting the car. Read this page once so you know your way back before you change anything.

## Why this is fairly safe
- Nothing here replaces Hyundai's software. The new programs run **on top of** it from a folder that survives restarts.
- Anything you put in `\Windows` or the registry disappears at the next restart. That sounds annoying, but it's also your safety net.
- The Wi-Fi fix changes the USB driver **in memory only**. A restart brings back the original.

## Your three ways back

| If this happens | Do this |
|---|---|
| A program froze the screen | Press the **reset pinhole** on the head unit (or switch the car fully off and wait until the screen goes dark). Nothing in memory survives that. |
| A program you added starts at boot and misbehaves | Delete it from the start-up folder (`\DiskA3\boot` on this car), from Windows CE mode or over Wi-Fi. |
| The car software itself is broken | Use the **recovery stick**: a USB stick with the last good official update, installed through the 3-button combo. Make this stick **before** you start. |

## Rules
1. **Make a backup before every change.** Copy the original file next to itself with `.bak` at the end.
2. **Take the USB stick out before the 3-button combo** if it has update files on it. Otherwise the combo starts a flash instead of Windows.
3. **Never leave `install.exe` or `install.nfo` on a stick** you plug into the car. The car treats them as an update.
4. **Copy, never Cut**, and don't move or delete anything in `\Windows`.
5. **Test storage before trusting it.** On this car one internal disk (`\DiskA2`) gave back different data than was written.
6. **Nothing may cover the rear camera.** Programs must step aside when the car is in reverse.
7. **Never work on the screen while driving.** Test parked, engine running so the battery doesn't drain.
8. **One change at a time.** If two things change and it breaks, you won't know which one did it.

## Before you start, have ready
- [ ] A recovery stick with your unit's official update
- [ ] A copy of the internal disks on your computer (see [guide 01](01-get-into-windows-ce.md))
- [ ] A USB mouse
- [ ] A paperclip for the reset pinhole

Next: [01. Get into Windows CE](01-get-into-windows-ce.md)
