# Prompts: Wi-Fi adapter

## Identify the adapter
```
My USB Wi-Fi adapter shows this ID on my computer: [VID:PID, e.g. 0BDA:8178]. Which chip is it? Is there a Windows CE driver for that chip built for ARM (ARMV4I) and Windows CE [version]? Give me download sources, and tell me if a different, easy-to-buy adapter would be a safer choice.
```

## Check the driver before it goes in the car
```
Attached is a Windows CE driver package for my Wi-Fi adapter. Check: is the DLL built for ARM (PE machine type 0x01C0/0x01C2)? Which Windows CE version? What registry keys does it need (look at the .reg / .inf)? Write me the exact LoadClients key for my adapter ID [VID:PID] with the numbers in decimal.
```

## Write the Wi-Fi program
```
Read guides/02-wifi-adapter.md in this repo. Write a Windows CE program for my unit that, at every start:
1. copies the driver DLL into place and writes its registry keys,
2. logs whether the adapter appears and its MAC address,
3. scans with NDISUIO and logs the networks it sees,
4. joins the network [name] and logs the IP address it gets.
Log everything to [persistent folder]\wifi_log.txt. Build it with tools/mkpe.py. Tell me exactly how to run it from the USB stick and what to send back to you.
```

## If it loads but nothing comes in, or the screen freezes
```
My Wi-Fi driver loads and reads the MAC address, but the scan stays empty / the screen freezes. Here is the log: [paste]. Read Step 7 of guides/02-wifi-adapter.md. Help me check whether my unit's USB host driver has the same short-packet bug. Start by finding the USB host controller driver in my \Windows copy. Change nothing on the car until we're sure.
```

## Make it useful
```
Wi-Fi works. Add to the Wi-Fi program: a password-protected screen-sharing (VNC) server, and a small file door on port 8080 with a key, compatible with tools/hgcar.py (put, get, ls, run, ps, kill, shot, tap). Then make it start with the car.
```
