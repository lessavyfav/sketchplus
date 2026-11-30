# What the OP-1 screen will show: the plugin's real lines, positions and colours (from ./preview), with the stock
# font stood in by Open Sans Condensed Light (the real font only exists in the OP-1's firmware).
import subprocess, sys, os
from PIL import Image, ImageDraw, ImageFont, ImageFilter
S = 4
FONT = '/usr/share/fonts/truetype/google-fonts/ofl/opensans/OpenSans[wdth,wght].ttf'
if not os.path.exists(FONT): FONT = os.environ.get('SK_FONT', '/System/Library/Fonts/Supplemental/Arial Narrow.ttf')
def font(px):
    f = ImageFont.truetype(FONT, px)
    try: axes = f.get_variation_axes()
    except OSError: return f   # not a variable font (the Mac stand-in)
    vals = [75 if a['name'] in (b'Width', 'Width') else 320 for a in axes]
    f.set_variation_by_axes(vals)
    return f
def frame(args, title):
    out = subprocess.run(['./preview'] + args, capture_output=True, text=True).stdout.split('FRAME\n', 1)[1]
    im = Image.new('RGB', (320 * S, 160 * S), (0, 0, 0)); d = ImageDraw.Draw(im)
    for ln in out.splitlines():
        if ln.startswith('TEXT'):
            p = ln.split(' ', 8)
            x, y, size, align = map(int, p[1:5]); col = tuple(map(int, p[5:8])); s = p[8].upper()
            f = font(int(size * 1.18 * S))
            w = d.textlength(s, font=f)
            x0 = x * S - (w if align == 2 else w / 2 if align == 1 else 0)
            d.text((x0, y * S - size * 0.32 * S), s, font=f, fill=col)
            continue
        x0, y0, x1, y1, w, r, g, b = map(int, ln.split())
        d.line([(x0 / 1024 * S, y0 / 1024 * S), (x1 / 1024 * S, y1 / 1024 * S)], fill=(r, g, b),
               width=max(2, round(w / 1024 * S)))
    glow = im.filter(ImageFilter.GaussianBlur(S * 1.2))          # a little OLED bloom
    im = Image.blend(im, Image.eval(glow, lambda v: min(255, v * 2)), 0.25)
    return im, title
scenes = [(['shake', '0', '0', '0', '0'], 'After a shake: cursor back at far left, halfway up'),
          (['draw', '0', '0', '0', '0'], 'Draw page (draw mode)'),
          (['draw', '0', '0', '0', '1'], 'Draw page after a quick push: erase mode'),
          (['draw', '1', '0', '0', '0'], 'Draw + Shift: move, speed, direction'),
          (['quant', '0', '60', '40', '0'], 'Quantize page, TIME 60% PITCH 40%'),
          (['quant', '1', '100', '100', '0'], 'Quantize + Shift, 100% / 100%'),
          (['draw', '0', '100', '100', '0'], 'Draw page while fully quantized')]
frames = [frame(a, t) for a, t in scenes]
pad, cap = 40, 70
W, H = 320 * S, 160 * S
rows = (len(scenes) + 1) // 2
sheet = Image.new('RGB', (2 * W + 3 * pad, rows * (H + cap) + (rows + 1) * pad - cap // 2), (28, 28, 30))
dd = ImageDraw.Draw(sheet); cf = font(int(9 * S))
for i, (im, t) in enumerate(frames):
    cx = pad + (i % 2) * (W + pad); cy = pad + (i // 2) * (H + cap + pad)
    dd.text((cx, cy), t, font=cf, fill=(200, 200, 205))
    sheet.paste(im, (cx, cy + cap))
sheet.save(sys.argv[1] if len(sys.argv) > 1 else 'op1-preview.png')
frames[0][0].save('shake.png')
print('saved')
