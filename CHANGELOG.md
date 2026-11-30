# Changelog

## 0.33
- SLICK (Tim's name: the slicker a surface, the quicker things slide): with tilt on, turning white sets how fast tilting moves the cursor, 1 to 9, each step about 1.4 x. It starts at 4, Tim's pick on the OP-1 (about 11 s across the screen at 10 degrees, 3 s at 25). It's saved, one value for synth and drums, and a shake keeps it. With tilt off white draws along Y as always.
- EDGE (Tim): with tilt on, turning green sets what happens at the canvas's edge. STOP, the default, holds the cursor there. Right, ROLL: it goes round to the other side and keeps going (off the right, back in on the left at the same height; off the bottom, in at the top); the line lifts at the edge, so nothing is drawn across. Left, BOING: it bounces back, the tilt pulling it like gravity, each bounce smaller (back at 0.7 of the speed it hit with, the pull back like gravity reaching full tilt speed in a second: Tim asked for a bigger boing) until it rests against the edge, about 4 s; it never goes faster than the tilt itself, and while you keep tilting into the edge it lies still. Saved, the same for synth and drums. So with tilt on green and white both set tilt (EDGE, SLICK) instead of drawing.
- For builders: SLICK and EDGE are the 15th and 16th numbers of the saved header (a save from before them reads as 4 and STOP). `test/sk_test.c` checks their defaults, save and load, STOP, ROLL (round both ways, nothing drawn across, the same height) and BOING (smaller bounces, rest, no runaway, lies still pressed, rolls off when tilted away); `test/latch_test.c` that green and white set them for both modes without drawing. The preview has roll and boing scenes (argv 7: ms tilted).

## 0.32 (test build: tilt's speed still on white, to tune)
- PLAY again while the tape plays (Tim): the tape's head goes back to where it started, and now a held drawing starts again from its top with it. Shift + PLAY leaves it alone. Starting the tape restarts it once, as in 0.30.

## 0.31 (test build: tilt's speed still on white, to tune)
- Tilt runs downhill (Tim, on the OP-1): the left side higher sends the cursor right, the far edge lower sends it up. 0.30 had both ways backward.

## 0.30 (test build: tilt's speed is on a knob, to tune)
- Tilt (Tim): a quick push of white turns tilt on and off. Tilting the OP-1 moves the cursor like a marble rolling downhill, drawing smooth lines (or erasing, with erase on); with Shift it only moves. Level is however the OP-1 is held when tilt comes on, or when you come back to the Draw Page. Under 3 degrees nothing moves; past that it goes faster the more you tilt (about 8 s across the screen at 10 degrees, 2 s at 25). A straight tilt is one segment, and curves keep within half a unit of the path, so tilted lines use few points (a circle about 20). Erasing into a corner by tilt brings the corner's drawing too.
  - In tilt mode a shake doesn't clear.
  - The header reads SKETCH+ QUANTIZE ERASE TILT <PUSH (Tim's mockup); TILT lights up while it's on.
  - This test build: with tilt on, turning white sets its speed (1 to 9, 5 the start; each step about 1.4 x), shown under SPEED. Once Tim picks one it is fixed and white draws along Y again.
  - Which way the chip faces is a guess: if left and right or up and down come out the wrong way, it's a one-line fix.
- Erase is on green's push only now (white's is tilt), and ERASE in the header is all green.
- Hold and the tape (Tim): while holding, PLAY (the tape starting, also REC + PLAY) starts the drawing again from its top, so it runs with the tape. STOP still lets go of hold.
- For builders: turns (KeyHandler) and tilt (each screen frame) edit the drawing on different threads, so each edit takes a lock; a turn that comes in over a tilt edit is queued and applied by it. `test/sk_test.c` checks tilted lines (straight at any angle is one segment, a circle's points and how close they keep, doubling back, after a knob's line, Shift, erasing across a line, the egg, out of points) and the speed curve; `test/latch_test.c` drives tilt through the plugin's frames and accelerometer (level when it comes on, the dead zone, speed, one bend, no shake clear, Shift, the Quantize Page, the egg) and PLAY restarting a held part. The preview has tilt scenes.

## 0.29
- Fixed (Tim): with lots of separate lines, some never played. Sketch+ plays up to 16 tracks (each line is one, and one more each time it doubles back over itself), and everything past the 16th was dropped: silent, and gone from the screen once quantized. The SKETCH+ and the guy eggs need 36 and 38, so the H, the +, the pencil and much of the guy were lost; the riff (12) and the snake (15) fit, as do most hand drawings, with fewer, longer lines.
  - Now the rest still plays: each further stretch of a line shares a track with one that's quiet there, a time step or more away, so it's quantized on its own as if it had a track of its own (at very coarse divisions, 1/4 or 1/8 over one bar, it may be averaged with a neighbour in the same step instead).
  - Drawings that fit in 16 tracks play exactly as before.
- For builders: `test/sk_test.c` checks that every column of every egg is in the tracks at every division, bar count and offset, that 32 separate lines give 32 notes (also at 100 % TIME), and that 16 lines still get a track each. The preview has egg-q and egg-bl-q scenes (the egg, then the Quantize Page).

## 0.28
- The other three corner eggs (Tim). Erase into a corner and the drawing is replaced by that corner's, drawn in over half a second, as the top-left SKETCH+ does.
  - Top right: a riff hidden among decorations, traced from his photo of it on the OP-1. Its horizontal lines play F# F# D B, B, E, E, E G# G# A B (unquantized), each as long as he drew it. The vertical lines never sound, and the = sign's lower bar is a row of short verticals, so it stays quiet too.
  - Bottom left: the guy, lying back on one elbow, from Tim's freehand drawing walked onto the knobs' grid the way a hand turns them (one knob at a time, uneven steps, a little drift). No notes in particular.
  - Bottom right: the snake, rattle to head, knob-drawn the same way, with three wiggles. Its body edges carry Tim's intervals: at PITCH 100 % (root C) the narrow troughs play C + G and the wide crests G + E (bottom edge C to G, top edge G to E; any scale with C, E and G). At 0 % they wobble. The stripes are verticals and stay quiet.
- Fixed: a line starting at the left edge no longer leaves a dot at the right edge.
- For builders: `test/sk_test.c` plays the riff and checks its 12 notes, pitches and lengths at any offset, and checks the snake's intervals at its troughs and crests (MAJOR and CHROM). The preview has egg-tr, egg-bl and egg-br scenes, and its renderer now draws flat line ends, as the OP-1 does (the riff photo's free ends sit on the grid).

