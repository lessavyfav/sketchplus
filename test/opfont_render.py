# SKETCH+'s screen as the OP-1 draws it: the plugin's own lines, positions and colours (from ./preview) with the text in
# the OP-1's own stroke font (the text model from Heaven's Gates' renderer, calibrated on photos of the OP-1), read from the firmware's opfont.svg at render time. The font is firmware data: it is
# never copied into this repository or the source zip, so give its path (op1_246/content/display/opfont.svg, from
# your own op1_246.op1) with HG_OPFONT or --font.
# Run from test/: python3 opfont_render.py --font <opfont.svg> [--out DIR] [scene ...]
#
# Text model (firmware Text, op1_text_ctor_a / op1_text_set / op1_text_draw):
#   - the glyphs are opfont.svg's lowercase strokes (the capitals there are icons), scaled by size / 61.11 font units
#     (the sheet's em box; the capitals' cell is 56.69 tall, so caps are 0.93 x the size);
#   - y is the top of the capitals; the first stroke sits TXT_DX(size) right of x;
#   - each glyph advances by its stroke extent plus TXT_GAP units (the same at every size); a space adds 0.255 x size;
#   - strokes are TXT_W units wide whatever the size (about a device pixel on the panel; 1.4 reads like the OLED does)
# Calibrated 2026-11-26 on Tim's photos of 0.11 (73 words at sizes 11 and 16 in five straight-on photos, the box
# lines as the scale): the dim row and the bright row each fit a scale of 0.92 and a gap of 3.1 / 3.3 units (the
# bright one widened by the OLED's glow); the title's word space and left offset from the same photos.
import argparse, os, re, subprocess, sys
from PIL import Image, ImageDraw
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

TXT_GAP, TXT_W, TXT_DY = 3.2, 1.4, 0.2
EM = 61.111                                   # opfont.svg's em box: size = this many font units
def TXT_DX(size): return 0.25 - 0.23 * (size - 11)   # the first stroke's centre, right of x
ROWS = (-142.4, -57.4, 27.6, 112.7, 197.7, 282.8)    # opfont.svg: the glyph rows' tops
PANEL = 1.25                                  # the log's line widths: device px on the default panel (1.25 px a unit)

def load_font(path):
    """opfont.svg -> {char: (polylines relative to the glyph's left / cap top, width)} in font units"""
    import xml.etree.ElementTree as ET
    import opfont_svg
    out = {}
    for ch, polys in opfont_svg.load(path).items():
        pts = [p for poly in polys for p in poly]
        if not pts or not ('a' <= ch <= 'z' or ch in '0123456789%/?.,:-+!#*=<>_'): continue
        gx0 = min(p[0] for p in pts); top = max(r for r in ROWS if r <= min(p[1] for p in pts) + 1.0)
        out[ch] = ([[(x - gx0, y - top) for x, y in poly] for poly in polys], max(p[0] for p in pts) - gx0)
    return out

def advance(font, ch, size):
    k = size / EM
    if ch == ' ' or ch not in font: return 0.255 * size + TXT_GAP
    return font[ch][1] * k + TXT_GAP

def text_width(font, s, size):
    return sum(advance(font, c, size) for c in s) - TXT_GAP if s else 0.0

def draw_text(d, font, x, y, size, align, s, col, S):
    s = s.lower()
    k = size / EM
    w = text_width(font, s, size)
    pen = x + TXT_DX(size) - (w if align == 2 else w / 2 if align == 1 else 0)
    y = y + TXT_DY
    lw = max(1, round(TXT_W * S)); r = lw / 2
    for ch in s:
        if ch in font:
            for poly in font[ch][0]:
                pts = [((pen + px * k) * S, (y + py * k) * S) for px, py in poly]
                if len(pts) > 1: d.line(pts, fill=col, width=lw, joint='curve')
                for X, Y in (pts[0], pts[-1]):          # round ends, as the rasteriser's caps
                    d.ellipse((X - r, Y - r, X + r, Y + r), fill=col)
        pen += advance(font, ch, size)

