# README banner: a dark card, the name, a tagline, the four encoder colours, and the plugin's real screen
import sys
from PIL import Image, ImageDraw, ImageFont, ImageFilter
title, tagline, screen, out, glow = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4], sys.argv[5]
HN = '/System/Library/Fonts/HelveticaNeue.ttc'
def font(i, s): return ImageFont.truetype(HN, s, index=i)
W, H, R = 1600, 520, 34
card = Image.new('RGBA', (W, H), (0, 0, 0, 0))
bg = Image.new('RGBA', (W, H))
d = ImageDraw.Draw(bg)
for x in range(W):                                   # a quiet left-to-right gradient
    t = x / W; c = (int(14 + 9 * t), int(14 + 9 * t), int(18 + 11 * t), 255); d.line([(x, 0), (x, H)], fill=c)
g = Image.new('RGBA', (W, H), (0, 0, 0, 0))           # a soft glow behind the screen, in the plugin's colour
gc = tuple(int(glow[i:i + 2], 16) for i in (0, 2, 4))
ImageDraw.Draw(g).ellipse([980, 40, 1560, 500], fill=gc + (70,))
bg = Image.alpha_composite(bg, g.filter(ImageFilter.GaussianBlur(90)))
mask = Image.new('L', (W, H), 0); ImageDraw.Draw(mask).rounded_rectangle([0, 0, W - 1, H - 1], R, fill=255)
card.paste(bg, (0, 0), mask)
d = ImageDraw.Draw(card)
# the screen in a bezel
sc = Image.open(screen).convert('RGB'); sw = 760; sh = sw * sc.height // sc.width
sc = sc.resize((sw, sh), Image.LANCZOS)
sx, sy = W - sw - 80, (H - sh) // 2
d.rounded_rectangle([sx - 16, sy - 16, sx + sw + 16, sy + sh + 16], 24, fill=(6, 6, 8, 255), outline=(48, 48, 58, 255), width=2)
sm = Image.new('L', (sw, sh), 0); ImageDraw.Draw(sm).rounded_rectangle([0, 0, sw - 1, sh - 1], 10, fill=255)
card.paste(sc, (sx, sy), sm)
# the words
x0 = 88; maxw = sx - 16 - x0 - 50
eb = font(0, 21); d.text((x0, 92), 'O P - 1   P L U G I N   ·   H U N D E K R A F T', font=eb, fill=(138, 138, 150, 255))
size = 112
while font(1, size).getlength(title) > maxw: size -= 2
tf = font(1, size); d.text((x0, 128), title, font=tf, fill=(255, 255, 255, 255))
ty = 128 + size + 26
lf = font(7, 30); lines = tagline.split('|')               # | breaks the line where it reads best
for i, l in enumerate(lines): d.text((x0, ty + i * 40), l, font=lf, fill=(200, 200, 210, 255))
dy = ty + len(lines) * 40 + 34
for i, c in enumerate([(0x69, 0x8E, 0xFF), (0x00, 0xED, 0x95), (0xE8, 0xE8, 0xEE), (0xFF, 0x5B, 0x37)]):
    cx = x0 + 14 + i * 46; d.ellipse([cx - 14, dy - 14, cx + 14, dy + 14], fill=c + (255,))
card.save(out); print(out, card.size)
