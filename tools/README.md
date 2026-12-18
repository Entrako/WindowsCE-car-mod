# Build tools

`mkpe.py` builds a Windows CE 6 ARM program (`.EXE`) from a single C file, with no Windows CE SDK. It uses clang + ld.lld and writes the PE file by hand.

```
python3 mkpe.py OUT.EXE source.c CreateFileW ReadFile ...   # list the COREDLL.dll functions the program calls
```

Each program calls Windows functions through an `IAT[]` table, in the same order as the names given on the command line (see `apps/player-tile-switch/artsw.c`).

## hgcar.py

Talks to the car's file door over Wi-Fi from a computer on the same network. Set `HG_HOST` (the car's address) and `HG_KEY` (the door's key) first.

```
python3 hgcar.py ls /DiskA3/home
python3 hgcar.py put PLAYER.EXE /DiskA3/home/
python3 hgcar.py run '\DiskA3\home\PLAYER.EXE'
python3 hgcar.py shot car.png
```
