"""Encode the emulated LVGL orientation sequence for display outside the app."""
from pathlib import Path
from PIL import Image

frames = []
for number in range(100, 180):
    with Image.open(f"build/preview/{number}.ppm") as frame:
        frames.append(frame.convert("P", palette=Image.Palette.ADAPTIVE, colors=256))
Path("dist").mkdir(exist_ok=True)
frames[0].save("dist/orientation.gif", save_all=True, append_images=frames[1:],
               duration=80, loop=0, optimize=False, disposal=2)
