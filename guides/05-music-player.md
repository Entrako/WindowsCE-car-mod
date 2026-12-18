# 05. Music player

> **In plain words:** a full-screen player with a looping video behind it. The car is too slow for normal video, so videos are converted on your computer into a light format the car can play.
>
> **Prompts for this guide:** [prompts/05-music-player.md](../prompts/05-music-player.md)

![Music player](../docs/images/music-player.png)

Full source and details: [`apps/player`](../apps/player).

## Steps
1. **Design** the player screen with an image AI.
2. **Pick short videos** (8-20 s) that loop cleanly. Cut them so the last frame flows into the first.
3. **Convert them** with `encode_videos.sh`: 256 colours, 12 frames a second, only the changes between frames are stored.
4. **Build the glass layer** (bars, dock, icons) with the `mkov*.py` scripts. It's blended over the video every frame.
5. **Build and send** `PLAYER.EXE` ([guide 03](03-build-car-programs.md)) and hook it to a tap zone on the home screen.

## Done when
- [ ] The player opens from the home screen and the video plays smoothly
- [ ] Controls work and HOME goes back

Next: [06. The turning 3D car](06-3d-car.md)
