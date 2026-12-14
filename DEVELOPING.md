# Developing Sketch+

The plugin's source is in `sketchplus/`: `sk_model.c` / `.h` (the drawing, the tracks, the quantizer, tilt, the shaking liquid, saving) and `sketchplus.c` (the sequencer type, its input, the shake detector, the screen). The latest build is committed at the repository's root as `sketchplus.knl`, replaced with each release. The user manual is [MANUAL.md](MANUAL.md); its page and PDF are built in `manual/`.

## Build

Needs the hundekraft 3.3.1 source/SDK and a Blackfin cross compiler (bfin-elf GCC 13.3.0, binutils 2.40 used here).

```sh
cp -r sketchplus <hundekraft-source>/ext/kennel/synth_sdk/plugins/
cd <hundekraft-source>/ext/kennel
python3 tools/kennel/pack.py synth_sdk/plugins/sketchplus -o build/sketchplus.knl
```

`toolchain/build.sh` builds the compiler from the GCC and binutils sources (Linux); `toolchain/build-mac.sh` does the same on macOS. That toolchain packs hundekraft's own QUANT byte-identical to the shipped `content_quant.knl`.

## Tests

Host tests of the model (no OP-1 needed):

```sh
cd test && cc -I../sketchplus sk_test.c ../sketchplus/sk_model.c -lm -o sk_test && ./sk_test
```

`test/latch_test.c` runs the plugin's own input and screen code, fed a scripted accelerometer for tilt and shaking (its build line is at its top).

`test/speed_sum.c` checks a speed change is exact: every note-on and note-off and what the screen shows, old build against new, over random drawings and settings (build line at its top). Squeezed 2026-12-02: the scale's rows and degrees are worked out once a tick (and once a line on the QUANTIZE page, not once a column), and the divisions by constants go unsigned, which GCC does as a multiply (a signed one calls libgcc, about 190 cycles). A tick's libgcc divisions: 8 + 3..4 a line before, 6 now.

## Screens, the manual and these pages

`test/preview.c` writes a frame of the plugin's own screen code as lines and text; `test/opfont_render.py` draws it with the OP-1's own font, read at render time from your firmware's `opfont.svg` (it is never copied into this repository). `manual/make_page.py --font <opfont.svg> --pdf` renders the manual's screens and prints its PDF with Chrome. The README's GIFs in `media/` come from the same renders (`test/readme_gifs.py`; `readme_gifs.py <font> <media> shake.gif` builds just one). The banner, `media/banner.gif`, is `test/readme_banner_montage.py <media> <out.gif>`: the card with its screen running quantize.gif, playmodes.gif, then tilt.gif (Tim: hard cuts, tilt last, quantizing is the heart); `test/readme_banner.py` made the old still one. A release's Drive images (hero, shift, the preview sheet) are `test/release_images.py <font> <out dir>`, after `make_page.py --font`. The preview's liquid, slosh, hyst, tipout and sideflick scenes run the plugin's own frames on a scripted shake.

