<p align="center">
  <img src="media/banner.gif" alt="Sketch+, the OP-1 Sketch sequencer fixed to reach its true potential: the Quantize Page pulling lines onto the grid, the playhead ping-ponging, then a line drawn by tilting" width="100%">
</p>

<p align="center">
  <a href="https://github.com/lessavyfav/sketchplus/releases/latest"><img alt="Latest release" src="https://img.shields.io/github/v/release/lessavyfav/sketchplus?style=flat-square&label=release&color=698EFF"></a>
  <img alt="Original OP-1 with hundekraft 3.3.1 or newer" src="https://img.shields.io/badge/OP--1-hundekraft_3.3.1+-00ED95?style=flat-square">
  <a href="LICENSE"><img alt="License: GPL-3.0" src="https://img.shields.io/badge/license-GPL--3.0-E8E8EE?style=flat-square"></a>
</p>

<h3 align="center">A free-form drawn sequencer for the original OP-1</h3>

<p align="center">
  Draw any number of lines with the knobs, or by tilting the OP-1. They play as you drew them.<br>
  A quantizer pulls them onto the beat and into a scale, as far as you like,<br>
  and turning it back down brings the drawing back untouched. Shake it and the drawing warps like ink on liquid.
</p>

<p align="center">
  A sequencer plugin by <a href="https://github.com/lessavyfav">lessavyfav</a>, after the OP-1's stock Sketch sequencer.<br>
  For the original OP-1 with <a href="https://hundekraft.github.io/op1-workshop/">hundekraft</a> 3.3.1 or newer.
</p>

<p align="center">
  <a href="https://github.com/lessavyfav/sketchplus/releases/latest/download/sketchplus.knl"><img alt="Download sketchplus.knl" src="https://img.shields.io/badge/download-sketchplus.knl-FF5B37?style=for-the-badge"></a>
  &nbsp;
  <a href="https://github.com/lessavyfav/sketchplus/releases/latest/download/sketchplus-manual.pdf"><img alt="Download the manual (PDF)" src="https://img.shields.io/badge/manual-PDF-698EFF?style=for-the-badge"></a>
</p>

<br>

<table>
  <tr>
    <td width="50%" valign="top">
      <img src="media/quantize.gif" alt="The Quantize Page: TIME and PITCH turned up together from 0 to 100 % pull three lines onto the grid, then back down">
      <p><b>Quantize, as far as you like.</b> TIME pulls the lines onto the beat, PITCH into the scale, from 0 to 100 % and back. What you drew is never lost.</p>
    </td>
    <td width="50%" valign="top">
      <img src="media/tilt.gif" alt="A wandering, looping line drawn by tilting the OP-1, wrapping round the edges with EDGE on ROLL">
      <p><b>Tilt to draw.</b> Push white and tilt the OP-1: the cursor rolls downhill like a marble. Here EDGE is on ROLL, so the line wraps round the canvas.</p>
    </td>
  </tr>
  <tr>
    <td width="50%" valign="top">
      <img src="media/playmodes.gif" alt="The fully quantized lines held, the playhead ping-ponging, the Shift row reading PLAY PING">
      <p><b>Play modes.</b> Forward, backward or ping-pong, on Shift + orange. Here the fully quantized lines ping-pong.</p>
    </td>
    <td width="50%" valign="top">
      <img src="media/scales.gif" alt="The tilted drawing, fully quantized, as the scale changes through ten of them">
      <p><b>11 scales.</b> The tilted drawing, fully quantized, through chromatic, major, minor, dorian, mixolydian, harmonic minor, both pentatonics, blues and whole tone. And INT follows the OP-1's own key and scale.</p>
    </td>
  </tr>
</table>

## Install

