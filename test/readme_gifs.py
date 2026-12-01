# The README's GIFs, drawn by ./preview (the plugin's own screen code) with the OP-1's font.
# Run from test/: python3 readme_gifs.py <opfont.svg> <media dir> [names]   (the font is read from your firmware, never
# copied here; names: only those GIFs, e.g. shake.gif)
import sys, os, math
sys.path.insert(0, os.getcwd())
import opfont_render as R
from PIL import Image
font = R.load_font(sys.argv[1]); media = sys.argv[2]; only = sys.argv[3:]
W = 640; S = W / 320 * 3
def shot(args): return R.frame(font, args, S).resize((W, W // 2), Image.LANCZOS).convert('RGB')
def save(name, frames, durs, lead=None):
    if only and name not in only: return
    if lead is not None:                           # open on a finished frame, so a still shows the whole picture
        frames = [lead] + frames; durs = [1200] + durs
    q = [f.quantize(colors=64, method=Image.Quantize.MEDIANCUT) for f in frames]
    out = os.path.join(media, name)
    q[0].save(out, save_all=True, append_images=q[1:], duration=durs, loop=0, optimize=True)
    print(out, len(q), os.path.getsize(out) // 1024, 'KB')

# quantize: TIME and PITCH up together, a rest, back down
def want(name): return not only or name in only
vals = list(range(0, 101, 4)); seq = [0] * 6 + vals + [100] * 14 + vals[::-1] + [0] * 6
if want('quantize.gif'): save('quantize.gif', [shot(['quant', '0', str(v), str(v), '0']) for v in seq], [70] * len(seq))
# tilt: a wandering, looping hand with EDGE on ROLL, drawn as it goes
if want('tilt.gif'):
    ms = list(range(0, 10501, 150)); fr = [shot(['loops', '0', '0', '0', '0', '0', str(t)]) for t in ms]
    save('tilt.gif', fr[:-1], [70] * (len(fr) - 1), lead=fr[-1])
# play modes: the fully quantized lines held, ping-pong (Shift shows PLAY PING), two bars at 120 bpm
ticks = list(range(0, 768, 8))
if want('playmodes.gif'): save('playmodes.gif', [shot(['play-ping', '1', '100', '100', '0', '0', str(t)]) for t in ticks], [42] * len(ticks))
# scales: the tilt drawing, fully quantized, through all ten scales
if want('scales.gif'): save('scales.gif', [shot(['loops-q', '0', '100', '100', '0', '0', '0', str(k)]) for k in range(10)], [900] * 10)
# edge (the Tilt section): ROLL, then BOING
if want('edge.gif'):
    roll = [shot(['roll', '0', '0', '0', '0', '0', str(ms)]) for ms in range(0, 7201, 80)]
    boing = [shot(['boing', '0', '0', '0', '0', '0', str(ms)]) for ms in range(0, 6401, 80)]
    durs = [80] * len(roll); durs[-1] = 1500; durs += [80] * len(boing); durs[-1] = 1500
    save('edge.gif', roll + boing, durs, lead=roll[-1])
# shaking (0.35 - 0.38, the Shaking section): the preview's liquid scene, the plugin's own frames on a scripted shake:
# flat (it warps), tilted toward the lower right (it pours), a short hard burst (ERASE starts to fill, drains), a second
# of hard shaking (ERASE fills red, the drawing fades, it clears); the screen jiggles the way the OP-1 is shaken
if want('shake.gif'):
    SEG = [(15, 75, 1, 60, 50), (150, 260, 1, 60, 50), (330, 352, 0, 160, 60), (420, 500, 0, 160, 60)]
    def lean(f): return 0 if f < 95 or f > 300 else (f - 95) / 20 if f < 115 else (300 - f) / 20 if f > 280 else 1
    def swing(f):
        v = [0.0, 0.0]
        for a, b, ax, g, hz in SEG:
            if a <= f < b:
                u = (f - a) / (b - a); e = u / .15 if u < .15 else (1 - u) / .15 if u > .85 else 1
                v[ax] += g / 100 * e * math.sin(2 * math.pi * hz / 10 * (f - a) * 0.016)
        return v
    P = 24; fr = []
    for f in range(0, 540, 3):
        sc = shot(['liquid', '0', '0', '0', '0', '0', str(f)]); x, y = swing(f); t = lean(f)
        if t: sc = sc.rotate(-2.5 * t, resample=Image.BICUBIC, expand=True, fillcolor=(0, 0, 0))
        im = Image.new('RGB', (W + 2 * P, W // 2 + 2 * P), (0, 0, 0))
        im.paste(sc, (P + (W - sc.width) // 2 - int(x * 8) + int(4 * t), P + (W // 2 - sc.height) // 2 + int(y * 8) + int(4 * t)))
        fr.append(im)
    save('shake.gif', fr, [48] * len(fr), lead=fr[200 // 3])
