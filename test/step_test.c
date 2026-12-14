/* 0.43's stepped maths against the plain formulas: sk_play_x_step against sk_play_x over random runs (one tick on,
 * jumps, new BARS / SPEED / PLAY direction), sk_root_name / sk_root_key against 0.42's % and / for every root, and
 * floordiv_deg against floordiv (it includes the model's source, for its statics).
 *   cc -I../sketchplus step_test.c -lm -o step_test && ./step_test */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sk_model.c"
int sk_note_on(int mode, int pitch, int vel) { (void)mode; (void)pitch; (void)vel; return -1; }
void sk_note_off(int id) { (void)id; }
static const char *const nm[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
int main(void)
{
    sk_state s; sk_init(&s); sk_draw *d = &s.d; long n = 0, bad = 0;
    srand(43); uint32_t pos = 0;
    for (long i = 0; i < 20000000; i++) {
        const int r = rand() % 1000;
        if (r == 0) d->bars = (uint8_t)(rand() % SK_BARS);
        else if (r == 1) d->speed = (uint8_t)(rand() % SK_SPEEDS);
        else if (r == 2) d->dir = (uint8_t)(rand() % SK_DIRS);
        else if (r == 3) pos = (uint32_t)rand();            /* a jump */
        else if (r == 4) pos = 0;                           /* a restart */
        else if (r == 5) pos += (uint32_t)(rand() % 3);     /* two on, or the same again */
        else pos++;
        const int a = sk_play_x_step(d, pos), b = sk_play_x(d, pos);
        n++; if (a != b) { if (bad++ < 5) printf("play_x pos %u dir %d len %d: %d, not %d\n", pos, d->dir, sk_len(d), a, b); }
    }
    printf("play_x: %ld ticks, %ld differ\n", n, bad);
    long rb = 0;
    for (int sc = 0; sc < SK_SCALES; sc++)
        for (int root = SK_ROOT_MIN; root <= SK_ROOT_MAX; root++) {
            d->scale = (uint8_t)sc; d->root = (int8_t)root;
            int h[4] = { 0 }; (void)h;
            char got[16]; sk_root_name(d, got);
            /* 0.42's, for the same root_of (INT without a key: the root) */
            const int rr = root, pc = (rr % 12 + 12) % 12, o = (rr - pc) / 12;
            char want[16]; char *p = want; const char *q = nm[pc]; while (*q) *p++ = *q++;
            if (o) { *p++ = o > 0 ? '+' : '-'; *p++ = (char)('0' + (o > 0 ? o : -o)); } *p = 0;
            const int k = ((rr % 12 + 12) % 12 + 7) % 12;
            if (strcmp(got, want) || sk_root_key(d) != k) { if (rb++ < 5) printf("root %d: %s / %d, not %s / %d\n", root, got, sk_root_key(d), want, k); }
        }
    printf("roots: %d scales x %d roots, %ld differ\n", SK_SCALES, SK_ROOT_MAX - SK_ROOT_MIN + 1, rb);
    long fb = 0;
    for (int dn = 1; dn <= 13; dn++) for (int a = -100000; a <= 100000; a++) if (floordiv_deg(a, dn) != floordiv(a, dn)) fb++;
    printf("floordiv_deg: 13 x 200001, %ld differ\n", fb);
    return bad || rb || fb;
}
