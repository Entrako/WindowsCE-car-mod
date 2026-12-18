# 04. Home screen

> **In plain words:** a program that draws your own design full-screen, with live values (clock, temperature, music) on top, and covers the stock screens when they come up.
>
> **You do:** make the design (an image AI is fine), test taps in the car. **Your AI does:** cuts the design into layers, writes the program and its layout file.
> **Prompts for this guide:** [prompts/04-home-screen.md](../prompts/04-home-screen.md)

![Before and after](../docs/images/home-before-after.png)

## How it works
1. **Design first.** Make an 800x480 picture (or your screen's size) of the home screen with an image AI. Then make a clean version with all the changing values removed (clock digits, temperature, song name). That clean picture becomes the background.
2. **Live values on top.** The program draws the clock, date, temperature and so on at positions set in a text layout file. Change positions without rebuilding the program. See [`apps/home/home.ini.example`](../apps/home/home.ini.example).
3. **Touch zones.** Rectangles in the same layout file say what each tap does (open map, music play/next, open the player).
4. **Covering stock screens.** The program watches which stock screen is in front (by window title, for example the radio screen) and shows itself over it. Pressing the car's own buttons then lands on your screen.
5. **Start with the car.** Put the program in your start-up folder ([guide 01](01-get-into-windows-ce.md), Step 4).

## Getting data from the car
- **Outside temperature:** on the HG it lives inside the stock climate library's memory and is read from there. Read-only, nothing is changed.
- **Weather:** from Open-Meteo over Wi-Fi (free, no key).
- **Music state:** read from the stock Bluetooth program; play/next/previous are sent to it as commands.

## Design tips for an old screen
- Big touch targets (about 70 px). Old resistive screens need a firm press.
- 16-bit colour: smooth gradients can band. Test on the real screen.
- Keep a way to switch your screen off (on the HG: hold the clock 4 s).

## Done when
- [ ] Your design shows at start-up with live values
- [ ] Taps do what they should
- [ ] The rear camera still shows when reversing

Next: [05. Music player](05-music-player.md)