## 0.27
- A new install opens on a drawing (Tim's): SKETCH+ by hand, with a pencil for the "!", traced from his OP-1 photo onto the knob grid, wobbles and all. The cursor sits on the "!" dot. It loads only when there's no saved drawing, for synth and drums each. A shake clears it, and that empty drawing then saves like any other.
- A corner egg (Tim): erase into the top-left corner and the drawing is replaced by SKETCH+, drawn in over half a second along its lines as if by hand. Erasing and the cursor stay where they were. It draws again each time the eraser comes back into the corner.
- Fixed: Shift + red's PLAY ran the wrong way. Forward, the default, is now the right end; turning left goes to ping-pong, then backward.
- For builders: `test/sk_test.c` checks the drawing (on the grid, cursor, save and load, it plays), the egg (only while erasing, once per arrival, it replaces the drawing, where it lands at any offset) and PLAY's order. `test/latch_test.c` checks that a new install gets the drawing, a saved empty drawing stays empty, and the egg draws in over half a second through the screen. The preview has egg scenes.

## 0.26
- Shift can latch (Tim): a quick tap of Shift on the Sketch+ page turns its Shift layer on, another tap turns it off. Holding Shift works as before, and a hold never latches. The knob pushes ignore the latch, leaving the page turns it off, and the OP-1's own Shift shortcuts still need Shift held. On the Quantize Page, a key sets the root while latched too.
- For builders: `test/latch_test.c` tests the latch through the plugin's own input, turn, push and key paths.
- The manual, MANUAL.md, README and images catch up with 0.24 to 0.26 (still landscape A4): the new knobs in the maps, cards and tables, the header's QUANTIZE and ERASE, the Shift latch, and green / white + a key for the jumps.

## 0.25
- Fixed: drawing up along Y and then straight back down no longer undraws the line. A straight run only stretches while it keeps going the same way, as X already did.
- While erasing, a light sweeps ERASE in the header back and forth, a letter every 100 ms (Tim's GIF: the letters rest at about 58 % brightness, the lit one at 80 %).

## 0.24
- The knobs moved (Tim's layout). Draw Page: blue opens the Quantize Page (turn or push; a push comes back), green and white draw along X and Y, and a push on either switches erasing. Shift: blue speed, green and white move the cursor (in draw or erase mode), red play direction. Quantize Page + Shift: blue octaves, green root, white offset, red bars. Hold green + a key to jump along X, white + a key to jump to a note.
- The screen in Heaven's Gates' layout: SKETCH+ in white, then what the pushes do, bright while on (QUANTIZE in blue; ERASE in green and white letters, since either knob's push switches it) and <PUSH. The labels sit in Heaven's Gates' columns, in its box, with its dim colours.
- The manual is still 0.23's: it gets the new knobs after the hardware try.

## 0.23
- The manual, still 0.23 (a manual change doesn't move the version; the manual files are replaced): landscape A4 in
  Heaven's Gates' layout. A quick start with maps of both pages, then one section to a page:
  the Draw Page, lines and erasing, the Quantize Page, quantizing, playing it, good to know. A section that leans on a
  later one says so ("see ..."). The pages are always the Draw Page and the Quantize Page. Playing it has a
  transposing example in C major.
- The encoder row's text is smaller and evenly sized: names and values are both 11, with the value 15 below its name, as in Heaven's Gates (names were 12 and values 14). The two plugins now look alike.

## 0.22
- Fixed: shaking now also puts the cursor back at the far left, halfway up, where a new sketch starts. Speed and play direction still stay.
- For builders: `toolchain/build-mac.sh` builds the compiler on a Mac, and the screen preview has an after-a-shake scene.

## 0.21
- The drawing area is wider and centred: it starts at the text's left edge and leaves the same margin on the right.

## 0.20
- No boxes: QUANT and HOLD are full colour when on and dim when off. QUANT is on while TIME or PITCH is above 0 %. The encoder row is back where it was.
- Dim grey text (QUANT off, PUSH TO TOGGLE) is 20% brighter.

## 0.19
- The QUANT and HOLD boxes get as much room above and below the letters as at the sides, and the whole encoder row on every page sits 3 px lower to make room.

## 0.18
- PUSH TO TOGGLE sits one space after QUANTIZE.

## 0.17
- ROOT carries an octave: turning past B goes to C+1, below C to B-1, from C-4 to B+4. With ROOT showing (quantize page, Shift held), a key sets the root and its octave, counting the OP-1 octave.

## 0.16
- QUANT and HOLD are boxed like stock HOLD: bright when on, dim when off. The ON/OFF and PUSH hints are gone.
- Turning white on the draw page also opens QUANTIZE. The quantize page title adds a dim PUSH TO TOGGLE.

## 0.15
- Fixed: the drawing is now kept when the OP-1 is switched off and on. Saved points were longer than the firmware's saved text allows, so a drawing failed to load. Drawings saved by earlier versions can't be recovered.

## 0.14
- Shaking also resets the quantize page: 1/16, 1 bar, major, 3 octaves, root C, 0 % TIME and PITCH, no offset.

## 0.13
- An orange push holds only on the draw page. On the quantize page it does nothing.

## 0.12
- Turn orange right to hold, left to let go, as in the stock sequencers. A push still works too.
- The draw page shows a small grey PUSH under QUANT.

## 0.11
- Away from the Sketch+ page, holding a key plays the sequence and transposes it within the Sketch+ scale.

## 0.10
- New controls: a quick push of blue or green switches DRAW / ERASE; Shift + blue / green move the cursor; white push opens QUANTIZE; orange push holds; Shift + orange sets forward, backward or ping-pong.
- The cursor starts at the far left, halfway up. TIME and PITCH start at 0 %.

## 0.2 to 0.9
- First hardware runs. Several lines, the eraser, voice stealing, glide below 100 % PITCH, the stock font, a thinner grey look, and shake to clear.
