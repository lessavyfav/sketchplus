# README banner, animated: the card from readme_banner.py with its screen running through three of the README's GIFs
# (quantize, play modes, then tilt to draw), cut straight from one to the next (Tim: no crossfade; tilt last). Under the tagline, the encoder dot of the
# knob behind each clip lights (white tilt, blue quantize, orange play) with its caption.
# Run from test/: python3 readme_banner_montage.py <media dir> <out.gif>   (after readme_gifs.py; no font needed)
import sys, os
from PIL import Image, ImageDraw, ImageFont, ImageFilter
media, out = sys.argv[1], sys.argv[2]
HN = '/System/Library/Fonts/HelveticaNeue.ttc'
def font(i, s): return ImageFont.truetype(HN, s, index=i)
W, H, R = 1600, 520, 34
title, tagline = 'Sketch+', ['OP-1 Sketch sequencer,', 'fixed to reach its true potential.']
BLUE, GREEN, WHITE, ORANGE = (0x69, 0x8E, 0xFF), (0x00, 0xED, 0x95), (0xE8, 0xE8, 0xEE), (0xFF, 0x5B, 0x37)
DOTS = [BLUE, GREEN, WHITE, ORANGE]
# the clips: file, caption, which dot, move the GIF's opening still (the finished frame) to its end as a hold
CLIPS = [('quantize.gif', 'QUANTIZE', 0, False), ('playmodes.gif', 'PLAY IT', 3, False), ('tilt.gif', 'TILT TO DRAW', 2, True)]
STEP = 40                                                   # ms a frame

def clip(name, skip):
    im = Image.open(os.path.join(media, name)); fr = []
    for i in range(im.n_frames):
        im.seek(i); fr.append((im.convert('RGB'), im.info.get('duration', 40)))
    if skip: fr = fr[1:] + fr[:1]
    out = []                                                # resample onto a steady 40 ms clock
    for f, d in fr: out += [f] * max(1, round(d / STEP))
    return out

# the card, without the screen
bg = Image.new('RGBA', (W, H)); d = ImageDraw.Draw(bg)
for x in range(W):
    t = x / W; d.line([(x, 0), (x, H)], fill=(int(14 + 9 * t), int(14 + 9 * t), int(18 + 11 * t), 255))
g = Image.new('RGBA', (W, H), (0, 0, 0, 0)); ImageDraw.Draw(g).ellipse([980, 40, 1560, 500], fill=BLUE + (70,))
bg = Image.alpha_composite(bg, g.filter(ImageFilter.GaussianBlur(90)))
corner = Image.new('L', (W, H), 255); ImageDraw.Draw(corner).rounded_rectangle([0, 0, W - 1, H - 1], R, fill=0)
d = ImageDraw.Draw(bg)
sw = 760; sh = sw // 2; sx, sy = W - sw - 80, (H - sh) // 2
d.rounded_rectangle([sx - 16, sy - 16, sx + sw + 16, sy + sh + 16], 24, fill=(6, 6, 8, 255), outline=(48, 48, 58, 255), width=2)
x0 = 88; maxw = sx - 16 - x0 - 50
d.text((x0, 92), 'O P - 1   P L U G I N   ·   H U N D E K R A F T', font=font(0, 21), fill=(138, 138, 150, 255))
size = 112
while font(1, size).getlength(title) > maxw: size -= 2
d.text((x0, 128), title, font=font(1, size), fill=(255, 255, 255, 255))
ty = 128 + size + 26
for i, l in enumerate(tagline): d.text((x0, ty + i * 40), l, font=font(7, 30), fill=(200, 200, 210, 255))
dy = ty + len(tagline) * 40 + 34
card = bg.convert('RGB')
smask = Image.new('L', (sw, sh), 0); ImageDraw.Draw(smask).rounded_rectangle([0, 0, sw - 1, sh - 1], 10, fill=255)
cap = font(0, 21)

def mix(c, a): return tuple(int(v * a + 40 * (1 - a)) for v in c)   # a dot: full when lit, dim toward the card
def frame(screen, lit, caption, glow):
    f = card.copy(); f.paste(screen.resize((sw, sh), Image.LANCZOS), (sx, sy), smask)
    d = ImageDraw.Draw(f)
    for i, c in enumerate(DOTS):
        a = 0.35 + 0.65 * glow[i]; cx = x0 + 14 + i * 46
        d.ellipse([cx - 14, dy - 14, cx + 14, dy + 14], fill=mix(c, a))
    if caption:
        text, c, a = caption
        d.text((x0 + 14 + 4 * 46 - 4, dy - 12), ' '.join(text), font=cap, fill=mix(c, a))
    return f

clips = [clip(n, s) for n, _, _, s in CLIPS]
frames = []
for (name, text, dot, _), c in zip(CLIPS, clips):
    glow = [1.0 if i == dot else 0.0 for i in range(4)]
    frames += [frame(f, dot, (text, DOTS[dot], 1.0), glow) for f in c]

# one palette for every frame (no flicker), its last entry kept for the rounded corners: transparent
pick = frames[::12]                                        # sample the whole run, so every clip's colours get entries
sample = Image.new('RGB', (W, H * len(pick)))
for i, f in enumerate(pick): sample.paste(f, (0, H * i))
pal = sample.quantize(colors=127, method=Image.Quantize.MEDIANCUT)
colours = pal.getpalette()[:127 * 3] + [255, 0, 255]
ref = Image.new('P', (1, 1)); ref.putpalette(colours + [0] * (768 - len(colours)))
q = []
for f in frames:
    im = f.quantize(palette=ref, dither=Image.Dither.NONE); im.paste(127, mask=corner); q.append(im)
q[0].save(out, save_all=True, append_images=q[1:], duration=STEP, loop=0, optimize=True, disposal=1, transparency=127)
print(out, len(q), 'frames', len(q) * STEP / 1000, 's', os.path.getsize(out) // 1024, 'KB')
