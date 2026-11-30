# The README's GIFs, drawn by ./preview (the plugin's own screen code) with the OP-1's font.
# Run from test/: python3 readme_gifs.py <opfont.svg> <media dir>   (the font is read from your firmware, never copied here)
import sys, os
sys.path.insert(0, os.getcwd())
import opfont_render as R
from PIL import Image
font = R.load_font(sys.argv[1]); media = sys.argv[2]
W = 640; S = W / 320 * 3
def shot(args): return R.frame(font, args, S).resize((W, W // 2), Image.LANCZOS).convert('RGB')
def save(name, frames, durs, lead=None):
    if lead is not None:                           # open on a finished frame, so a still shows the whole picture
        frames = [lead] + frames; durs = [1200] + durs
    q = [f.quantize(colors=64, method=Image.Quantize.MEDIANCUT) for f in frames]
    out = os.path.join(media, name)
    q[0].save(out, save_all=True, append_images=q[1:], duration=durs, loop=0, optimize=True)
    print(out, len(q), os.path.getsize(out) // 1024, 'KB')

# quantize: TIME and PITCH up together, a rest, back down
vals = list(range(0, 101, 4)); seq = [0] * 6 + vals + [100] * 14 + vals[::-1] + [0] * 6
save('quantize.gif', [shot(['quant', '0', str(v), str(v), '0']) for v in seq], [70] * len(seq))
# tilt: a wandering, looping hand with EDGE on ROLL, drawn as it goes
ms = list(range(0, 10501, 150)); fr = [shot(['loops', '0', '0', '0', '0', '0', str(t)]) for t in ms]
save('tilt.gif', fr[:-1], [70] * (len(fr) - 1), lead=fr[-1])
# play modes: the fully quantized lines held, ping-pong (Shift shows PLAY PING), two bars at 120 bpm
ticks = list(range(0, 768, 8)); save('playmodes.gif', [shot(['play-ping', '1', '100', '100', '0', '0', str(t)]) for t in ticks], [42] * len(ticks))
# scales: the tilt drawing, fully quantized, through all ten scales
save('scales.gif', [shot(['loops-q', '0', '100', '100', '0', '0', '0', str(k)]) for k in range(10)], [900] * 10)
# edge (the Tilt section): ROLL, then BOING
roll = [shot(['roll', '0', '0', '0', '0', '0', str(ms)]) for ms in range(0, 7201, 80)]
boing = [shot(['boing', '0', '0', '0', '0', '0', str(ms)]) for ms in range(0, 6401, 80)]
durs = [80] * len(roll); durs[-1] = 1500; durs += [80] * len(boing); durs[-1] = 1500
save('edge.gif', roll + boing, durs, lead=roll[-1])
