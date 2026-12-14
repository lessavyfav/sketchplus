# Sketch+'s manual in the hundekraft manual's format (its manual.css, encoder cards, figures and key images, GPL-3.0
# from hundekraft.github.io/op1-workshop), laid out as Heaven's Gates' landscape manual: a quick start, then one section
# to a page, text on the left and knobs or screens on the right. Screens drawn by test/opfont_render.py.
# Run from manual/: python3 make_page.py [--font <opfont.svg>] [--pdf]
#   --font renders the screens into img/ first (needs the firmware's opfont.svg; the font itself is never copied)
#   --pdf  prints index.html to "Sketch+ <version> manual.pdf" with Chrome
import argparse, html, json, os, subprocess
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(HERE)
VERSION = json.load(open(os.path.join(ROOT, 'sketchplus', 'plugin.json')))['version']

def key(name, alt=None): return '<img class="okey" src="keys/%s.png" alt="%s" title="%s">' % (name, alt or name, alt or name)
def chipkey(name): return '<span class="okey okey-text" title="%s">%s</span>' % (name, name)
SHIFT, SEQ = chipkey('Shift'), key('seq')
def enc(c, name): return '<span class="enc enc-%s">%s</span>' % (c, name)
B, G, W, O = enc('b', 'blue'), enc('g', 'green'), enc('w', 'white'), enc('o', 'orange')
S = '<b>Shift</b>'                                     # Shift in running text (the key chips stay in cards and tables)

FIG = [0]
def fig(img, alt, cap):                                # numbered in page order
    FIG[0] += 1
    return ('<figure class="screen"><img src="img/%s" width="752" height="376" alt="%s"><figcaption><b>Fig. %d</b> %s'
            '</figcaption></figure>' % (img, html.escape(alt), FIG[0], cap))

def card(c, name, does, shift=None, push=None):
    s = '<div class="enccard"><img class="knobcap" src="keys/knob-%s.png" alt=""><div><b>%s</b>' % (c, name)
    s += '<p>%s</p>' % does
    if shift: s += '<p class="shift"><b>%s + turn:</b> %s</p>' % (SHIFT, shift)
    if push: s += '<p class="push"><b>Push:</b> %s</p>' % push
    return s + '</div></div>'

DASH = '<span class="none">–</span>'
def table(head, rows, cls=''):
    h = '<div class="table"><table class="%s"><thead><tr>%s</tr></thead><tbody>' % (cls, ''.join('<th>%s</th>' % x for x in head))
    for r in rows: h += '<tr>%s</tr>' % ''.join('<td>%s</td>' % (c or DASH) for c in r)
    return h + '</tbody></table></div>'
def sheet(title, left, right, anchor='', cls=''):     # a landscape page: text on the left, knobs and screens on the right
    return ('<section class="sheet %s"><h4%s>%s</h4><div class="cols"><div class="l">%s</div><div class="r">%s</div></div></section>'
            % (cls, ' id="%s"' % anchor if anchor else '', title, left, right))

def glance(title, rows):                               # the quick start's map: encoders across, what each does down
    h = '<div class="glance"><h5>%s</h5><table><colgroup><col class="g0"><col><col><col><col></colgroup><thead><tr><th></th>' % title
    h += ''.join('<th>%s</th>' % e for e in (B, G, W, O)) + '</tr></thead><tbody>'
    for name, cells in rows:
        h += '<tr><th>%s</th>%s</tr>' % (name, ''.join('<td>%s</td>' % (c or DASH) for c in cells))
    return h + '</tbody></table></div>'

