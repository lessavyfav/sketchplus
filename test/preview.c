/* writes the line list of one SKETCH+ frame: x0 y0 x1 y1 w r g b (Q10) per line */
#include <stdio.h>
#include <string.h>
#include "../sketchplus/sk_model.h"
#include "op1_plugin.h"                        /* -I $SDK */
#include "op1_feature_seq.h"
extern const op1_feature_t FEATURE_sketchplus;
extern uint32_t host_cycles;
int32_t host_bank = 0, host_drum_oct = 0; uint8_t host_shift = 0, host_sweep = 0;
int32_t host_screen = 0;                     /* the Shift latch's screen id (sketchplus.c) */
const char *host_row[2];                     /* no saved rows: a new install (the default drawing) */
extern sk_state bank[2];
extern int32_t host_harmony[4]; extern int host_harmony_on;   /* the OP-1's key for INT (defined below) */
extern int16_t host_xyz[3];                     /* the accelerometer (defined below) */
int host_shaking(void);                           /* the plugin's: in a shake now (0.37) */
extern const op1_screen_t SCREEN_sketchplus;
static FILE *out;
void host_line(void *r, const void *a, const void *b, int32_t w, const uint8_t *c)
{
    (void)r; const op1_pt *p = a, *q = b;
    fprintf(out, "%d %d %d %d %d %d %d %d\n", p->x, p->y, q->x, q->y, w, c[0], c[1], c[2]);
}
/* stubs for the core services sketchplus.c imports */
int op1_seq_note_on_quantized(int m, int n, int k, int v) { (void)m; (void)n; (void)k; (void)v; return 1; }
int op1_seq_note_on(int m, int n, int k, int v) { (void)m; (void)n; (void)k; (void)v; return 1; }
void op1_seq_note_off(int id) { (void)id; }
void op1_seq_position(int m, int c, int p) { (void)m; (void)c; (void)p; }
void op1_db_write(void *db, const char *sql) { (void)db; (void)sql; }
int main(int argc, char **argv)
{
    /* scene: argv[1] = page (draw|quant|start|shake), argv[2] = shift, argv[3] = time %, argv[4] = pitch % */
    const char *page = argc > 1 ? argv[1] : "draw";
    host_shift = argc > 2 ? (uint8_t)atoi(argv[2]) : 0;
    out = stdout;
    SCREEN_sketchplus.update(0, 16);   /* first call loads (sq_store_load is mocked away below) */
    sk_state *s = &bank[0];
    const int liquidsc = !strcmp(page, "liquid");   /* liquid: the default drawing, shaken by script (0.35) */
    const int sloshsc = !strcmp(page, "slosh");     /* slosh: the default drawing, one flat up-down shake of argv[8] % g */
    const int tipsc = !strcmp(page, "tipout");      /* tipout: tilts (nothing), a shake (warps), tipped up (pours out) */
    const int sidesc = !strcmp(page, "sideflick");  /* sideflick: tilted left and shaken (pours left), then a flick up (0.38) */
    const int hystsc = !strcmp(page, "hyst");       /* hyst: gentle alone (nothing), clear (starts), gentle (shapes), under 3 (over) */
    int dflt = strcmp(page, "default") == 0 || liquidsc || sloshsc || tipsc || hystsc || sidesc;    /* default: what a new install opens on (0.27) */
    if (!dflt) sk_clear(s);
    int start = strcmp(page, "start") == 0;   /* start: the state a new sketch opens in (sk_init), nothing drawn */
    int shaken = strcmp(page, "shake") == 0;  /* shake: the demo drawing with the cursor moved, then a shake */
    int egg = strncmp(page, "egg", 3) == 0;     /* egg: erasing up into the top-left corner, argv[7] ms later (0.27); */
    int egg_over = strncmp(page, "egg-over", 8) == 0;   /* egg-over: the same over the demo drawing */
    int tiltsc = strncmp(page, "tilt", 4) == 0;         /* tilt: tilt on, a looping line drawn by tilting (0.30) */
    int edgesc = !strcmp(page, "roll") ? SK_EDGE_ROLL + 1 : !strcmp(page, "boing") ? SK_EDGE_BOING + 1 : 0;   /* roll / boing:
                                                           * tilt on with that EDGE, tilted for argv[7] ms (0.33) */
    const int loopsc = !strcmp(page, "loops") ? 1 : !strcmp(page, "loops-q") ? 2 : 0;   /* loops: tilt with EDGE ROLL, a
                                                           * wandering hand that loops now and then, argv[7] ms; loops-q: all
                                                           * of it, then the Quantize Page with scale argv[8] (0.33) */
    if (!start && !dflt && !tiltsc && !edgesc && !loopsc && (!egg || egg_over)) {
    /* three overlapping lines, as in the prototype's demo */
    s->pen = 0; s->d.cx = 6; s->d.cy = 150;
    for (int x = 6; x <= 250; x += 4) { int y = 150 + (int)(50 * __builtin_sin(x / 256.0 * 3.14159 * 3)); sk_draw_to(s, x, y); s->d.cx = (uint8_t)x; s->d.cy = (uint8_t)y; }
    s->pen = 0; s->d.cx = 8; s->d.cy = 40;
    { int xs[] = { 56, 56, 112, 112, 184, 184, 240 }, ys[] = { 40, 70, 70, 30, 30, 58, 58 };
      for (int i = 0; i < 7; i++) { int x = i % 2 ? s->d.cx : xs[i], y = i % 2 ? ys[i] : s->d.cy; (void)y;
        sk_draw_to(s, xs[i], ys[i]); s->d.cx = (uint8_t)xs[i]; s->d.cy = (uint8_t)ys[i]; (void)x; } }
    s->pen = 0; s->d.cx = 232; s->d.cy = 120;
    { int xs[] = { 200, 172, 148 }, ys[] = { 100, 115, 90 };
      for (int i = 0; i < 3; i++) { sk_draw_to(s, xs[i], ys[i]); s->d.cx = (uint8_t)xs[i]; s->d.cy = (uint8_t)ys[i]; } }
    s->d.cx = 120; s->d.cy = 150;
    }
    if (shaken) { sk_shake(s); start = 1; }
    s->page = strcmp(page, "quant") == 0 || strcmp(page, "quant-int") == 0 ? SK_PAGE_QUANT : SK_PAGE_DRAW;
    if (!strcmp(page, "quant-int")) {                   /* quant-int: SCALE INT, the OP-1's Scale on D major (0.34) */
        s->d.scale = SK_SCALE_INT; host_harmony_on = 1; host_harmony[0] = 2; host_harmony[1] = 0xAB5;
    }
    s->d.amt_t = (uint8_t)(argc > 3 ? atoi(argv[3]) : 0);
    s->d.amt_p = (uint8_t)(argc > 4 ? atoi(argv[4]) : 0);
    s->erase = (uint8_t)(argc > 5 ? atoi(argv[5]) : 0);
    host_sweep = (uint8_t)(argc > 6 ? atoi(argv[6]) : 0);   /* the ERASE sweep's step, 0..7 */
    if (tiltsc) {                                       /* a prolate cycloid, as a hand tilting in loops might */
        const uint8_t er = s->erase;                     /* drawn first, then (erase) the eraser tilted down through it */
        s->tilt = 1; s->erase = 0; s->d.cx = 17; s->d.cy = 78; s->pen = 0;
        const int upto = argc > 7 ? atoi(argv[7]) : 3000;  /* argv 7: steps drawn so far (for a GIF) */
        for (int i = 1; i <= upto && i <= 3000; i++) {
            double th = i * 31.0 / 3000, ux = 20 + 8.6 * th - 14 * __builtin_sin(th), uy = 40 - 13 * __builtin_cos(th);
            sk_tilt_to(s, (int32_t)(ux / 1.1875 * 256 + 128), (int32_t)(uy * 3 * 256 + 128), 0);
        }
        fprintf(stderr, "tilt scene: %d points\n", s->d.npt);
        if (er) { s->erase = 1; s->pen = 0; s->d.cx = 120; s->d.cy = 236;
                  for (int i = 1; i <= 200; i++) sk_tilt_to(s, (120 + i / 8) * 256 + 128, (236 - i) * 256 + 128, 0); }
    }
    if (edgesc) {                                       /* the plugin's own steps: sk_ball_step, then sk_tilt_path */
        const int ms = argc > 7 ? atoi(argv[7]) : 0, roll = edgesc - 1 == SK_EDGE_ROLL;
        s->tilt = 1; s->d.edge = (uint8_t)(edgesc - 1); s->pen = 0; s->d.cx = roll ? 130 : 40; s->d.cy = roll ? 220 : 200;
        sk_ball b = { { s->d.cx * 256 + 128, s->d.cy * 256 + 128 }, { 0, 0 }, { 0, 0 }, { 0, 0 } };
        int32_t px = b.f[0], py = b.f[1];
        for (int t = 0; t + 16 <= ms; t += 16) {
            sk_ball_step(&b, roll ? 5000 : 3000, roll ? -1500 : -6000, s->d.slick, s->d.edge, 160);   /* right and toward you */
            int32_t fx = b.f[0], fy = b.f[1];
            if ((fx >> 8) == s->d.cx && (fy >> 8) == s->d.cy) sk_tilt_to(s, fx, fy, 0);
            else if (sk_tilt_path(s, &fx, &fy, px, py, 0)) { b.f[0] = fx; b.f[1] = fy; }
            px = b.f[0]; py = b.f[1];
        }
    }
    if (loopsc) {                                       /* the plugin's own steps, as in edgesc */
        const int ms = loopsc == 2 ? 10500 : argc > 7 ? atoi(argv[7]) : 0;
        s->tilt = 1; s->d.edge = SK_EDGE_ROLL; s->pen = 0; s->d.cx = 20; s->d.cy = 96;
        sk_ball b = { { s->d.cx * 256 + 128, s->d.cy * 256 + 128 }, { 0, 0 }, { 0, 0 }, { 0, 0 } };
        int32_t px = b.f[0], py = b.f[1];
        static const double loop_at[5] = { 1.4, 3.5, 5.3, 7.4, 9.5 };   /* a full turn of the wrist, now and then */
        for (int t = 0; t + 16 <= ms; t += 16) {
            const double sec = t / 1000.0;
            double th = 0.5 * __builtin_cos(1.1 * sec);                  /* wandering right, up and down about where it began */
            for (int k = 0; k < 5; k++) {                                /* each loop: a smooth 360 over 1.2 s */
                double u = (sec - loop_at[k]) / 1.2; u = u < 0 ? 0 : u > 1 ? 1 : u;
                th += 6.2831853 * u * u * (3 - 2 * u);
            }
            const double m = 16384 * __builtin_sin((15 + 3 * __builtin_sin(0.37 * sec)) * 3.14159265 / 180);
            sk_ball_step(&b, (int)(m * __builtin_cos(th)), (int)(m * __builtin_sin(th)), s->d.slick, s->d.edge, 160);
            int32_t fx = b.f[0], fy = b.f[1];
            if ((fx >> 8) == s->d.cx && (fy >> 8) == s->d.cy) sk_tilt_to(s, fx, fy, 0);
            else if (sk_tilt_path(s, &fx, &fy, px, py, 0)) { b.f[0] = fx; b.f[1] = fy; }
            px = b.f[0]; py = b.f[1];
        }
        if (loopsc == 2) { s->page = SK_PAGE_QUANT; s->d.scale = (uint8_t)(argc > 8 ? atoi(argv[8]) : 1); }
        fprintf(stderr, "loops: %d points, %d lines\n", s->d.npt, sk_lines(&s->d));
    }
    sk_build(s); sk_swap(s);
    if (sidesc) {   /* the plugin's own frames, 16 ms each (argv[7] of them): tilted left 20 degrees, 15..35, and shaken up and
                     * down (0.6 g), 40..200 (pours left); level again by 225 (stays); shaken side to side 250..310, and a
                     * quick flick of the top edge up to 90 degrees and back, 300..312 (poured out) (0.38) */
        const int upto = argc > 7 ? atoi(argv[7]) : 0;
        out = fopen("/dev/null", "w");
        host_xyz[0] = 0; host_xyz[1] = 0; host_xyz[2] = 16384; host_cycles = 400000000u; SCREEN_sketchplus.update(0, 16);
        for (int f = 1; f <= upto; f++) {
            const double roll = (f < 15 ? 0 : f < 35 ? (f - 15) / 20.0 : f < 205 ? 1 : f < 225 ? (225 - f) / 20.0 : 0) * -20 * 3.14159265 / 180;
            const double tip = (f < 300 ? 0 : f < 304 ? (f - 300) / 4.0 : f < 306 ? 1 : f < 310 ? (310 - f) / 4.0 : 0) * 90 * 3.14159265 / 180;
            double sx = 0, sy = 0;
            if (f >= 40 && f < 200) sy = 16384 * 0.6 * __builtin_sin(2 * 3.14159265 * 5 * (f - 40) * 0.016);
            if (f >= 250 && f < 310) sx = 16384 * 0.6 * __builtin_sin(2 * 3.14159265 * 5 * (f - 250) * 0.016);
            host_xyz[0] = (int16_t)(16384 * __builtin_sin(roll) * __builtin_cos(tip) + sx);
            host_xyz[1] = (int16_t)(16384 * __builtin_sin(tip) + sy);
            host_xyz[2] = (int16_t)(16384 * __builtin_cos(roll) * __builtin_cos(tip));
            host_cycles += 6400000u; SCREEN_sketchplus.update(0, 16);
        }
        fclose(out); out = stdout;
        fprintf(stderr, "sideflick: %d points, frame %d, shaking %d\n", s->d.npt, upto, host_shaking());
    }
    if (hystsc) {   /* the plugin's own frames, 16 ms each (argv[7] of them), up and down (the chip's Y) at 5 Hz: gentle
                     * 0.4 g alone, 15..90 (not a shake); clear 0.65 g, 105..140 (starts one); gentle 0.4 g, 140..260 (shapes
                     * it, subtly); 0.2 g, 260..340 (under 3: a second on, over); gentle 0.4 g again, 350..430 (nothing).
                     * stderr: the plugin's shake state at the end (0.37) */
        static const struct { int a, b, g100; } seg[] = { { 15, 90, 40 }, { 105, 140, 65 }, { 140, 260, 40 }, { 260, 340, 20 }, { 350, 430, 40 } };
        const int upto = argc > 7 ? atoi(argv[7]) : 0;
        out = fopen("/dev/null", "w");
        host_xyz[0] = 0; host_xyz[1] = 0; host_xyz[2] = 16384; host_cycles = 400000000u; SCREEN_sketchplus.update(0, 16);
        for (int f = 1; f <= upto; f++) {
            double y = 0;
            for (int k = 0; k < 5; k++) if (f >= seg[k].a && f < seg[k].b) y = 16384 * seg[k].g100 / 100.0 * __builtin_sin(2 * 3.14159265 * 5 * (f - 15) * 0.016);
            host_xyz[1] = (int16_t)y; host_cycles += 6400000u; SCREEN_sketchplus.update(0, 16);
        }
        fclose(out); out = stdout;
        fprintf(stderr, "hyst: %d points, frame %d, shaking %d\n", s->d.npt, upto, host_shaking());
    }
    if (tipsc) {    /* the plugin's own frames, 16 ms each (argv[7] of them): rocking 15 degrees side to side, 15..95 (not a
                     * shake: nothing); a medium shake side to side, 110..170 (it warps); still; rocking again, 260..340 (the
                     * shake is over: it stays put); shaken again, 355..420, and from 405 tipped up toward upright over
                     * 0.25 s (poured out); upright to 470, back flat by 500 (0.37) */
        const int upto = argc > 7 ? atoi(argv[7]) : 0;
        out = fopen("/dev/null", "w");
        host_xyz[0] = 0; host_xyz[1] = 0; host_xyz[2] = 16384; host_cycles = 400000000u; SCREEN_sketchplus.update(0, 16);
        for (int f = 1; f <= upto; f++) {
            double roll = 0, tip = 0, x = 0;
            if ((f >= 15 && f < 95) || (f >= 260 && f < 340)) roll = 15 * __builtin_sin(2 * 3.14159265 * 0.8 * (f - 15) * 0.016) * 3.14159265 / 180;
            if (f >= 110 && f < 170) { const double u = (f - 110) / 60.0, e = u < .15 ? u / .15 : u > .85 ? (1 - u) / .15 : 1;
                                       x = 16384 * 0.6 * e * __builtin_sin(2 * 3.14159265 * 5 * (f - 110) * 0.016); }
            if (f >= 355 && f < 420) { const double u = (f - 355) / 65.0, e = u < .15 ? u / .15 : 1;
                                       x = 16384 * 0.6 * e * __builtin_sin(2 * 3.14159265 * 5 * (f - 355) * 0.016); }
            if (f >= 405) tip = (f < 421 ? (f - 405) / 16.0 : f < 470 ? 1 : f < 500 ? (500 - f) / 30.0 : 0) * 80 * 3.14159265 / 180;
            host_xyz[0] = (int16_t)(16384 * __builtin_sin(roll) * __builtin_cos(tip) + x);
            host_xyz[1] = (int16_t)(16384 * __builtin_sin(tip));
            host_xyz[2] = (int16_t)(16384 * __builtin_cos(roll) * __builtin_cos(tip));
            host_cycles += 6400000u; SCREEN_sketchplus.update(0, 16);
        }
        fclose(out); out = stdout;
        fprintf(stderr, "tipout: %d points, frame %d\n", s->d.npt, upto);
    }
    if (sloshsc) {  /* the plugin's own frames: still, then 5 Hz up and down (the chip's Y) from frame 15 to 105, eased in and
                     * out, at argv[8] % of 1 g; argv[7] frames of 16 ms */
        const int upto = argc > 7 ? atoi(argv[7]) : 0, g100 = argc > 8 ? atoi(argv[8]) : 50;
        out = fopen("/dev/null", "w");
        host_xyz[0] = 0; host_xyz[1] = 0; host_xyz[2] = 16384; host_cycles = 400000000u; SCREEN_sketchplus.update(0, 16);
        for (int f = 1; f <= upto; f++) {
            double y = 0;
            if (f >= 15 && f < 105) { const double u = (f - 15) / 90.0, e = u < 0.15 ? u / 0.15 : u > 0.85 ? (1 - u) / 0.15 : 1;
                                      y = 16384 * g100 / 100.0 * e * __builtin_sin(2 * 3.14159265 * 5 * (f - 15) * 0.016); }
            host_xyz[1] = (int16_t)y; host_cycles += 6400000u; SCREEN_sketchplus.update(0, 16);
        }
        fclose(out); out = stdout;
        fprintf(stderr, "slosh %d%%: %d points, %d lines, frame %d\n", g100, s->d.npt, sk_lines(&s->d), upto);
    }
    if (liquidsc) { /* the plugin's own frames (its shake()), 16 ms each (argv[7] of them) of a scripted shake: flat, medium
                     * up and down (the chip's Y); tilted 20 degrees toward the lower right, shaken up and down (it pours);
                     * a short hard burst (ERASE starts to fill, then drains); a second of hard shaking (it clears) */
        static const struct { int a, b, axis, g100, hz10; } seg[] = {
            { 15, 75, 1, 60, 50 }, { 150, 260, 1, 60, 50 }, { 330, 352, 0, 160, 60 }, { 420, 500, 0, 160, 60 } };
        const int upto = argc > 7 ? atoi(argv[7]) : 0;
        out = fopen("/dev/null", "w");                  /* the frames on the way aren't the picture */
        host_xyz[0] = 0; host_xyz[1] = 0; host_xyz[2] = 16384; host_cycles = 400000000u; SCREEN_sketchplus.update(0, 16);
        for (int f = 1; f <= upto; f++) {
            const double tl = f < 95 || f > 300 ? 0 : f < 115 ? (f - 95) / 20.0 : f > 280 ? (300 - f) / 20.0 : 1;   /* the tilt */
            const double ang = 20 * 3.14159265 / 180 * tl;
            double v[3] = { 16384 * __builtin_sin(ang) * 0.7071, -16384 * __builtin_sin(ang) * 0.7071, 16384 * __builtin_cos(ang) };
            for (int k = 0; k < 4; k++) if (f >= seg[k].a && f < seg[k].b) {
                const double u = (double)(f - seg[k].a) / (seg[k].b - seg[k].a), t = (f - seg[k].a) * 0.016;
                const double e = u < 0.15 ? u / 0.15 : u > 0.85 ? (1 - u) / 0.15 : 1;
                v[seg[k].axis] += 16384 * seg[k].g100 / 100.0 * e * __builtin_sin(2 * 3.14159265 * seg[k].hz10 / 10.0 * t);
            }
            for (int i = 0; i < 3; i++) host_xyz[i] = (int16_t)(v[i] > 32767 ? 32767 : v[i] < -32768 ? -32768 : v[i]);
            host_cycles += 6400000u; SCREEN_sketchplus.update(0, 16);
        }
        fclose(out); out = stdout;
        fprintf(stderr, "liquid: %d points, %d lines, frame %d\n", s->d.npt, sk_lines(&s->d), upto);
    }
    if (egg) {
        /* egg-tr / -bl / -br: the other corners (0.28) */
        int right = strstr(page, "-tr") || strstr(page, "-br"), low = strstr(page, "-bl") || strstr(page, "-br");
        s->erase = 1; s->pen = 0; s->d.cx = right ? 254 : 0; s->d.cy = low ? 4 : SK_YMAX - 4; host_cycles = 400000000u;
        FEATURE_sketchplus.seq->turn(0, 2, low ? -1024 : 1024, 0);
        host_cycles += (uint32_t)(argc > 7 ? atoi(argv[7]) : 0) * 400000u;
        if (strstr(page, "-q")) { s->erase = 0; s->page = SK_PAGE_QUANT; }   /* egg...-q: then on the Quantize Page, erasing off (0.29) */
    }
    if (!strncmp(page, "play", 4)) {                    /* play: held, the player run argv[7] ticks from the top (0.33);
                                                         * play-ping: ping-pong */
        if (!strcmp(page, "play-ping")) s->d.dir = SK_PING;
        sk_play(s, 1);
        for (int t = argc > 7 ? atoi(argv[7]) : 0; t > 0; t--) sk_tick(s, 0);
    } else if (!start && !dflt && !egg && !edgesc && !loopsc) {
        s->playing = 1; s->pos = 140;
        for (int i = 0; i < 3; i++) s->v[i].trk = (int8_t)i;
    }
    printf("FRAME\n");
    SCREEN_sketchplus.update(0, 16);
    return 0;
}
int host_tape;
int32_t host_harmony[4]; int host_harmony_on;   /* the OP-1's key for INT (0.34) */
int16_t host_sine[8192];
int16_t host_vel[8];
int16_t host_xyz[3];
void host_text(int32_t xq, int y, int size, int align, const char *s, const uint8_t *c)
{
    fprintf(out, "TEXT %.4f %d %d %d %d %d %d %s\n", xq / 1024.0, y, size, align, c[0], c[1], c[2], s);
}
