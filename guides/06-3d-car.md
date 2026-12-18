# 06. The turning 3D car

> **In plain words:** it looks like a 3D model you can spin with your finger, but it's really 288 photos of your car shown one after another. Old head units can't draw real 3D, but they can flip pictures fast.
>
> **You do:** take photos of your car, make the videos with AI tools. **Your AI does:** cuts the frames, cleans them up and packs them.
> **Prompts for this guide:** [prompts/06-3d-car.md](../prompts/06-3d-car.md)

## What didn't work (so you can skip it)
- Buying a 3D model: none existed for this car.
- AI photo-to-3D: the shape was fine but the paint looked flat. "Barely looks like my car."

## What worked
1. **Clean pictures of your car.** Use an image AI to turn your photos into clean studio shots: front, rear, left, right, with your plate.
2. **Turntable videos.** Use a video AI (image-to-video, for example Veo) to make short clips of the car turning a quarter turn. **Start each clip at the front or rear and end on a side.** Starting from a side, the AI tends to turn the wrong way.
3. **Pick frames by angle, not by time.** The AI doesn't turn at a steady speed, so frames are chosen by how far the car has turned.
4. **Clean up each frame:** cut out the car, keep it steady and the same size all the way round, re-paste a sharp plate (mirrored frames flip the text), relight it to match your background, add a soft shadow.
5. **Pack them.** 288 frames (one every 1.25°) in one file, in the screen's 16-bit colour format. On the HG that's 5-8 MB, and drawing a frame takes about 13 ms.
6. **Settings** in the home screen layout: speed, how far a finger swipe turns it, how long it waits after a swipe before turning by itself again.

![Lighting before and after](../docs/images/3d-car-lighting.jpg)

Blur your plate before you share screenshots.

Next: [07. Offline map](07-map.md)