def quick():
    draw = glance('The Draw Page', [
        ('Turn', ('Quantize Page', 'Draw X', 'Draw Y', 'Hold')),
        (SHIFT + ' + turn', ('Speed', 'Move X', 'Move Y', 'Play')),
        ('Push', ('Quantize Page', 'Erase / draw', 'Tilt on / off', 'Hold')),
        ('Tilt on: turn', ('', 'Edge', 'Slick', '')),
        ('Hold + key', ('', 'Jump to a beat', 'Jump to a note', ''))])
    quant = glance('The Quantize Page', [
        ('Turn', ('Division', 'Scale', 'Time', 'Pitch')),
        (SHIFT + ' + turn', ('Octaves', 'Root', 'Offset', 'Bars')),
        ('Push', ('Draw Page', '', 'Time 0 / 100 %', 'Pitch 0 / 100 %'))])
    cards = [
        ('Load it', f'{SHIFT} + {SEQ}, pick <b class="in">sketchplus</b>, then press {SEQ}. It opens on the Draw Page.'),
        ('Draw', f'Turn {G} to draw along the beat and {W} to draw up and down. {SHIFT} moves the cursor without drawing: hold it, or tap it to keep it on (see <em>The Draw Page</em>).'),
        ('Erase and shake', f'Push {G} for ERASE: the cursor clears what it passes over; push again for DRAW. Shake the OP-1 and the drawing warps like a drawing on liquid; shake it hard, until ERASE fills red, to clear it (see <em>Shaking</em>).'),
        ('Tilt', f'Push {W} for TILT: tilt the OP-1 and the cursor rolls downhill, drawing smooth lines. {G} sets what it does at the edge, {W} how slick it is (see <em>Tilt</em>).'),
        ('Quantize', f'Push {B} for the Quantize Page. {W} pulls the lines onto the beat and {O} into the scale; push either for 0 or 100 %. Push {B} again to go back (see <em>The Quantize Page</em>).'),
        ('Play', f'Push {O} on the Draw Page to hold: the drawing loops. Away from the Draw and Quantize Pages, hold a key to play it, transposed (see <em>Playing it</em>).')]
    lis = ''.join('<li><b>%s</b><p>%s</p></li>' % c for c in cards)
    return f"""<section class="sk-quick">
<h4 id="quick">Quick start</h4>
<ol class="qs-steps">{lis}</ol>
<div class="maps">{draw}{quant}</div>
</section>"""

