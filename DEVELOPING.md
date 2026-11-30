# Developing Sketch+

The plugin's source is in `sketchplus/`: `sk_model.c` / `.h` (the drawing, the tracks, the quantizer, tilt, saving) and `sketchplus.c` (the sequencer type, its input, the screen). The user manual is [MANUAL.md](MANUAL.md); its page and PDF are built in `manual/`.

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
cd test && cc -I../sketchplus sk_test.c ../sketchplus/sk_model.c -o sk_test && ./sk_test
```

`test/latch_test.c` runs the plugin's own input and screen code (its build line is at its top).

## Screens, the manual and these pages

`test/preview.c` writes a frame of the plugin's own screen code as lines and text; `test/opfont_render.py` draws it with the OP-1's own font, read at render time from your firmware's `opfont.svg` (it is never copied into this repository). `manual/make_page.py --font <opfont.svg> --pdf` renders the manual's screens and prints its PDF with Chrome. The README's banner and GIFs in `media/` come from the same renders (`test/readme_gifs.py`, `test/readme_banner.py`).

## Known limits

- Plays whole semitones: the kennel SDK has no pitch-bend service for sequencers, so free drawing is stepped rather than a smooth sweep. A core service would be needed for that.
- Stock Sketch is unchanged; Sketch+ is a separate sequencer.

`prototype/sketchplus.html` is the browser prototype the design came from.
