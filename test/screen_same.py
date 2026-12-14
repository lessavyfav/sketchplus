# Is a screen change exact? Runs two preview builds (old and new) over the scenes below and compares what they draw.
#   calls: every drawing call of one frame, in order (lines and texts), byte for byte
#   pix:   SK_FRAMES frames of each scene through preview's stand-in rasterizer (SK_PIX), the pixel hash of every frame
#          (with the still part's cache, the new build draws fewer calls but must give the same pixels); with SK_REC
#          every third frame is a record frame
# Run from test/: python3 screen_same.py <old preview> <new preview> [calls|pix|both] [-v]
import sys, os, subprocess, itertools
old, new = sys.argv[1], sys.argv[2]
mode = sys.argv[3] if len(sys.argv) > 3 else 'both'
verbose = '-v' in sys.argv

def scenes():
    S = []
    base = [['draw', '0', '0', '0', '0'], ['draw', '0', '0', '0', '1'], ['draw', '1', '0', '0', '0'], ['draw', '1', '0', '0', '1'],
            ['default', '0', '0', '0', '0'], ['default', '1', '0', '0', '0'], ['start', '0', '0', '0', '0'], ['shake', '0', '0', '0', '0'],
            ['tilt', '0', '0', '0', '0'], ['tilt', '0', '0', '0', '1'], ['quant-int', '0', '100', '100', '0'], ['quant-int', '1', '100', '100', '0'],
            ['quant-int', '1', '40', '70', '0']]
    for b in base: S.append((b, {}))
    for sw in range(8): S.append((['draw', '0', '0', '0', '1', str(sw)], {}))
    for v in range(0, 101, 8):
        for sh in '01': S.append((['quant', sh, str(v), str(v), '0'], {})); S.append((['draw', sh, str(v), str(100 - v), '0'], {}))
    for t in range(0, 10501, 750): S.append((['loops', '0', '0', '0', '0', '0', str(t)], {}))
    for k in range(11): S.append((['loops-q', '0', '100', '100', '0', '0', '0', str(k)], {}))
    for t in range(0, 768, 40): S.append((['play-ping', '1', '100', '100', '0', '0', str(t)], {})); S.append((['play', '0', '60', '40', '0', '0', str(t)], {}))
    for ms in range(0, 7201, 600): S.append((['roll', '0', '0', '0', '0', '0', str(ms)], {}))
    for ms in range(0, 6401, 800): S.append((['boing', '0', '0', '0', '0', '0', str(ms)], {}))
    for f in range(0, 501, 25): S.append((['liquid', '0', '0', '0', '0', '0', str(f)], {}))
    for f in range(0, 431, 43): S.append((['hyst', '0', '0', '0', '0', '0', str(f)], {}))
    for f in range(0, 501, 50): S.append((['tipout', '0', '0', '0', '0', '0', str(f)], {}))
    for f in range(0, 313, 26): S.append((['sideflick', '0', '0', '0', '0', '0', str(f)], {}))
    for f in (0, 60, 120, 250): S.append((['slosh', '0', '0', '0', '0', '0', str(f), '80'], {}))
    for egg in ('egg', 'egg-over', 'egg-tr', 'egg-bl', 'egg-br', 'egg-q', 'egg-bl-q', 'egg-br-q'):
        for ms in (0, 100, 250, 400, 600, 900): S.append(([egg, '0', '0', '0', '0', '0', str(ms)], {}))
        S.append(([egg, '0', '100', '100', '0', '0', '900'], {}))
    for dv, br, oc in itertools.product(range(6), range(3), (1, 2, 3, 4)):
        for amt in (('100', '100'), ('37', '63'), ('100', '0'), ('0', '100')):
            e = {'SK_DIV': str(dv), 'SK_BARS': str(br), 'SK_OCT': str(oc), 'SK_SCALE': str((dv * 3 + oc) % 10)}
            S.append((['quant', str(br % 2), amt[0], amt[1], '0'], e))
            if dv in (0, 3, 5): S.append((['play', '0', amt[0], amt[1], '0', '0', str(dv * 50)], dict(e, SK_OFF=str(oc * 9))))
            if oc == 2: S.append((['egg-bl-q', '1', amt[0], amt[1], '0', '0', '900'], e))
    for sp in range(7): S.append((['play-ping', '0', '100', '100', '0', '0', '100'], {'SK_SPEED': str(sp)}))
    return S

def run(binary, args, env):
    e = dict(os.environ); e.update(env)
    p = subprocess.run([binary] + args, capture_output=True, env=e)
    o = p.stdout
    if 'SK_PIX' in env: o = o[o.find(b'FRAME\n'):]    # pixels: the frames only (the load call before them logs calls)
    return o, p.returncode

bad = n = 0
for args, env in scenes():
    runs = []
    if mode in ('calls', 'both'): runs.append({})
    if mode in ('pix', 'both'): runs += [{'SK_PIX': '1', 'SK_FRAMES': '12'}, {'SK_PIX': '1', 'SK_FRAMES': '12', 'SK_REC': '3', 'SK_TPF': '1'},
                                         {'SK_PIX': '1', 'SK_FRAMES': '12', 'SK_EDIT': '6'},   # (the still part changes once kept)
                                         {'SK_PIX': '1', 'SK_FRAMES': '12', 'SK_TURN': '1,1,0;2,-1,0'},   # editing every frame (0.43)
                                         {'SK_PIX': '1', 'SK_FRAMES': '12', 'SK_TURN': '2,1,0;3,-1,0'},
                                         {'SK_PIX': '1', 'SK_FRAMES': '12', 'SK_TURN': '1,2,1'}]           # Shift: the cursor alone
    if mode == 'panels': runs = [dict(SK_PIX='1', SK_FRAMES='12', SK_TURN=t, OP1_HOST_PANEL=pn) for pn in ('b', 'a') for t in ('1,1,0;2,-1,0', '1,2,1', '')]
    if mode == 'long': runs = [{'SK_PIX': '1', 'SK_FRAMES': '200', 'SK_EDIT': '150'}, {'SK_PIX': '1', 'SK_FRAMES': '200', 'SK_REC': '7', 'SK_TPF': '1'},
                               {'SK_PIX': '1', 'SK_FRAMES': '200', 'SK_TURN': '1,1,0', 'SK_REC': '5'}]
    for extra in runs:
        e = dict(env, **extra); n += 1
        a, ra = run(old, args, e); b, rb = run(new, args, e)
        if a != b or ra != rb:
            bad += 1
            if bad <= 12 or verbose: print('DIFFERS', ' '.join(args), e)
print('%d runs, %d differ' % (n, bad))
sys.exit(1 if bad else 0)