def frame(font, scene, S):
    out = subprocess.run(['./preview'] + scene, capture_output=True, text=True, check=True).stdout.split('FRAME\n', 1)[1]
    im = Image.new('RGB', (round(320 * S), round(160 * S)), (0, 0, 0))
    d = ImageDraw.Draw(im)
    texts = []
    for ln in out.splitlines():
        if ln.startswith('TEXT'): texts.append(ln); continue
        x0, y0, x1, y1, w, r, g, b = map(int, ln.split())
        hw = w / 1024 / PANEL * S / 2
        X0, Y0, X1, Y1 = x0 / 1024 * S, y0 / 1024 * S, x1 / 1024 * S, y1 / 1024 * S
        if X0 == X1 or Y0 == Y1:
            # flat ends, as the OP-1 draws them (sq_linemin; Tim's photo of the 0.27 riff: free ends sit on the grid)
            box = (X0 - hw, min(Y0, Y1), X0 + hw, max(Y0, Y1)) if X0 == X1 else (min(X0, X1), Y0 - hw, max(X0, X1), Y0 + hw)
            d.rectangle(tuple(round(v) for v in box), fill=(r, g, b))
        else:
            d.line([(X0, Y0), (X1, Y1)], fill=(r, g, b), width=max(1, round(2 * hw)))
            for X, Y in ((X0, Y0), (X1, Y1)): d.ellipse((X - hw, Y - hw, X + hw, Y + hw), fill=(r, g, b))
    for ln in texts:
        p = ln.split(' ', 8)
        x = float(p[1]); y, size, align = map(int, p[2:5]); col = tuple(map(int, p[5:8]))
        draw_text(d, font, x, y, size, align, p[8], col, S)
    return im

SCENES = {                                                     # name: the preview's arguments (page shift time% pitch% erase)
    'draw': ['draw', '0', '0', '0', '0'], 'erase': ['draw', '0', '0', '0', '1'], 'shift': ['draw', '1', '0', '0', '0'],
    'quant': ['quant', '0', '60', '40', '0'], 'quant-full': ['quant', '0', '100', '100', '0'], 'quant-shift': ['quant', '1', '100', '100', '0'],
    'quantized': ['draw', '0', '100', '100', '0'], 'shift-erase': ['draw', '1', '0', '0', '1'], 'default': ['default', '0', '0', '0', '0'], 'default-shift': ['default', '1', '0', '0', '0'], 'quant-shift-mid': ['quant', '1', '60', '40', '0'], 'shake': ['shake', '0', '0', '0', '0'], 'start': ['shake', '0', '0', '0', '0'],
    'tilt': ['tilt', '0', '0', '0', '0'], 'roll': ['roll', '0', '0', '0', '0', '0', '5000'], 'boing': ['boing', '0', '0', '0', '0', '0', '3200'],   # 0.33
    'quant-int': ['quant-int', '0', '100', '100', '0'],                                         # 0.34: SCALE INT
    'shaken': ['slosh', '0', '0', '0', '0', '0', '250', '80'], 'poured': ['sideflick', '0', '0', '0', '0', '0', '240'],
    'erasing': ['liquid', '0', '0', '0', '0', '0', '448']}                                        # 0.35 - 0.38: shaking

if __name__ == '__main__':
    ap = argparse.ArgumentParser()
    ap.add_argument('--font', default=os.environ.get('HG_OPFONT'))
    ap.add_argument('--out', default='screens')
    ap.add_argument('--width', type=int, default=752)       # hundekraft's manual figures: 752 x 376
    ap.add_argument('scenes', nargs='*')
    a = ap.parse_args()
    if not a.font or not os.path.exists(a.font): sys.exit('opfont_render: give opfont.svg with --font or HG_OPFONT')
    font = load_font(a.font)
    os.makedirs(a.out, exist_ok=True)
    SS = 4                                                    # supersampling
    S = a.width / 320 * SS
    for sc in a.scenes or SCENES:
        im = frame(font, SCENES[sc], S).resize((a.width, a.width // 2), Image.LANCZOS)
        p = os.path.join(a.out, 'sketchplus-%s.png' % sc); im.save(p); print('saved', p)
