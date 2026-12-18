# Glossary

| Word | What it means here |
|---|---|
| **Head unit** | The car's built-in screen and the computer behind it |
| **Windows CE** | A small, old version of Windows made for devices like car screens. Most 2005-2015 factory units run it |
| **Stock** | The original factory software, as Hyundai shipped it |
| **Flash / flashing** | Rewriting the car's built-in software. Risky; this project avoids it |
| **Recovery stick** | A USB stick with the official update, to put the car back to factory software |
| **Persistent folder** | A folder whose files survive a restart (`\DiskA3` on the HG) |
| **Registry** | Windows' settings database. On these units it resets at every restart |
| **Driver** | A small program that lets Windows use a piece of hardware, like a Wi-Fi stick |
| **VID:PID** | A USB device's ID: vendor ID and product ID, like `0BDA:8178`. Tells you which chip is inside |
| **ARM / ARMV4I** | The kind of processor in these units. Programs and drivers must be built for it |
| **NDIS / NDISUIO** | The parts of Windows CE that handle network adapters, and let a program scan and join Wi-Fi |
| **Short-packet bug** | A bug in the car's USB driver that froze Wi-Fi. Fixed in memory, see guide 02 |
| **In-memory patch** | Changing a program while it runs, without changing the file. A restart undoes it |
| **VNC** | Screen sharing: see and click the car screen from your computer |
| **File door** | Our small service on the car for sending files and running programs over Wi-Fi |
| **`.EXE`** | A program file the car can run |
| **RGB565** | The car screen's 16-bit colour format |
| **OpenStreetMap (OSM)** | A free world map that anyone can use and download |
| **Vibe coding** | Building software by describing what you want to an AI, without writing the code yourself |
