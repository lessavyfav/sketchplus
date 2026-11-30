# turn preview's line list into a PNG of the OP-1 screen (320 x 160 units, drawn 3x)
import sys, subprocess
from PIL import Image, ImageDraw
S = 3
def frame(args, path):
    out = subprocess.run(['./preview'] + args, capture_output=True, text=True).stdout.split('FRAME\n', 1)[1]
    im = Image.new('RGB', (320 * S, 160 * S), (0, 0, 0)); d = ImageDraw.Draw(im)
    for ln in out.splitlines():
        x0, y0, x1, y1, w, r, g, b = map(int, ln.split())
        d.line([(x0 / 1024 * S, y0 / 1024 * S), (x1 / 1024 * S, y1 / 1024 * S)], fill=(r, g, b),
               width=max(2, round(w / 1024 * S / 1.25)))
    im.save(path)
scenes = [('draw', '0', '0', '0'), ('draw', '0', '68', '80'), ('quant', '0', '68', '80'), ('draw', '0', '100', '100')]
for i, sc in enumerate(scenes): frame(list(sc), f'screen_{i}.png')
# contact sheet
ims = [Image.open(f'screen_{i}.png') for i in range(len(scenes))]
sheet = Image.new('RGB', (320 * S * 2 + 30, 160 * S * 2 + 30), (40, 40, 44))
for i, im in enumerate(ims): sheet.paste(im, ((i % 2) * (320 * S + 30), (i // 2) * (160 * S + 30)))
sheet.save('screens.png')
