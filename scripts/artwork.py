"""Build the launcher artwork and convert raw demo frames to lossless PNG."""
from pathlib import Path
from PIL import Image, ImageDraw

scale = 4
base = '#17181b'
aqua = '#ffbb00'
ivory = '#f4f8ff'
amber = '#ffbb00'
icon = Image.new("RGB", (256*scale,256*scale), base)
pen = ImageDraw.Draw(icon)

def line(points, color, width):
    pen.line([(x*scale,y*scale) for x,y in points], fill=color, width=width*scale)

def circle(x,y,r,color):
    pen.ellipse(((x-r)*scale,(y-r)*scale,(x+r)*scale,(y+r)*scale),fill=color)

for x in (67,189):
    for y in (67,189):
        line([(x,y),(128,128)],ivory,19)
        circle(x,y,43,aqua)
        circle(x,y,32,base)
        circle(x,y,12,ivory)
circle(128,128,44,base)
circle(128,128,34,amber)
pen.polygon([(x*scale,y*scale) for x,y in ((128,102),(148,144),(128,135),(108,144))],fill=base)
icon = icon.resize((256,256), Image.Resampling.LANCZOS)
icon.save('applaunch/share/images/betalight.png')
icon.resize((48,48),Image.Resampling.LANCZOS).save('build/icon48.png')
folder = Path("screenshots")
folder.mkdir(exist_ok=True)
for path in Path('build/screens').glob('*.ppm'):
    im = Image.open(path)
    assert im.size == (320,170)
    dest = folder if path.stem in ('home','rates','osd','orientation') else path.parent
    im.save(dest/(path.stem+'.png'))