**The screen's still part (0.42).** Everything but the playhead and its dots is the still part (`still_part` in `sketchplus.c`). Each frame it runs dry first: every line, text and the box are hashed (place, width, colour) instead of drawn, with the panel's scale, offset and rows, so the signature is exact by construction. When the same signature holds three frames running in a live frame (`op1_raster_live`), its lit pixels are kept as runs in `still[32768]` (64 KB, after Heaven's Gates 0.47); later frames with that signature put them back, feed it to `op1_screen_hash` and draw only the playhead (after the header and labels now: they never overlap). Refreshed every 90 frames; a picture over 32,768 words is drawn in full each frame. Anything time-based the still part shows (the ERASE sweep, the egg's progress, the shake's fade) is worked out once a frame before the dry run, so the dry run and the drawing always see the same step. What each track shows (`sk_shown`) is kept with every input it reads (`shown_of`, compared in full) and worked out again only when one changes.

**Partial keeps and cheaper lines (0.43).** The signature is a chain: `chain[i]` hashes the panel and the still part's first i calls (lines, texts, the label box). A frame whose first calls match the last three frames' keeps the raster part way through its drawing, right before the first call that changed (`keep_at`, at least `KEEP_MIN` 8 calls, kept again once `KEEP_MORE` 32 more stay the same); later frames whose chain still matches at that point put the picture back and draw only from there (`skip_to`). So the still part draws its steadiest parts first: the encoders' labels, then the window (grid, rows, lines, tracks, cursor), then the label box and the header, which stay after the cursor as before (the eraser at the top comes within a pixel of the header's capitals; the label box sits just under it). Drawing, erasing and moving then redraw only the end of the line, the cursor, the box and the header. `line_min` is the SDK's `sq_linemin` with the panel's units from tables (`UX` / `UY`, made when the scale or offset changes, as Woof 0.17's): a straight line was three libgcc divisions in `sq_unit`. `seg` counts its pieces up instead of dividing (two divisions a line, not two a piece).

`screen_same.py` also has `SK_TURN "knob,detents,shift;..."` runs (turns every frame: editing) and `panels` (the 376- and 320-row panels, `OP1_HOST_PANEL` b / a). The preview's stand-in rasterizer draws at the panel's scale and lays out pixels by `op1_panel_rows`, as R246's raster does (before 0.43 it always used the default panel's 400, which made any keep on the other panels look wrong).

**The player's step maths (0.43, after Chop And Punch's speed pass).** `sk_tick` calls `sk_play_x_step`: one tick on from its last call, the place in the loop steps by one and the column by a remainder, so a plain tick divides nothing; a jump, a new length or direction works them out anew. It is the player's own (one thread); the screen keeps `sk_play_x`. `sk_len` is a table filled once; the glide's step is kept with its steps, PITCH and length; `floordiv_deg` divides by the scale's degree count as a constant. `test/step_test.c` checks `sk_play_x_step` against `sk_play_x` over 20 million random ticks (steps, jumps, new BARS / SPEED / PLAY), every root's name and key against 0.42's formulas, and `floordiv_deg` against `floordiv`; speed_sum checks the notes.

