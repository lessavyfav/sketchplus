# A release's Drive images: <id>-<ver>-hero.png (Quantize Page, TIME and PITCH 100 %) and -shift.png (the Draw Page's
# Shift row) at 1504 x 752, and -preview.png, the sheet of the manual's screens with captions.
# Run from test/ after manual/make_page.py --font (it reads manual/img): python3 release_images.py <opfont.svg> <out dir>
import sys, os, json, subprocess
from PIL import Image, ImageDraw, ImageFont
font, out = sys.argv[1], sys.argv[2]
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(HERE)
VER = json.load(open(os.path.join(ROOT, 'sketchplus', 'plugin.json')))['version']
tmp = os.path.join(out, 'big'); os.makedirs(tmp, exist_ok=True)
subprocess.run(['python3', 'opfont_render.py', '--font', font, '--out', tmp, '--width', '1504', 'quant-full', 'shift'],
               cwd=HERE, check=True, capture_output=True)
for sc, name in (('quant-full', 'hero'), ('shift', 'shift')):
    os.replace(os.path.join(tmp, 'sketchplus-%s.png' % sc), os.path.join(out, 'sketchplus-%s-%s.png' % (VER, name)))
SHEET = [('quant-full', 'Quantize Page, TIME and PITCH 100 %'), ('draw', 'Draw Page, three lines playing'),
         ('erase', 'A push of green: erase mode'), ('shift', 'Shift: speed, move X, move Y, direction'),
         ('tilt', 'A push of white: tilt. EDGE on green, SLICK on white'), ('roll', 'EDGE ROLL: off one edge, back in on the other'),
         ('boing', 'EDGE BOING: it bounces, smaller each time'), ('quant', 'Quantize Page, TIME 60 % PITCH 40 %'),
         ('quant-shift', 'Quantize + Shift: octaves, root, offset, bars'), ('quant-int', "SCALE INT: the OP-1's own key and scale"),
         ('shaken', 'After a firm shake: warped, a stroke torn'), ('poured', 'Shaken with the left side down: poured left'),
         ('erasing', 'A hard shake: ERASE fills red, the drawing fades'), ('start', 'Cleared: cursor back at far left, halfway up')]
img = os.path.join(ROOT, 'manual', 'img')
missing = [sc for sc, _ in SHEET if not os.path.exists(os.path.join(img, 'sketchplus-%s.png' % sc))]   # not in the manual
if missing: subprocess.run(['python3', 'opfont_render.py', '--font', font, '--out', tmp] + missing, cwd=HERE, check=True, capture_output=True)
def src(sc): return os.path.join(tmp if sc in missing else img, 'sketchplus-%s.png' % sc)
W, H, P, T = 752, 376, 28, 44
f = ImageFont.truetype('/System/Library/Fonts/HelveticaNeue.ttc', 20)
rows = (len(SHEET) + 1) // 2
sheet = Image.new('RGB', (2 * W + 3 * P, rows * (T + H + P) + P), (28, 28, 32)); d = ImageDraw.Draw(sheet)
for i, (sc, cap) in enumerate(SHEET):
    x, y = P + (i % 2) * (W + P), P + (i // 2) * (T + H + P)
    d.text((x, y + 6), cap, font=f, fill=(210, 210, 218))
    sheet.paste(Image.open(src(sc)).convert('RGB'), (x, y + T))
p = os.path.join(out, 'sketchplus-%s-preview.png' % VER); sheet.save(p); print(p, sheet.size)
for sc in missing: os.remove(src(sc))
os.rmdir(tmp)
