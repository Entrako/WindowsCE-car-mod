# 07. Offline map and the MAP button

> **In plain words:** replace a map you can't use with an offline map of your own country from OpenStreetMap, and make the car's MAP button open it.
>
> **Prompts for this guide:** [prompts/07-map.md](../prompts/07-map.md)

## How it was done on the HG
1. **Map data:** the whole of Libya from OpenStreetMap, pre-drawn into map pictures (tiles) on the computer, with extra street-level zoom for one city. About 86-130 MB. Place and street names are drawn into the pictures, because the car can't join Arabic letters by itself.
2. **Your position:** off-the-shelf Windows CE map apps expect a normal GPS feed, but on this car Hyundai's own GPS program owns the GPS chip. The map viewer reads the position out of that program's memory instead.
3. **The MAP button:** the viewer watches for the stock navigation screen coming to the front (that's what pressing MAP does) and shows itself over it, usually within 0.1 to 0.45 s.
4. **Storage:** keep the map on storage you have tested. On the HG, `\DiskA2` returned wrong data, so everything lives on `\DiskA3`.

## Rules
- Never make the map "always on top". It would cover the rear camera when reversing.
- Dark and light colours both need testing on the real screen; light maps look washed out on old panels.

## Done when
- [ ] Pressing MAP shows your map with your position
- [ ] Reverse still shows the camera
