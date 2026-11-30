# Sketch+ for the OP-1 (hundekraft kennel sequencer)

A free-form drawn sequencer for the original OP-1 running hundekraft, after the stock Sketch sequencer: any number
of independent lines, an eraser, and a non-destructive quantizer: separate TIME and PITCH amounts morph a free drawing toward a grid of beat divisions and
scale notes, and turning them back restores the drawing exactly.

**Download:** `sketchplus.knl`, the manual (PDF) and the source are on the [Releases](https://github.com/lessavyfav/sketchplus/releases) page.

Status: 0.33, tried on the OP-1 (tilt, with EDGE and SLICK; PLAY restarts a held drawing). Requires hundekraft 3.3.1 or newer.

## Install

Add `sketchplus.knl` under **Your plugins** in the [hundekraft workshop](https://hundekraft.github.io/op1-workshop/),
press **Review changes**, send it, and press T1 on the OP-1. Then Shift + the sequencer key, turn blue to
**sketchplus**.

## Controls

Draw any number of separate lines. Moving the cursor without drawing lifts the pen, so the next drawing starts a new
line. Lines play together, up to 6 notes at once.

| Knob | Draw page: turn | Quick push | Draw + Shift: turn | Quantize page | Quantize + Shift |
| --- | --- | --- | --- | --- | --- |
| Blue | Open quantize | Quantize in / out | Speed (/4 .. x16) | Division | Octave span (1 .. 4) |
| Green | Draw / erase along x (tilt on: EDGE) | Flip draw / erase | Move cursor x | Scale | Root key and octave (C-4 to B+4; a key sets it) |
| White | Draw / erase up/down (tilt on: SLICK) | Tilt on / off | Move cursor y | TIME amount | X offset |
| Red | Right: hold on, left: off | Hold (start / stop), draw page only | Play: forward (right), ping-pong, backward (left) | PITCH amount | Bars (1, 2, 4) |

- Shift: hold it, or tap it (press and let go within a quarter second) to keep the Shift layer on until the next tap.
  The pushes ignore the latch, leaving the page turns it off, and the OP-1's own Shift shortcuts still need Shift held.
- The header names the pushes: QUANTIZE (blue), ERASE (green), TILT (white); each lights up while it's on, and ERASE
  sweeps a light back and forth while erasing.
- Tilt (white's push): tilting the OP-1 moves the cursor downhill, like a marble, drawing smooth lines (or erasing,
  with erase on); with Shift it only moves. Level is however you hold it when tilt comes on, or when you come back to
  the Draw Page, and under 3 degrees nothing moves. While tilt is on, white sets SLICK, how fast it slides (1 to 9,
  4 to start), green sets EDGE, what happens at the canvas's edge: STOP (it stops there), ROLL (right: round to the
  other side) or BOING (left: it bounces, each bounce smaller). Both are saved, the same for synth and drums. A shake
  doesn't clear while tilt is on.

- The eraser is 8 x 8 and removes any part of any line it passes over; cutting through a line splits it in two.
- Hold green + a key: the cursor jumps along x (keys 1–16 sixteenths, keys 17–24 eighths).
- Hold white + a key, or a key alone: the cursor jumps to that note's height (3 octaves on screen).
- When a 7th note starts, the oldest stops, but never the highest or lowest line; a cut line waits for its next gap.
- A new note sounds only when the pitch changes. At 100 % TIME and PITCH each change gets a fresh attack; below that
  notes overlap (legato), so a synth with glide slides between them.
- Below 100 % PITCH the pitch glides (as the prototype); with no pitch bend for sequencers it steps through the
  semitones between. The screen shows the same glide.
- Shake the OP-1 to clear the drawing, reset the quantize page to its defaults and put the cursor back at the far left, halfway up (not while tilt is on).
- Hold and the tape: STOP lets go of hold. While holding, PLAY (the tape starting, or PLAY again while it plays)
  starts the drawing again from its top, so it runs with the tape.
- Off the Sketch+ page, as stock Sketch: a key plays the sequence from the top while held, transposed by its
  distance from the root key in scale steps, so it stays in the Sketch+ scale (keys off the scale snap down).
  Releasing the last key stops it unless hold is on.
- Labels use the OP-1's own font (the firmware's text objects; no font data is included).
- All lines share up to 512 points. Up to 16 tracks: past that, more lines share tracks where they are quiet.
- A new install opens on a hand-drawn SKETCH+ (synth and drums each); a shake clears it, and that saves.

## Known limits

- Plays whole semitones: the kennel SDK has no pitch-bend service for sequencers, so free drawing is stepped rather
  than a smooth sweep. A core service would be needed for that.
- Stock Sketch is unchanged; Sketch+ is a separate sequencer.

## Build

Needs the hundekraft 3.3.1 source/SDK and a Blackfin cross compiler (bfin-elf GCC 13.3.0, binutils 2.40 used here).

```sh
cp -r sketchplus <hundekraft-source>/ext/kennel/synth_sdk/plugins/
cd <hundekraft-source>/ext/kennel
python3 tools/kennel/pack.py synth_sdk/plugins/sketchplus -o build/sketchplus.knl
```

`toolchain/build.sh` builds the compiler from the GCC and binutils sources (Linux); `toolchain/build-mac.sh` does the same on macOS. That toolchain packs hundekraft's own
QUANT byte-identical to the shipped `content_quant.knl`.

Host tests of the model (no OP-1 needed): `cd test && cc -I../sketchplus sk_test.c ../sketchplus/sk_model.c -o sk_test && ./sk_test`. `test/latch_test.c` runs the plugin's own input and screen code (its build line is at its top).

`prototype/sketchplus.html` is the browser prototype the design came from.

## License

GPL-3.0-or-later with the OP-1 firmware permission, as kennel (see hundekraft's LICENSE and NOTICE). Built on
hundekraft's kennel SDK; structure modelled on its QUANT sequencer. Not affiliated with Teenage Engineering.
