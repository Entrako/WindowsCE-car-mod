# Home screen (HOME.EXE)

The custom home screen. It runs on top of the stock software and covers the stock radio / Bluetooth screens whenever they come up, so pressing the car's own buttons lands on it.

![Home screen](../../docs/images/home-before-after.png)

What it shows: clock and date, outside temperature from the car's own sensor, weather, prayer and iqama times, phone music controls, and the turning 3D car. Two templates (brown and blue) can be picked on the car.

## Layout file
Everything on the screen is placed by a plain text file, so the design can change without rebuilding the program. [`home.ini.example`](home.ini.example) is an early version of it:
- `name = x, y, align, font, colour` places each live value
- `tapN = left, top, right, bottom, action` defines touch zones (`nav`, `phone`, `music_play`, ...)
- `over = ...` lists the stock screens the home screen covers
- clock offset, prayer-time method and the weather service are set here too

## Source
The home screen's source code was lost with an old work session, so it isn't in this repo yet. The layout format above, the player and the tools show how it is put together.
