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

## Known limits

- Plays whole semitones: the kennel SDK has no pitch-bend service for sequencers, so free drawing is stepped rather than a smooth sweep. A core service would be needed for that.
- Stock Sketch is unchanged; Sketch+ is a separate sequencer.

`prototype/sketchplus.html` is the browser prototype the design came from.
