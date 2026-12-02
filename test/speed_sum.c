/* Sketch+'s player old against new (a speed change must not change a note): random drawings (up to 16 tracks), every
 * QUANTIZE setting, keys held (the transposition), the OP-1's own key (INT) changing, settings turned while it plays; a
 * checksum of every note-on and note-off in order, the voices, and what the screen shows (sk_show / sk_shown / sk_pitch).
 * Build against both sources (OLD: a copy of sketchplus/ before the change) and diff:
 *   cc -std=gnu99 -O1 -I$OLD speed_sum.c $OLD/sk_model.c -lm -o sk_old && ./sk_old 600 > old.txt
 *   cc -std=gnu99 -O1 -I../sketchplus speed_sum.c ../sketchplus/sk_model.c -lm -o sk_new && ./sk_new 600 > new.txt && cmp old.txt new.txt
 * Divisions a tick: clang -O0 -DCOUNT_DIV -fsanitize-coverage=trace-pc-guard,trace-div (the non-constant ones, stderr). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sk_model.h"
static uint64_t H = 1469598103934665603ull;
static void mix8(uint64_t v) { for (int i = 0; i < 8; i++) { H ^= (v >> (8 * i)) & 255; H *= 1099511628211ull; } }
static uint32_t rs = 99;
static uint32_t rn(uint32_t n) { rs = rs * 1664525u + 1013904223u; return n ? (rs >> 8) % n : 0; }
static int next_id = 1;
int sk_note_on(int mode, int pitch, int vel) { mix8(1 | (uint64_t)(uint32_t)mode << 8 | (uint64_t)(uint32_t)pitch << 16 | (uint64_t)(uint32_t)vel << 40); return next_id++; }
void sk_note_off(int id) { mix8(2 | (uint64_t)(uint32_t)id << 8); }
#ifdef COUNT_DIV
static unsigned long divs;
void __sanitizer_cov_trace_div4(uint32_t v) { (void)v; divs++; }
void __sanitizer_cov_trace_div8(uint64_t v) { (void)v; divs++; }
void __sanitizer_cov_trace_pc_guard_init(uint32_t *a, uint32_t *b) { (void)a; (void)b; }
void __sanitizer_cov_trace_pc_guard(uint32_t *g) { (void)g; }
#endif
static void settings(sk_draw *d)
{
    d->speed = (uint8_t)rn(SK_SPEEDS); d->div = (uint8_t)rn(SK_DIVS); d->bars = (uint8_t)rn(SK_BARS);
    d->scale = (uint8_t)rn(SK_SCALES); d->oct = (uint8_t)(1 + rn(4)); d->dir = (uint8_t)rn(3);
    const int a[] = { 0, 2, 50, 52, 98, 100 };
    d->amt_t = (uint8_t)(rn(2) ? a[rn(6)] : rn(101)); d->amt_p = (uint8_t)(rn(2) ? a[rn(6)] : rn(101));
    d->root = (int8_t)(SK_ROOT_MIN + (int)rn(SK_ROOT_MAX - SK_ROOT_MIN + 1)); d->off = (uint8_t)rn(256);
}
static void drawing(sk_state *s)
{
    sk_draw *d = &s->d;
    d->npt = 0;
    const int lines = 1 + (int)rn(rn(3) ? 6 : 20);
    for (int l = 0; l < lines && d->npt < SK_MAX_PTS - 40; l++) {
        int x = (int)rn(SK_COLS), y = (int)rn(SK_YMAX + 1), n = 2 + (int)rn(30);
        for (int i = 0; i < n; i++) {
            sk_pt *p = &d->pt[d->npt++];
            p->x = (int16_t)(x - d->off); p->y = (uint8_t)y; p->first = (uint8_t)(i == 0);
            x += (int)rn(40) - (rn(4) ? 5 : 25); y += (int)rn(61) - 30;
            if (y < 0) y = 0; if (y > SK_YMAX) y = SK_YMAX;
        }
    }
}
int main(int argc, char **argv)
{
    const int N = argc > 1 ? atoi(argv[1]) : 300;
    uint64_t total = 0;
    unsigned long ticks = 0; (void)ticks;
    static sk_state s;
    for (int run = 0; run < N; run++) {
        sk_init(&s);
        settings(&s.d);
        drawing(&s);
        sk_set_harmony((int)rn(2), (int)rn(24) - 12, (int)rn(4096));
        sk_build(&s); sk_swap(&s);
        H = 1469598103934665603ull;
        sk_play(&s, 1);
        const int T = 500 + (int)rn(3000), mode = (int)rn(2);
        for (int t = 0; t < T; t++) {
            if (rn(400) == 0) { settings(&s.d); sk_build(&s); sk_swap(&s); }
            if (rn(300) == 0) { s.d.amt_p = (uint8_t)rn(101); s.d.amt_t = (uint8_t)rn(101); sk_build(&s); sk_swap(&s); }
            if (rn(250) == 0) sk_set_harmony((int)rn(2), (int)rn(24) - 12, (int)rn(4096));
            if (rn(200) == 0) sk_key_play(&s, (int)rn(24));
            if (rn(200) == 0) sk_key_release(&s, (int)rn(24));
            if (rn(900) == 0) sk_play(&s, 0);
            if (rn(300) == 0) sk_play(&s, 1);
            if (rn(1500) == 0) sk_restart(&s);
            sk_tick(&s, mode);
            ticks++;
        }
        for (int i = 0; i < SK_VOICES; i++) mix8((uint8_t)s.v[i].trk | (uint64_t)(uint32_t)s.v[i].id << 8 | (uint64_t)(uint16_t)s.v[i].note << 40);
        mix8(s.pos | (uint64_t)s.muted << 32);
        const sk_tracks *tk = sk_front(&s);
        for (int k = 0; k < tk->n; k++) {
            uint8_t out[SK_COLS];
            sk_shown(&s.d, tk, k, out);
            for (int x = 0; x < SK_COLS; x++) mix8(out[x] | (uint64_t)(uint32_t)sk_show(&s.d, tk, k, x) << 8 | (uint64_t)(uint32_t)sk_pitch(&s.d, tk, k, x) << 40);
        }
        printf("%d %016llx\n", run, (unsigned long long)H);
        total ^= H; total *= 1099511628211ull;
    }
    printf("total %016llx\n", (unsigned long long)total);
#ifdef COUNT_DIV
    fprintf(stderr, "non-constant divisions: %.1f a tick (%lu ticks)\n", (double)divs / (double)ticks, ticks);
#endif
    return 0;
}
