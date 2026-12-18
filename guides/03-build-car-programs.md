# 03. Build and send programs to the car

> **In plain words:** your AI writes small programs in C. A script on your computer turns them into `.EXE` files the car can run, and a second script sends them to the car over Wi-Fi.
>
> **You do:** install two free tools on your computer (once). **Your AI does:** everything else.
> **Prompts for this guide:** [prompts/03-build-car-programs.md](../prompts/03-build-car-programs.md)

## What you install (once)
- **Python 3**
- **clang and lld** (the LLVM compiler). On a Mac: `brew install llvm`. On Linux: `sudo apt install clang lld llvm`.

No Windows CE SDK or Visual Studio needed.

## Build a program
[`tools/mkpe.py`](../tools/mkpe.py) turns one C file into a Windows CE ARM program:

```
python3 tools/mkpe.py HELLO.EXE hello.c MessageBoxW
```

After the file names you list the Windows functions the program uses. The program calls them through a table in the same order. [`apps/player-tile-switch/artsw.c`](../apps/player-tile-switch/artsw.c) is a small complete example. Your AI will understand the pattern from it.

## Send it to the car
Once the car is on Wi-Fi with the file door running ([guide 02](02-wifi-adapter.md)), use [`tools/hgcar.py`](../tools/hgcar.py):

```
export HG_HOST=<car's address>  HG_KEY=<file door key>
python3 tools/hgcar.py put HELLO.EXE /DiskA3/dev/
python3 tools/hgcar.py run '\DiskA3\dev\HELLO.EXE'
python3 tools/hgcar.py shot car.png      # screenshot, so your AI can see the result
```

Before Wi-Fi works, use a USB stick: copy the `.EXE` to the stick, boot into Windows CE, and run it from Explorer.

## Good habits for your AI
- Test on the computer first where possible, then on the car.
- One test per trip to the car, with a clear pass/fail.
- Every program writes a log file next to itself, so you can read what happened afterwards.
- After sending a file, check its size or checksum on the car.

## Done when
- [ ] A test program you built shows up on the car screen

Next: [04. Home screen](04-home-screen.md)
