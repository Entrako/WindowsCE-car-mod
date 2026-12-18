# Prompts: get into Windows CE

## Find the way in
```
My car is a [year, make, model, market]. Its factory head unit runs Windows CE. Search owners' forums and tell me known ways to get into its Windows CE desktop (button combos, USB auto-run files, engineering menus). For each: exact steps, how sure you are, and what could go wrong. Don't suggest anything that flashes the unit.
```

## Study the copy of the unit
```
Attached is a full copy of my head unit's internal disks and \Windows folder. Without changing anything, tell me:
1. The CPU and whether it's ARM (look at DLL names in \Windows)
2. The Windows CE version
3. Which networking pieces are built in (ndis.dll, tcpstk.dll, ws2.dll, ndisuio.dll)
4. Which folder is likely to survive a restart, and how I can test that safely
5. How I could start my own program at every boot (StartUp folder, registry Launch keys, a program the car runs from a writable folder)
6. Anything that looks risky to touch
Write the answers into a file called UNIT-NOTES.md so we can keep adding to it.
```

## Test what survives a restart
```
Write the smallest possible test for my unit: a text file I copy to [folder] and a step-by-step check after a full restart. Tell me exactly what to press and what I should see.
```