def page():
    FIG[0] = 0
    draw_page = sheet('The Draw Page', f"""
<p class="lede">Sketch+ is the stock Sketch sequencer with a quantizer. Draw lines with the encoders and they play as you drew them. The Quantize Page pulls them onto the beat and into a scale, as far as you like (see <em>The Quantize Page</em>).</p>
<p class="loadline"><em>Load</em>{SHIFT} <span>+</span> {SEQ} <span>pick</span> <b>sketchplus</b> <span>then press</span> {SEQ}</p>
<p>It opens on the Draw Page. The first time, a hand-drawn SKETCH+ is waiting there; shake the OP-1 hard to clear it (see <em>Shaking</em>). It needs hundekraft 3.3.1 or newer.</p>
<p>The top line names the pushes: QUANTIZE for {B}, ERASE for {G}, TILT for {W}. Each lights up while it&#x27;s on.</p>
<p><b>{S}:</b> hold it, or tap it to keep the {S} row on until you tap it again. Leaving the page turns it off. {S} doesn&#x27;t change a push.</p>
{fig('sketchplus-draw.png', 'The Draw Page: SKETCH+, QUANTIZE, ERASE and PUSH along the top, three lines, the playhead with dots on the sounding notes, the cursor, and QUANT, DRAW X, DRAW Y and HOLD in the box, HOLD lit.', 'Three lines, held. The dots on the playhead are the notes that sound.')}""",
        '<div class="enccards">'
        + card('b', 'Quant', 'Opens the Quantize Page. QUANT lights up while the drawing is quantized.', 'speed: /4, /2, x1, x2, x4, x8 or x16', 'Quantize Page')
        + card('g', 'Draw X', 'Draws or erases along the beat. With tilt on: Edge (see <em>Tilt</em>).', 'move the cursor along the beat', 'ERASE or DRAW')
        + card('w', 'Draw Y', 'Draws or erases up and down. With tilt on: Slick (see <em>Tilt</em>).', 'move the cursor up and down', 'TILT on or off')
        + card('o', 'Hold', 'Right holds, left lets go. HOLD lights up while it&#x27;s on.', 'play forward (right), ping-pong or backward (left)', 'hold on or off')
        + '</div>', 'draw')
    lines = sheet('Lines and erasing', f"""
<p>Draw as many lines as you like; they all play together. A new line starts when you draw after moving the cursor with {S}, after a key jump, or after erasing.</p>
<p>A line makes a new note only when its pitch changes, so a flat stretch is one long note.</p>
<p><b>Erase:</b> push {G} for ERASE, which sweeps back and forth along the top. The cursor grows into a bigger square and clears what it passes over. Erasing through the middle of a line cuts it in two. With {S}, the cursor moves without erasing. Push {G} again for DRAW.</p>
<p><b>Keys</b> move the cursor:</p>
<ul class="tight"><li><b>A key:</b> to that note&#x27;s height, and the note plays. The screen covers three octaves.</li>
<li><b>Hold {G} + a key:</b> along the beat. Keys 1 to 16 jump in sixteenths of the drawing, 17 to 24 in eighths.</li>
<li><b>Hold {W} + a key:</b> to that note&#x27;s height, without the note.</li></ul>
<p><b>Start over:</b> shake the OP-1 hard until ERASE fills, or flick it upright mid-shake (see <em>Shaking</em>). The lines go, the cursor returns to the far left, halfway up, and the Quantize Page goes back to its defaults (see <em>The Quantize Page</em>). Speed and play direction stay.</p>""",
        fig('sketchplus-erase.png', 'The Draw Page in ERASE: ERASE lit along the top, the labels read ERASE X and ERASE Y and the cursor is a bigger square.', 'ERASE: the bigger cursor clears what it passes.')
        + fig('sketchplus-shift.png', 'The Draw Page with Shift: SPEED X1, MOVE X, MOVE Y and PLAY FWD.', 'Shift: speed, cursor and play direction.')
        + fig('sketchplus-start.png', 'The Draw Page after clearing: no lines, the cursor at the far left, halfway up.', 'Cleared: no lines, cursor far left.'), 'lines', 'figs3')
    tilt = sheet('Tilt', f"""
<p>Push {W} for TILT; it lights up along the top. Tilt the OP-1 and the cursor rolls downhill, like a marble, drawing as it goes: smooth lines, at any angle. Push {W} again to turn it off.</p>
<p><b>Level</b> is however you hold the OP-1 when tilt comes on, or when you come back to the Draw Page. Small tilts do nothing, so it stays put while you hold it still. The more you tilt, the faster it goes.</p>
<p>With ERASE on, it erases as it rolls. With {S}, it only moves: hold or tap {S}, push {W}, and tilt the cursor somewhere new without drawing. Shaking does nothing while tilt is on.</p>
<p>While tilt is on, {G} and {W} set how it moves instead of drawing. Both stay as you set them, the same for synth and drums.</p>
<ul class="tight"><li><b>Edge</b> ({G}): what it does at the edge of the drawing. STOP, to start, holds it there. Turn right for ROLL: it comes round on the other side and keeps going. Turn left for BOING: it bounces back, each bounce smaller, until it rests against the edge.</li>
<li><b>Slick</b> ({W}): how fast it slides, 1 to 9. It starts at 4: the slicker, the quicker.</li></ul>
{fig('sketchplus-tilt.png', 'The Draw Page with tilt on: TILT lit along the top, a looping line drawn by tilting, and QUANT, EDGE STOP, SLICK 4 and HOLD in the box.', 'Tilt on: a line drawn in loops. Green sets the edge, white how slick.')}""",
        '<div class="enccards">'
        + card('g', 'Edge', 'STOP (to start), ROLL (right) or BOING (left).', push='ERASE or DRAW')
        + card('w', 'Slick', '1 to 9, 4 to start.', push='tilt off')
        + '</div>'
        + fig('sketchplus-roll.png', 'EDGE ROLL: a line tilted down and to the right goes off the right edge and comes back in on the left, then off the bottom and back in at the top.', 'ROLL: off one edge, back in on the other.')
        + fig('sketchplus-boing.png', 'EDGE BOING: a line tilted down hits the bottom edge and bounces back up, each bounce smaller.', 'BOING: it bounces, smaller each time.'), 'tilt', 'figs3')
    shaking = sheet('Shaking', f"""
<p>The drawing floats on a dish of thick liquid. Shake the OP-1 and it sloshes, stretches and swirls with the shake, and stays as the liquid leaves it.</p>
<p><b>Start:</b> a clear shake, back and forth a few times, starts it. Tilting it, a knock or picking it up never do.</p>
<p><b>Shape:</b> once it&#x27;s going, shake more gently to shape it subtly, or harder for more. Pulled too far, a line tears and the pieces drift apart.</p>
<p><b>Stop:</b> let up, and a second later the shake is over. The drawing stays as it is until the next clear shake.</p>
<p><b>Pour:</b> shake it tilted and the drawing pours downhill, toward the side or corner you tip down. The harder you shake, the freer it pours.</p>
<p><b>Erase:</b> shake it hard. ERASE along the top fills red letter by letter and the drawing fades; about a second of it clears the drawing. Let up before it&#x27;s full and it drains away, nothing lost. Or, while shaking, flick the top edge up or down to upright: it pours out at once.</p>
<p>While tilt is on, shaking does nothing (see <em>Tilt</em>).</p>""",
        fig('sketchplus-shaken.png', 'The Draw Page after a firm shake: the SKETCH+ drawing warped, its strokes bent and one torn.', 'After a firm shake: warped, a stroke torn.')
        + fig('sketchplus-poured.png', 'The Draw Page after a shake with the left side down: the drawing has poured toward the left.', 'Shaken with the left side down: poured left.')
        + fig('sketchplus-erasing.png', 'The Draw Page during a hard shake: E, R and A of ERASE red, the drawing faded grey.', 'A hard shake: ERASE fills red, the drawing fades.'), 'shaking', 'figs3')
    quant_page = sheet('The Quantize Page', f"""
<p>Push or turn {B} on the Draw Page for the Quantize Page; QUANTIZE lights up along the top. Push {B} again for the Draw Page.</p>
<p><b>Time</b> pulls the lines onto the beat, <b>pitch</b> into the scale. The grid fades in as you turn them up, so you can see where the lines are going (see <em>Quantizing</em>). On the Draw Page, QUANT lights up while either is above 0 %.</p>
<p><b>Push</b> {W} to jump time to 100 %, and again for 0 %; {O} does the same for pitch. From anywhere in between, the first push goes to 100 %.</p>
<p>It starts at 1/16, 1 bar, major, 3 octaves and root C, with time, pitch and offset at 0. Clearing the drawing brings these back.</p>
{fig('sketchplus-quant.png', 'The Quantize Page at TIME 60 % and PITCH 40 %: a faint grid, the lines partly pulled onto it, and DIVISION 1/16, SCALE MAJOR, TIME 60 %, PITCH 40 % along the bottom.', 'Time 60 %, pitch 40 %: the grid fades in and the lines move part of the way.')}""",
        '<div class="enccards">'
        + card('b', 'Division', 'The grid&#x27;s step: 1/4, 1/8, 1/8T, 1/16, 1/16T or 1/32.', 'octaves: 1 to 4', 'Draw Page')
        + card('g', 'Scale', 'INT (the OP-1&#x27;s own), chromatic, major, minor, dorian, mixolydian, harmonic minor, major pentatonic, minor pentatonic, blues or whole tone.', 'root key and octave')
        + card('w', 'Time', '0 to 100 %.', 'offset', '0 or 100 %')
        + card('o', 'Pitch', '0 to 100 %.', 'bars: 1, 2 or 4', '0 or 100 %')
        + '</div>', 'quantize', 'figsl')
    quantizing = sheet('Quantizing', f"""
<p><b>Time</b> moves each part of a line toward its step. <b>Pitch</b> moves it toward the nearest note of the scale. In between, the drawing morphs from free to quantized, so you can stop anywhere.</p>
<p>Below 100 % pitch, notes glide into each other, and the glide shortens as pitch goes up. At 100 % on both, the notes are clean and separate. Neither changes what you drew, so you can turn them back down at any time.</p>
<p><b>INT</b>, the first scale, follows the OP-1&#x27;s own key and scale: hundekraft&#x27;s Scale, or Chord when Scale is off. Change it on the OP-1 and the drawing follows. While it follows, ROOT shows the OP-1&#x27;s root, dimmed. With neither on, INT plays every note.</p>
<p><b>Octaves</b> sets the range the quantized drawing covers. Fewer octaves squeeze it into a smaller range.</p>
<p><b>Root</b> also moves the drawing by octaves: past B comes C+1, below C comes B-1, from C-4 to B+4. With {S} on, press a key to set the root and its octave; the octave arrows count too.</p>
<p><b>Offset</b> slides the whole drawing left or right. It wraps around: a line pushed off the right comes back on the left.</p>
<p><b>Bars</b> sets the drawing&#x27;s length: 1, 2 or 4 bars at speed x1.</p>""",
        fig('sketchplus-quant-shift.png', 'The Quantize Page with Shift: OCTAVES 3, ROOT C, OFFSET 0.0, BARS 1, the lines fully on the grid.', 'Shift: octaves, root, offset and bars.')
        + fig('sketchplus-quant-full.png', 'The Quantize Page with TIME and PITCH at 100 %: three lines as clean steps on the grid, and DIVISION 1/16, SCALE MAJOR, TIME 100 %, PITCH 100 % along the bottom.', 'Time and pitch at 100 %: clean steps on the beat and in the scale.'), 'quantizing', 'figs2')
    playing = sheet('Playing it', f"""
<p><b>Hold:</b> on the Draw Page, push {O} or turn it right. The drawing loops until you push it again, turn it left, or press STOP. While it holds, PLAY starts the drawing again from its top with the tape, and so does pressing PLAY again while the tape plays, so the two stay in step.</p>
<p><b>Keys:</b> away from the Draw and Quantize Pages, the keys play the drawing, as in Sketch. Hold a key and it plays from the top until you let go. With hold on, the keys still transpose, and letting go doesn&#x27;t stop it.</p>
<p><b>Transpose:</b> the root key plays the drawing as drawn. Each scale key above or below moves it a note of the scale, so it stays in key (with INT, the OP-1&#x27;s). A key off the scale plays like the scale key below it.</p>
<p><b>Voices:</b> up to six notes play at once. A seventh stops the oldest, but never the highest or lowest line. A line that loses its note stays silent until its next gap.</p>""",
        '<h5 class="tabhead">Root C, major</h5>' + table(['Key', 'Plays the drawing'], [
            ['C', 'as drawn'],
            ['D', 'a scale note up: C plays D, E plays F'],
            ['E', 'two scale notes up: C plays E, E plays G'],
            ['B, below C', 'a scale note down: C plays B'],
            ['C, an octave up', 'an octave up'],
            ['C#', 'as C, the scale key below']], 'keys'), 'playing')
    good = """<section class="sheet flow"><h4 id="good">Good to know</h4><ul class="tight good">
<li>Synth and drums each have their own drawing and settings. They stay when you switch to another sequencer and back, and after a restart.</li>
<li>A drawing holds up to 512 points across all its lines. Shaking adds points along long strokes so they can bend, but never takes a drawing past 384.</li>
<li>Sketch+ plays whole semitones. A sequencer has no pitch bend, so a free line steps through the notes rather than sweeping.</li>
<li>When the OP-1 is working hard, the playhead steps from one 16th to the next instead of gliding. That keeps the screen light, and the notes play as always.</li></ul></section>"""
    body = f"""
<h3 id="sketchplus" class="engine">Sketch+</h3>
<p class="tagline">Draw freely, then pull it onto the beat and into the key.</p>
{quick()}
{draw_page}{lines}{tilt}{shaking}{quant_page}{quantizing}{playing}{good}
"""
    return f"""<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Sketch+ {VERSION} / Manual</title>
<link rel="stylesheet" href="css/style.css"><link rel="stylesheet" href="css/manual.css"><link rel="stylesheet" href="css/page.css">
</head><body class="manual-page">
<main class="manual">
<div class="manual-grid single"><article class="manual-body"><div class="eyebrow">SKETCHPLUS {VERSION} / MANUAL</div>{body}
<aside class="about"><p><b>Sketch+ {VERSION}</b> for hundekraft 3.3.1 or newer on the original OP-1 (R246). Add <code>sketchplus.knl</code> under Your plugins in the hundekraft workshop, send it, and press {key('T1')} on the OP-1.</p><p>GPL-3.0-or-later with the OP-1 firmware permission. A community plugin, not part of hundekraft: built on hundekraft&#x27;s kennel SDK, after the stock Sketch sequencer, with its structure modelled on QUANT. This page follows the hundekraft manual&#x27;s layout (GPL-3.0). The screens are drawn from the plugin&#x27;s own screen code, with the OP-1&#x27;s font.</p></aside></article></div>
</main>
</body></html>
"""

if __name__ == '__main__':
    ap = argparse.ArgumentParser(); ap.add_argument('--font'); ap.add_argument('--pdf', action='store_true'); a = ap.parse_args()
    if a.font:
        subprocess.run(['python3', 'opfont_render.py', '--font', a.font, '--out', os.path.join(HERE, 'img'),
                        'draw', 'erase', 'shift', 'start', 'quant', 'quant-shift', 'quant-full', 'tilt', 'roll', 'boing',
                        'shaken', 'poured', 'erasing'],
                       cwd=os.path.join(ROOT, 'test'), check=True)
    open(os.path.join(HERE, 'index.html'), 'w').write(page()); print('wrote index.html')
    if a.pdf:
        out = os.path.join(HERE, 'Sketch+ %s manual.pdf' % VERSION)
        chrome = '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome'
        subprocess.run([chrome, '--headless', '--disable-gpu', '--no-pdf-header-footer', '--print-to-pdf=' + out,
                        'file://' + os.path.join(HERE, 'index.html')], check=True, capture_output=True)
        print('wrote', out)
