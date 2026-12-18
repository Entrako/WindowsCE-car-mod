# Build tools

`mkpe.py` builds a Windows CE 6 ARM program (`.EXE`) from a single C file, with no Windows CE SDK. It uses clang + ld.lld and writes the PE file by hand.

```
python3 mkpe.py OUT.EXE source.c CreateFileW ReadFile ...   # list the COREDLL.dll functions the program calls
```

Each program calls Windows functions through an `IAT[]` table, in the same order as the names given on the command line (see `apps/player-tile-switch/artsw.c`).