**skcpu, the timing build (0.43).** `skcpu/skcpu.c` defines `SK_CPU` and includes `sketchplus.c` (as Chop And Punch's barcpu): id, store and symbols `skcpu` / `FEATURE_skcpu` / `SCREEN_skcpu`, so it runs beside Sketch+ with its own saved drawings. It reads `CYCLES` from after the art to the playhead's last dot and shows, in thousands, the peak of the last 32 frames and the peak since the page, mode, Shift, ERASE, TILT or HOLD changed, in the title's place (drawn after the still part, so the cache works as in Sketch+). Pack: copy `sketchplus/*.c *.h *.svg` and `skcpu/skcpu.c`, `skcpu/plugin.json` into `$K/synth_sdk/plugins/skcpu/`, pack to `build/skcpu.knl`, delete the copy. `build/skcpu41.knl` is the same readout patched onto a scratch copy of 0.41, for before / after photos (not kept as source).

**The timing build under Sketch+'s id (0.43, Tim 2026-12-13: "same name as the plugin so hundekraft just treats them as a version").** `cpu/cpu.c` defines `SK_CPU` and `SK_SAME_ID`: the same readout, with id, store and symbols `sketchplus`, so it replaces Sketch+ and shares its saved drawings (same store and format). Pack as skcpu, but with `cpu/cpu.c` and `cpu/plugin.json` into `$K/synth_sdk/plugins/sketchplus/`, to `build/cpu/sketchplus.knl`.

**Playing frames (0.44).** `in_sig` hashes what `still_part` reads: the drawing's points and settings, the tracks (by `s->gen`, which `sk_swap` bumps), page, playing, erase, tilt, muted, the frame's egg / fade / sweep, emeter, eflash, the OP-1's key (`sk_harmony_word`) and the panel. If it equals the last frame's, the dry run is skipped and last frame's chain stands for this frame's (`chain` points at `chain_prev` for the frame). When the whole still part is put back and nothing is to be kept (`still_k >= calls`), the real pass isn't run either. A host build still runs the dry run on every reused frame and counts any where the chain would have differed (`host_reuse_bad`; preview: `REUSE n bad m` with `SK_COUNT`, `SK_BADLOG=<file>` logs the scene). Anything new that `still_part` reads must go into `in_sig`. The kept runs are laid out on the raster's word parity (a `STILL_PAD` word before a run when needed), so `still_put` copies them a 32-bit word at a time. The player keeps `qz_of`'s result until the scale, OCT, root or `harmony` changes, and `sk_set_harmony` returns at once when its inputs are the same.

**The playhead under load (0.45).** While `op1_gfx_heavy()` is set (the core's frame governor), the playhead's column and its dots' heights are kept (`ph_x`, `ph_y`) and redrawn as they were until `PH_STEP_CYCLES` (200 ms) has passed, the mode changes or the still part's inputs change (`!reuse`). The frames between are the same picture, so the core skips them and nothing is put back (a store into the write-through framebuffer costs ~105-112 cycles on the OP-1). Not heavy: every frame afresh, the same calls as 0.44. Preview: `SK_HEAVY=1` (any value, even empty, counts as set).

**On the 16ths (0.46).** 0.45's 200 ms holds were cut short by any `!reuse` frame, so the steps were uneven on the OP-1 (Tim: "freezes then catches up"). Now, while heavy, the playhead stands on the 16th that's playing: `q = (pos - 1) / PH_16TH` (24 ticks, `udiv_c`; 16ths counted from the part's start) and `x = sk_play_x(d, q * PH_16TH)`. It's recomputed when `q` changes, the mode changes, the still part's inputs change (the dots, at the same x) or heavy turns on. `PH_STEP_CYCLES` and `ph_at` are gone. Preview (4 ticks a frame): under `SK_HEAVY` the picture changes every 6 frames, and an `SK_EDIT` keeps the boundaries.

**The timing build's clock (0.43 cpu, after Tim's photo "201466K 201466K", half a second).** One span from the frame's start to its end counted whatever cut into the screen's thread: every audio callback (a frame is longer than a block on the OP-1) and any stall. Now the frame is timed in laps (`LAP()`: one a draw call, a kept or put row, and the frame's few other steps), and a lap an audio block came in (counted by the feature's `.tick`, this build only) or one over 10 ms is left out. The readout is our own work, a lap or two short, plus the laps' own few cycles. Each number is at most 4 characters ("big" from a million). Its version text is "0.43 cpu". Host check: a scratch test includes `sketchplus.c` with SK_CPU and drives `host_cycles` and `cpu_tick`.

`test/screen_same.py <old preview> <new preview> [calls|pix|both|long]` proves a screen change exact over ~790 scenes: `calls` the call lists byte for byte, `pix` the stand-in rasterizer's pixel hash of every frame of 12-frame runs (plain, every third a record frame, an edit at frame 6), `long` 200-frame runs (past the 90-frame refresh). Preview env: `SK_FRAMES`, `SK_TPF` (ticks a frame), `SK_PIX`, `SK_REC n`, `SK_EDIT f`, `SK_STILL_OFF`, `SK_COUNT` (calls a frame and the cache's puts / keeps on stderr), and `SK_DIV`, `SK_BARS`, `SK_OCT`, `SK_SCALE`, `SK_SPEED`, `SK_OFF`. Build the old one from its source with the same `preview.c`.

## Known limits

- Plays whole semitones: the kennel SDK has no pitch-bend service for sequencers, so free drawing is stepped rather than a smooth sweep. A core service would be needed for that.
- Stock Sketch is unchanged; Sketch+ is a separate sequencer.

`prototype/sketchplus.html` is the browser prototype the design came from.
