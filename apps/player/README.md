# Music player (PLAYER.EXE)

Full-screen music player for the head unit: song info, progress bar and controls on top of a looping video background, with a glass top bar and dock.

![Music player](../../docs/images/music-player.png)

## How it works
- **Background video:** the unit can't decode normal video fast enough in software, so each clip is converted ahead of time into a custom compressed format (`.hgv`): 256 colours, 12 fps, a full first frame and then only the changes from frame to frame (`hgv_enc.c`, format in `hgv.h`). Tap the video to switch to the next background.
- **UI layer:** the glass bars, text areas and icons are pre-rendered into one file (`player_ui.bin`: an RGB565 colour layer plus an alpha layer) that is blended over the video every frame (`mkov*.py`, `mkicons.py`, `mask.py`).
- **Fonts:** Inter (SIL Open Font License, see `fonts/`), pre-rendered into a bitmap font file.
- The home screen opens the player when you tap the music bar; the HOME pill goes back.

## Files
| File | What it is |
|---|---|
| `player.c`, `ui.h` | The player program |
| `hgv.h`, `hgv_enc.c` | Video format and encoder (runs on the computer) |
| `encode_videos.sh` | Turns MP4 clips into `.hgv` backgrounds with ffmpeg + `hgv_enc` |
| `mkov*.py`, `mkicons.py`, `mask.py` | Build the UI layer and icons |
| `preview.c` | Renders a preview frame on the computer |
| `mkpe.py` | Builds `PLAYER.EXE` (Windows CE ARM) with clang |
| `install_player.sh` | Sends everything to the car through the file door (`tools/hgcar.py`) |

The background videos and the designer's pictures are not included.
