# Changelog

## 0.46
- Under load the playhead steps on the 16th notes, so the steps are even and on the beat (Tim on 0.45: "the bar occasionally freezes then catches up"; his pick: "Step on 16ths"). 0.45 held it for 200 ms but cut the hold short whenever anything else on the page changed, so the steps came out uneven. Now another change redraws the dots but leaves the playhead on its 16th. Under normal load the playhead glides every frame, the same as 0.45.
- Timing build: `build/cpu/sketchplus.knl`, version "0.46 cpu", with the same readout as 0.45 cpu. Not for release.

## 0.45
- Lighter when the OP-1 is overloaded (Tim's busy scene: 1-12 fps): while the core's frame governor is on, the playhead and its dots move in steps, 5 a second, and the frames between show the same picture, so the core skips them and nothing is put back. Under normal load the playhead moves every frame as before, and any change on the page shows at once.
- Why: putting the kept picture back costs ~105-112 cycles a store on the OP-1 (0.44 cpu2's photos), ~525k a frame, about 85 % of the page's work.
- Timing build: `build/cpu/sketchplus.knl`, version "0.45 cpu": the readout is "<cycles a store> <rest of the frame>K", the least of the last 32 frames that put the picture back (0.44 cpu2's). Not for release.

## 0.44
- Lighter while it plays, the same picture and notes (Tim's busy scene: Sketch+ held playing with Heaven's Gates and Woof): once nothing in the page but the playhead moves, a frame no longer checks the whole page call by call. A short hash of what the page is drawn from (the drawing, its settings, the page, the shake, the OP-1's key) says it's unchanged, and the kept picture goes back without walking its calls.
- The kept picture goes back two pixels at a time (half the writes to the screen's memory).
- The player works out the scale's rows and degrees only when the scale, OCTAVES, ROOT or the OP-1's key changes, not every tick; the OP-1's key is still read every tick, as before.
- Timing build: `build/cpu/sketchplus.knl`, version "0.44 cpu", under Sketch+'s own name (it replaces Sketch+ and shares its saved drawings). It times the frame in short laps and leaves out any an audio block came in, so the readout is Sketch+'s own work (0.43's could show half a second); each number is at most 4 characters ("big" from a million). Not for release.
- For builders: host builds still run the skipped check and count any frame where it would have differed (`REUSE n bad m` with `SK_COUNT`; `SK_BADLOG`). `sk_swap` counts swaps (`gen`) for the hash.

## 0.43
- Lighter while you edit, the same picture: drawing, erasing, moving the cursor or turning on the Draw Page now redraws only what changed (the end of the line, the cursor, the header), 12-59 drawing calls a frame instead of 119-321. A turn on the Quantize Page still redraws the window (the grid's shade and every track change), but each straight line in it no longer does three slow divisions (about 600-770 fewer a frame).
- Fewer slow divisions left in a frame: ERASE's letters, the grid's shade and step sizes, the shake's fade, OFFSET's value, the egg's pen and the playhead's dots now divide unsigned (a multiply) or only when their inputs change.
- The player's maths without slow divisions on a plain tick: the place in the loop and the column step on from the last tick, the loop's length is a table, the glide's step is kept until its settings change, and a held key's transposition divides by a constant. Every note is the same as 0.41's. ROOT's label works out its note and octave the same way.
- A timing build for measuring on the OP-1: `skcpu.knl` (and `skcpu41.knl`, the same readout on 0.41) shows the screen's cycles a frame in thousands where the title sits, the last second's peak and the peak since the page last changed. Not for release.
- For builders: the still part's signature is a chain, one link a call, and a picture can be kept part way through it (after its first k calls); the still part draws its steadiest parts first. `line_min` is sq_linemin with the panel's units from tables, and long lines are cut into pieces without a division a piece. `test/screen_same.py` adds editing runs (`SK_TURN`) and other panels (`panels`); the preview's stand-in rasterizer now follows the panel's scale and rows.

## 0.42
- Lighter on the OP-1, the same picture: while it plays, only the playhead and its dots are drawn. The rest of the page is kept once it has stayed the same for three frames and put back as pixels, so a playing frame is 9 drawing calls instead of 187-641, and a still page none. Anything that changes (a turn, the cursor, drawing, the erase light) draws it afresh at once.
- Full redraws do less work too: heights come from a table, one-piece lines skip their divisions, the grid counts its steps instead of dividing, and what each track shows is worked out only when what it depends on changes.
- For builders: the still part (`still_part`, drawn or hashed dry) and its keep / put in `sketchplus.c`, after Heaven's Gates 0.47. `test/screen_same.py` compares two preview builds: drawing calls, or pixel hashes over 12- and 200-frame runs with record frames and an edit mid-run.

## 0.41
- Easier to read (Tim, for every plugin): dim text and labels are 65 % of their bright colour, as on Heaven's Gates 0.43. QUANTIZE, ERASE, TILT and <PUSH in the header, QUANT and HOLD off, and ROOT while following INT. The old ones (about 40 %) were too dark to read.
- While erasing, ERASE's letters rest in that same dim and the light sweeping them is full green (Tim: the dim should be consistent; 0.40's resting letters would have been darker than ERASE off).

## 0.40
- Faster, same notes: the player works out the scale once a tick instead of once a line, without the slow divisions, and the Quantize Page draws its lines with far less work. Every note is the same as 0.39's (checked over random drawings and settings).
- For builders: `sk_qz` holds the scale's rows, degrees and root; `divc` divides by a constant as a multiply. `test/speed_sum.c` compares two builds.

## 0.39
- Quantize Page pushes (Tim: most of the time he wants to see the extremes): a quick push of white snaps TIME to 100, or from 100 back to 0, and a quick push of orange does the same for PITCH. Turning still sets them in steps of 2. Shift doesn't change the push. Hold stays on orange's push on the Draw Page only (on the Quantize Page it did nothing before).
- For builders: `sk_quant_snap` in the model; tap() hands the Quantize Page's pushes to it. `test/sk_test.c` and `test/latch_test.c` check 0 and 37 snapping to 100 and 100 to 0 for both, green's push doing nothing, Shift the same, turning still in steps, and white / orange back to tilt / hold on the Draw Page.

## 0.38
- A stronger sideways pour (Tim): in a shake, tilting the left or right side down now pours the drawing 3 x as fast as tilting the top edge up or down. The canvas is nearly 4 x as wide as it's tall, so sideways read as faint before.
- Flick it out (Tim): mid-shake (or just after), a quick flick of the top edge up or down to upright and straight back now pours the drawing out at once, ERASE flashing red; 0.37 only caught it held past 65 degrees. It counts once the screen is near upright: tipped past about 53 degrees with gravity barely through the screen (under about 0.55 g), on a 2-frame reading. A hard up-down shake held flat never counts, and nor does tipping it sideways.
- For builders: FL_POUR_X 3 in the model; TIP_OUT 13100 with TIP_FLAT 9000 on 2-frame averages of the chip's Y and Z. `test/latch_test.c` checks a 0.2 s flick down to 90 degrees and back mid-shake pouring it out, a 0.9 g up-down shake held flat neither pouring it out nor filling ERASE, and tipping sideways to 90 degrees mid-shake not pouring it out; `test/sk_test.c` the sideways pour about 3 x the up-down one.

## 0.37
- Only clear shakes, with hysteresis (Tim on the OP-1: small tilts deformed it, and once it started shaking it never stopped, so it kept mushing around). On Tim's 1 to 10 scale, 10 erasing: a clear shake at 5 or more (swings back and forth of about 1 g peak to peak, 4 of them close together) starts a shake; then it stays a shake while you keep shaking at 3 or more (about 0.6 g peak to peak), so shaking more gently, between 3 and 5, is how to shape it subtly; under 3 for a second and the shake is over, and nothing moves the drawing until the next clear shake: it stays as you left it. A tilt goes one way, so tilting it, however far, never starts one, and neither do slow rocking, a knock or handling it. The liquid moves, and a tilted shake pours, only in a shake.
- Gentler shaking shapes it more subtly: past the yield (about 0.12 g, up from 0.09) the push grows as the 1.5 power of the shake, the same as before at a firm shake, so a gentle shake in a shake moves it well under half as much as a firm one.
- Pour it out (Tim): while shaking, or just after, tip the OP-1 up or down toward upright (past about 65 degrees) and the drawing pours out, erased at once, ERASE flashing red. Held upright without shaking, nothing happens. The hard-shake erase, filling ERASE red, is as before.
- For builders: the jolt count (LQ_JOLT / LQ_HITS) is gone. The plugin finds swings peak to peak on the raw reading, each axis (`swung`: the reading coming back from its last extreme by so much), so gravity and a slow average don't skew them (a shake's first swing would: a 0.6 g shake read +0.54 / -0.61 g past the 16-frame average): SH_SWINGS (4) swings back of SH_ENGAGE (16000) each within SH_GAP (18) frames start a shake; a swing back of SH_STAY (10000) keeps it; SH_HOLD (60) frames without one end it. The push past FL_DEAD (2000) is m x sqrt(m / FL_REF), FL_REF 11000. TIP_OUT (14850, ~65 degrees) on a 4-frame average of the chip's Y, within TIP_AFTER (45) frames of a shake, clears as the full erase meter does. `host_shaking()` (host builds) tells the tests and the preview whether it's in a shake. `test/latch_test.c` checks a clear 0.6 g shake starting one within half a second, a gentle one (0.45 g) alone not, gentle shaking keeping one going for 3 s and shaping it, under 3 for a second ending it (then gentle alone moves nothing), gentle (0.4 g) shaping it well under half as much as firm (0.8 g), rocking 20 degrees and one 45-degree tilt doing nothing, tipping up mid-shake pouring it out at once, upright without a shake and a 45-degree tip after one doing nothing. The preview's hyst and tipout scenes show them.

## 0.36
- Shaping stays (Tim on the OP-1: 0.35 was too springy, his shaping came bouncing back): nothing pulls the liquid back any more. It's thicker and barely coasts, so the drawing stays where the shake leaves it. Below about 0.09 g it doesn't flow at all, so a flick moves it and the gentler stop after doesn't move it back: flick and shake to shape it.
- A shake counts from 4 jolts of about 0.15 g close together (Tim: higher; 0.35 took 3 of 0.07 g), so handling the OP-1 doesn't start the liquid.
- Range against usefulness (Tim): a firm shake (about 0.9 g) is as far as the liquid goes, and past that shaking erases. ERASE starts filling at about 0.5 g between frames (was 0.6), so a firm shake never fills it and a harder one clears in about a second, ERASE filling red as before.
- For builders: the model's slosh back (`dx` / `dy`, FL_SPRING) is gone; FL_DRAG 4, FL_PUSH 18 (shakes about as strong as 0.35). The plugin's dead zone (FL_DEAD 1500) is the yield; pushes are capped at FL_CAP (~0.9 g); LQ_JOLT 2400, LQ_HITS 4; SHAKE_JOLT 8000. Measured on the default drawing: a sharp flick (0.8 g for 3 frames, then the stop) moves it about 18 units and it stays; with 0.35's spring it moved under 1. `test/latch_test.c` checks a handling wobble (0.2 g) doing nothing, the drawing staying where a shake leaves it, gentle (0.35 g) and firm (0.8 g) differing, two seconds of a firm shake never filling ERASE, and a harder one (1.2 g) clearing; `test/sk_test.c` that it settles quickly and stays.

## 0.35
- Shift + push (Tim): with Shift held or latched, white's push still turns tilt on and off, and green's erase, so you can hold Shift, turn tilt on and tilt the cursor to a new place without drawing. 0.34 ignored those pushes with Shift, and the cursor's first spot was left as a dot.
- Shake the liquid (Tim: like drawing on a dish of thick liquid and shaking it): a medium shake sloshes the drawing about and warps it in smooth waves, with a little inertia: it lags the shake, coasts a moment after, sloshes part of the way back and settles where the liquid leaves it. The middle moves most and the walls (the canvas's edges) hold the liquid by them, and it moves unevenly, so the drawing stretches, squashes and swirls rather than sliding as a whole; the harder and longer you shake, the more it warps. It's thick (Tim: gentle and firm shakes should differ): a gentle shake only wobbles it and it mostly comes back, a medium one leaves it warped, a firm one warps it hard and can tear it, each step up moving it about twice as far. Stretched too far, a line tears there and the pieces drift apart (Tim: the drawing can break apart). Long strokes get points along them when it starts, so they curve rather than staying straight between their ends; that never takes a drawing past 384 of its 512 points. Shaken tilted, gravity pours it downhill too (Tim: tilt toward a corner and shake to pour and stretch it that way), gently, up to about 8 units a second at 20 degrees, and that stays; shaking loosens it, so a gentle tilted shake creeps and a firm one pours. Holding the OP-1 tilted without shaking, one knock, or picking it up does nothing; a shake through the screen does nothing. Nothing goes past the edges.
- Erasing by shaking is on purpose now (Tim: it should be clear when a shake is an erase shake, so it's expected and never an accident): a hard shake fills ERASE in the header letter by letter in red, and the drawing fades as it fills; about a second of hard shaking fills it and clears the drawing (and resets the Quantize Page, as before), ERASE staying red while you keep shaking and a moment after. Let up before it's full and it drains away, nothing lost. A medium shake never fills it. Tilt mode: no sloshing, no clearing.
- For builders: the model's `sk_fluid` keeps the flow on a 33 x 9 grid with walls: each frame `sk_fluid_step` pushes it (unevenly: a slow field drifting over the dish, with a little sideways swirl), pulls each grid point toward its neighbours (thickness), toward rest (the slosh back, ~1.8 Hz) and slows it (drag); the points ride it at 1/256 of a column and a height, so slow drifts add up, and a segment stretched past 3.5 to 5 x its length and 10 units longer tears (lone points torn off go when it settles). The plugin pushes with the reading less its 16-frame average (movement, not a held tilt) once a shake has begun (3 jolts over ~0.07 g, each within 15 frames of the last) and while they keep coming, and pours with its 32-frame average along the screen (gravity: past 3 degrees, eased in and out over 16 frames, carried without the slosh back, slower by the walls), in full from a shake averaging ~0.37 g and less below; then it coasts. Thickness is the model's push (1/25 of the push in 1/16384 g a frame, in 1/256 units): measured on the default drawing, 0.15 / 0.3 / 0.5 / 0.7 / 0.9 g up-down shakes move it on average 1 / 3 / 5 / 9 / 14 units, tearing only from about 0.7 g. Points along strokes are split to the nearest of 8 units, so a stroke already split isn't split again on the next shake. The erase meter counts frames with a jolt over ~0.6 g (the X + Y + Z change between frames; a medium shake reaches about half), 24 to clear, and drains a frame a frame 8 frames after the last; while it's above 0 the header's ERASE letters fill in orange (5 more text slots) and the lines dim toward 30 %. The numbers are first guesses, to tune on the OP-1. `test/sk_test.c` checks a push (the middle most, by the walls least, smoothly; points added along strokes), the coast, the slosh back and settling, a shake leaving it warped, the walls, tearing (no lone points), a line drawn while it flows, and the budget; `test/latch_test.c` Shift + push for tilt and erase, knocks, a held tilt and a shake through the screen doing nothing, a medium shake warping it without clearing, tilt mode, a tilted shake pouring downhill, a gentle shake moving it a little and a firm one more than twice that, a gentle tilted shake pouring less than a firm one, and the erase meter (one hard jolt lights E, it drains, a short burst doesn't clear, a second of hard shaking does with ERASE all red, then it goes back). `test/sk_test.c` also checks a tilted shake pouring and staying, a flat one not, and five more shakes adding no points. The preview's liquid scene runs the plugin's frames on a scripted shake: flat, tilted toward a corner, a short hard burst, a full hard shake; its slosh scene, one up-down shake of argv 8 % g.

## 0.34
- INT (Tim): a new SCALE at the left end, past CHROM (MAJOR is still where it starts). With INT, Sketch+ quantizes to the OP-1's own key and scale, as hundekraft's Scale sets it (or Chord, when Scale is off), and follows it live: change the OP-1's scale while it plays and the drawing goes with it. PITCH still takes it there from 0 to 100 %, and a key off the page still transposes the playback, in the OP-1's scale. While following, ROOT (Shift + green) shows the OP-1's root, dimmed, and doesn't change. With neither Scale nor Chord on there's nothing to follow: INT plays every note, from Sketch+'s own ROOT, which turns as usual.
- Saved as scale 10, so a drawing saved with INT doesn't load in 0.33 or older.
- For builders: the player reads `op1_harmony_context` (exported from hundekraft 3.3.1) every tick, frame, turn and key into one word the model reads (`sk_set_harmony`, `sk_follows`). `test/sk_test.c` checks INT's place in the order, the chromatic fallback, following D major at 100 % PITCH, a key's transposition staying in it, a live change to A minor, the locked root and saving; `test/latch_test.c` the same through the plugin's frames and turns. The preview has a quant-int scene.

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