1. Download [`sketchplus.knl`](https://github.com/lessavyfav/sketchplus/releases/latest/download/sketchplus.knl) (the latest build is also in this repo: [`sketchplus.knl`](sketchplus.knl)).
2. In the [hundekraft workshop](https://hundekraft.github.io/op1-workshop/), add it under **Your plugins**, press **Review changes** and send it to the OP-1. Then press **T1** on the OP-1.
3. Press Shift + **seq**, turn blue to **sketchplus**, then press **seq**.

It needs an original OP-1 running hundekraft 3.3.1 or newer. The first time, a hand-drawn SKETCH+ is waiting on the Draw Page: shake the OP-1 hard to clear it.

## The knobs

**The Draw Page**

| | 🔵 blue | 🟢 green | ⚪ white | 🟠 orange |
|---|---|---|---|---|
| **Turn** | Quantize Page | Draw X | Draw Y | Hold |
| **Shift + turn** | Speed | Move X | Move Y | Play direction |
| **Push** | Quantize Page | Erase / draw | Tilt on / off | Hold |
| **Tilt on: turn** | | Edge | Slick | |
| **Hold + key** | | Jump to a beat | Jump to a note | |

**The Quantize Page**

| | 🔵 blue | 🟢 green | ⚪ white | 🟠 orange |
|---|---|---|---|---|
| **Turn** | Division | Scale | Time | Pitch |
| **Shift + turn** | Octaves | Root | Offset | Bars |
| **Push** | Draw Page | | Time 0 / 100 % | Pitch 0 / 100 % |

Shift works held, or tap it to keep the Shift row on until you tap it again. It doesn't change a push.

## Tilt

Push white for **TILT**, then tilt the OP-1: the cursor rolls downhill and draws as it goes. Level is however you hold the OP-1 when tilt comes on, and small tilts do nothing, so it stays put while you hold it still. With erase on it erases as it rolls; with Shift it only moves, so hold or tap Shift, push white and tilt the cursor somewhere new without drawing. Shaking does nothing while tilt is on.

- **EDGE** (green): what it does at the edge of the drawing. **STOP** holds it there, **ROLL** (right) brings it round to the other side, **BOING** (left) bounces it back.
- **SLICK** (white): how fast it slides, 1 to 9. It starts at 4: the slicker, the quicker.

<p align="center">
  <img src="media/edge.gif" alt="EDGE: ROLL takes a line off the right edge and back in on the left, then BOING bounces one off the bottom" width="480"><br>
  <sub>EDGE: ROLL, then BOING.</sub>
</p>

## Shake

<p align="center">
  <img src="media/shake.gif" alt="The SKETCH+ drawing shaken: it warps, pours toward the lower right with the OP-1 tilted, ERASE half fills red and drains, then fills and the drawing clears" width="480"><br>
  <sub>A shake, a tilted shake, a short hard shake, then a second of hard shaking.</sub>
</p>

The drawing floats on a dish of thick liquid. A clear shake, back and forth a few times, starts it sloshing: it stretches and swirls with the shake and stays as the liquid leaves it. Keep going more gently to shape it subtly, or harder for more; pulled too far, a line tears. Let up and a second later the shake is over, and nothing moves the drawing until the next clear shake. Tilting it, knocks and picking it up never start one.

- **Pour:** shake it tilted and the drawing pours toward the side or corner you tip down.
- **Erase:** shake it hard. ERASE fills red letter by letter and the drawing fades; about a second of it clears the drawing and resets the Quantize Page. Let up before it's full and it drains away. Or flick the top edge up or down to upright mid-shake: it pours out at once.

## Playing it

- **Hold:** push or turn orange on the Draw Page and the drawing loops. STOP lets go. While it holds, **PLAY** starts the drawing again from its top with the tape, and so does pressing PLAY again while the tape plays.
- **Keys:** away from the Sketch+ page, hold a key to play the drawing, transposed in the Sketch+ scale, as in the stock Sketch.
- **Quantize Page pushes:** push white to snap TIME between 0 and 100 %, orange for PITCH.
- **Voices:** up to six notes at once, from as many lines as you like.

## Good to know

- Synth and drums each keep their own drawing and settings, and they stay after a restart.
- A drawing holds up to 512 points across all its lines.
- Sketch+ plays whole semitones: a sequencer has no pitch bend, so a free line steps through the notes rather than sweeping.
- The stock Sketch sequencer is unchanged; Sketch+ is a separate one.

## More

- **The manual:** download [the PDF](https://github.com/lessavyfav/sketchplus/releases/latest/download/sketchplus-manual.pdf), and the same text is in [MANUAL.md](MANUAL.md).
- **Building it and the tests:** [DEVELOPING.md](DEVELOPING.md).

## License

GPL-3.0-or-later with the OP-1 firmware permission, as hundekraft's kennel (see [LICENSE](LICENSE) and [NOTICE](NOTICE)). By lessavyfav. Built on hundekraft's kennel SDK, with its structure modelled on its QUANT sequencer, after the OP-1's stock Sketch sequencer by Teenage Engineering. Not affiliated with Teenage Engineering or hundekraft.
