#include <math.h>
/* host tests for the SKETCH+ model: cc -O1 -Wall -Wextra -I../sketchplus sk_test.c ../sketchplus/sk_model.c */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sk_model.h"

static int next_id = 1, live = 0, ons = 0, fails = 0, max_live = 0;
static int playing_pitch[1000];
/* a note recorder for the riff egg: pitch, column and id at note-on, column at note-off */
static int rec, rec_n, rec_p[64], rec_x0[64], rec_x1[64], rec_id[64], cur_x;
int sk_note_on(int mode, int pitch, int vel)
{
    (void)mode; (void)vel;
    int id = next_id++; playing_pitch[id % 1000] = pitch;
    live++; ons++; if (live > max_live) max_live = live;
    if (rec && rec_n < 64) { rec_p[rec_n] = pitch; rec_x0[rec_n] = cur_x; rec_x1[rec_n] = -1; rec_id[rec_n++] = id; }
    return id;
}
void sk_note_off(int id)
{
    live--;
    for (int i = 0; rec && i < rec_n; i++) if (rec_id[i] == id && rec_x1[i] < 0) rec_x1[i] = cur_x;
}
/* the firmware's row text, copied from seq/seq_text.h (sq_join keeps at most 4 digits, sq_split takes at most 9999) */
static int sq_join(char *out, int n, const int *v, int k)
{
    int o = 0;
    for (int i = 0; i < k; i++) {
        char d[4]; int m = 0, x = v[i];
        do { d[m++] = (char)('0' + x % 10); x /= 10; } while (x && m < 4);
        if (o + m + 2 >= n) break;
        if (i) out[o++] = ',';
        while (m) out[o++] = d[--m];
    }
    out[o] = 0;
    return o;
}
static int sq_split(const char *s, int len, int *v, int max)
{
    int k = 0, x = -1;
    for (int i = 0; i <= len; i++) {
        char ch = i < len ? s[i] : ',';
        if (ch >= '0' && ch <= '9') { x = (x < 0 ? 0 : x * 10) + (ch - '0'); if (x > 9999) return -1; }
        else if (ch == ',') { if (x < 0 || k >= max) return -1; v[k++] = x; x = -1; }
        else return -1;
    }
    return k;
}
#define SK_TEXT_MAX (SK_WORDS * 5 + 8)                  /* as sketchplus.c */
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static sk_state s;
static void rebuild(void) { sk_build(&s); sk_swap(&s); }
static void line(int x0, int y0, int x1, int y1) /* draw with the encoders: move there, then draw */
{
    s.pen = 0; s.d.cx = (uint8_t)x0; s.d.cy = (uint8_t)y0;
    if (x1 != x0) sk_draw_to(&s, x1, y0), s.d.cx = (uint8_t)x1;
    if (y1 != y0) sk_draw_to(&s, x1, y1), s.d.cy = (uint8_t)y1;
    rebuild();
}
/* crossings the tracks don't hold: every line's first 4 crossings of every column should be in some track (0.29) */
static int lost(const sk_draw *d, const sk_tracks *t)
{
    static int cnt[SK_COLS], want[SK_COLS][SK_YMAX + 1];
    memset(want, 0, sizeof want);
    for (int i = 0; i < d->npt;) {
        int j = i + 1; while (j < d->npt && !d->pt[j].first) j++;
        memset(cnt, 0, sizeof cnt);
        for (int k = i; k + 1 < j; k++) {
            int x0 = d->pt[k].x, y0 = d->pt[k].y, x1 = d->pt[k + 1].x, y1 = d->pt[k + 1].y;
            if (x0 == x1) continue;
            for (int u = x0 < x1 ? x0 : x1; u < (x0 < x1 ? x1 : x0); u++) {
                int c = ((u + d->off) % SK_COLS + SK_COLS) % SK_COLS;
                if (cnt[c]++ >= SK_MAX_RANK) continue;
                int num = (y1 - y0) * (2 * u + 1 - 2 * x0), den = 2 * (x1 - x0);
                if (den < 0) { num = -num; den = -den; }
                int y = y0 + (num >= 0 ? (num + den / 2) / den : -((-num + den / 2) / den));
                want[c][y < 0 ? 0 : y > SK_YMAX ? SK_YMAX : y]++;
            }
        }
        i = j;
    }
    int n = 0;
    for (int k = 0; k < t->n; k++) for (int c = 0; c < SK_COLS; c++) if (t->view[k][c] != SK_EMPTY) want[c][t->view[k][c]]--;
    for (int c = 0; c < SK_COLS; c++) for (int y = 0; y <= SK_YMAX; y++) n += want[c][y] < 0 ? 1000 : want[c][y];
    return n;
}
static int absi_t(int v) { return v < 0 ? -v : v; }
#define TL(x, y, mv) sk_tilt_to(&s, (x) * 256 + 128, (y) * 256 + 128, (mv))   /* tilt to a column and height */
static int loop(int *distinct_max)
{
    int L = sk_len(&s.d), dm = 0;
    sk_play(&s, 1); max_live = live;
    for (int t = 0; t < L; t++) {
        sk_tick(&s, 0);
        int busy = 0; for (int i = 0; i < SK_VOICES; i++) busy += s.v[i].trk >= 0;
        if (busy > dm) dm = busy;
    }
    if (distinct_max) *distinct_max = dm;
    return L;
}

int main(void)
{
    sk_init(&s);
    int busy;

    /* 1. one ramp: free drawing spans 3 octaves, bottom = key 1 */
    s.pen = 0; s.d.cx = 0; s.d.cy = 0; sk_draw_to(&s, 255, SK_YMAX); rebuild();
    const sk_tracks *t = sk_front(&s);
    CHECK(t->n == 1, "one line -> one track, got %d", t->n);
    CHECK(sk_pitch(&s.d, t, 0, 0) == 0, "bottom = key 1, got %d", sk_pitch(&s.d, t, 0, 0));
    CHECK(sk_pitch(&s.d, t, 0, 254) == 36, "top = 3 octaves up, got %d", sk_pitch(&s.d, t, 0, 254));
    loop(&busy); sk_play(&s, 0);
    CHECK(live == 0, "stop leaves %d notes", live);
    CHECK(max_live <= 2, "legato overlap at most 2, got %d", max_live);

    /* 2. two lines over the same time play together; separate lines start after a cursor move */
    sk_clear(&s);
    line(0, 40, 200, 40); line(50, 160, 255, 160);
    t = sk_front(&s);
    CHECK(sk_lines(&s.d) == 2 && t->n == 2, "two lines, two tracks: %d %d", sk_lines(&s.d), t->n);
    loop(&busy); sk_play(&s, 0);
    CHECK(busy == 2, "both lines sound at once, max busy %d", busy);
    CHECK(live == 0, "no stuck notes");

    /* 3. a line drawn back over itself gives two tracks */
    sk_clear(&s);
    s.pen = 0; s.d.cx = 20; s.d.cy = 50;
    sk_draw_to(&s, 200, 50); sk_draw_to(&s, 200, 150); sk_draw_to(&s, 60, 150); rebuild();
    t = sk_front(&s);
    CHECK(sk_lines(&s.d) == 1 && t->n == 2, "one line doubling back -> 2 tracks, got %d", t->n);

    /* 4. ten parallel lines: never more than 6 sound; top and bottom never cut */
    sk_clear(&s);
    for (int i = 0; i < 10; i++) line(0, 10 + i * 22, 255, 10 + i * 22);
    t = sk_front(&s);
    CHECK(t->n == 10, "ten tracks, got %d", t->n);
    {
        int L = sk_len(&s.d), top_cut = 0;
        sk_play(&s, 1);
        for (int k = 0; k < L; k++) {
            sk_tick(&s, 0);
            int b = 0, has_top = 0, has_bot = 0;
            for (int i = 0; i < SK_VOICES; i++) if (s.v[i].trk >= 0) { b++; if (s.v[i].trk == 9) has_top = 1; if (s.v[i].trk == 0) has_bot = 1; }
            CHECK(b <= SK_VOICES, "more than 6 voices: %d", b);
            int x = (k % L) * SK_COLS / L;
            if ((sk_pitch(&s.d, t, 9, x) >= 0 && !has_top) || (sk_pitch(&s.d, t, 0, x) >= 0 && !has_bot)) top_cut++;
        }
        CHECK(top_cut == 0, "top or bottom line cut on %d ticks", top_cut);
        CHECK(live <= SK_VOICES, "notes sounding %d > 6", live);
        sk_play(&s, 0);
        CHECK(live == 0, "stop leaves %d", live);
    }

    /* 5. the eraser cuts a gap and splits a line in two */
    sk_clear(&s);
    line(20, 120, 230, 120);
    s.d.cx = 100; s.d.cy = 80;
    s.erase = 1;
    for (int i = 0; i < 20; i++) sk_turn(&s, 2, 1, 0);     /* erase mode, white: erase upward through the line */
    rebuild(); t = sk_front(&s);
    CHECK(sk_lines(&s.d) == 2, "erased through the middle: 2 lines, got %d", sk_lines(&s.d));
    CHECK(t->view[0][95] != SK_EMPTY || t->view[1][95] != SK_EMPTY, "x 95 still drawn (eraser is 8 wide)");
    int gap = 1; for (int x = 96; x <= 103; x++) for (int k = 0; k < t->n; k++) if (t->view[k][x] != SK_EMPTY) gap = 0;
    CHECK(gap, "columns 96..103 erased");
    /* erasing along the line with green */
    s.d.cx = 150; s.d.cy = 120;
    for (int i = 0; i < 20; i++) sk_turn(&s, 1, 1, 0);
    rebuild();
    CHECK(sk_lines(&s.d) == 3, "a second cut: 3 lines, got %d", sk_lines(&s.d));
    /* the eraser missing a line leaves it alone */
    int npt = s.d.npt; s.d.cx = 20; s.d.cy = 200; for (int i = 0; i < 30; i++) sk_turn(&s, 1, 1, 0);
    CHECK(s.d.npt == npt, "eraser above the line changed it");
    /* erasing a diagonal */
    sk_clear(&s); s.pen = 0; s.d.cx = 0; s.d.cy = 0; sk_draw_to(&s, 255, 240);
    s.d.cx = 128; s.d.cy = 60; for (int i = 0; i < 30; i++) sk_turn(&s, 2, 1, 0);
    rebuild();
    CHECK(sk_lines(&s.d) == 2, "diagonal split in two, got %d lines", sk_lines(&s.d));
    s.erase = 0;

    /* 6. encoders (0.24): green / white draw (or erase, by the shared mode); Shift + green / white move (pen up);
     * Shift + blue speed, Shift + red direction; blue and red turns do nothing in the model */
    sk_clear(&s); s.page = SK_PAGE_DRAW; s.erase = 0; s.d.cx = 0; s.d.cy = 120;
    sk_turn(&s, 1, 10, 0); sk_turn(&s, 2, 5, 0); sk_turn(&s, 1, 10, 0);
    CHECK(sk_lines(&s.d) == 1 && s.d.npt == 4, "one line of 4 points, got %d lines %d pts", sk_lines(&s.d), s.d.npt);
    sk_turn(&s, 1, 5, 1); CHECK(s.d.cx == 50 && s.d.npt == 4, "Shift + green moves without drawing, cx %d", s.d.cx);
    sk_turn(&s, 1, 5, 0);
    CHECK(sk_lines(&s.d) == 2, "move then draw starts a new line");
    { int cy = s.d.cy, np = s.d.npt; sk_turn(&s, 2, 5, 1);
      CHECK(s.d.cy == cy + 5 * SK_DY && s.d.npt == np, "Shift + white moves up without drawing"); }
    { int cx = s.d.cx, np = s.d.npt; s.erase = 1; sk_turn(&s, 1, 5, 1); s.erase = 0;
      CHECK(s.d.cx == cx + 5 * SK_DX && s.d.npt == np && !s.pen, "Shift moves without erasing in erase mode too"); }
    { int cx = s.d.cx, cy = s.d.cy, np = s.d.npt; sk_turn(&s, 0, 5, 0); sk_turn(&s, 3, 5, 0);
      CHECK(s.d.cx == cx && s.d.cy == cy && s.d.npt == np, "blue / red turns do nothing on the draw page"); }
    { sk_state v; sk_init(&v); v.page = SK_PAGE_DRAW; v.d.cx = 100; v.d.cy = 60;   /* 0.25: up, then straight back down */
      sk_turn(&v, 2, 20, 0); int top = v.d.cy; sk_turn(&v, 2, -10, 0);
      int hi = 0; for (int i = 0; i < v.d.npt; i++) if (v.d.pt[i].y > hi) hi = v.d.pt[i].y;
      CHECK(hi == top && v.d.npt == 3 && v.d.cy == top - 10 * SK_DY, "back down along y keeps the line up there, top %d hi %d npt %d", top, hi, v.d.npt);
      sk_turn(&v, 1, 10, 0); sk_turn(&v, 1, -5, 0);
      CHECK(v.d.npt == 5, "back along x draws too, npt %d", v.d.npt); }
    sk_key_x(&s, 3); sk_turn(&s, 2, 2, 0);
    CHECK(sk_lines(&s.d) == 3, "a key jump lifts the pen too");
    sk_toggle_erase(&s); CHECK(s.erase && !s.pen, "a quick push flips to erase and lifts the pen");
    sk_toggle_erase(&s); CHECK(!s.erase, "and back to draw");
    s.d.speed = 2; sk_turn(&s, 0, 3, 1); CHECK(s.d.speed == 5, "Shift + blue = speed, got %d", s.d.speed);
    /* Shift + red (0.27, Tim): forward at the right end; left goes to ping-pong, then backward */
    s.d.dir = SK_FWD; sk_turn(&s, 3, 1, 1); CHECK(s.d.dir == SK_FWD, "forward is the right end");
    sk_turn(&s, 3, -1, 1); CHECK(s.d.dir == SK_PING, "left of forward: ping-pong, got %d", s.d.dir);
    sk_turn(&s, 3, -1, 1); CHECK(s.d.dir == SK_BWD, "then backward, got %d", s.d.dir);
    sk_turn(&s, 3, -5, 1); CHECK(s.d.dir == SK_BWD, "backward is the left end");
    sk_turn(&s, 3, 1, 1); CHECK(s.d.dir == SK_PING, "right of backward: ping-pong");
    sk_turn(&s, 3, 5, 1); CHECK(s.d.dir == SK_FWD, "and back to forward");
    s.d.speed = 2;

    /* 7. full quantize: 1 bar of 1/16, 3 octaves major; all notes in the scale, steps constant */
    sk_clear(&s); s.pen = 0; s.d.cx = 0; s.d.cy = 0; sk_draw_to(&s, 255, 240);
    s.d.amt_t = 100; s.d.amt_p = 100; s.d.div = 3; s.d.bars = 0; s.d.scale = 1; s.d.oct = 3; s.d.root = 0; rebuild();
    t = sk_front(&s);
    for (int x = 0; x < SK_COLS; x++) {
        int p = sk_pitch(&s.d, t, 0, x), semi = p - sk_root_base(&s.d);
        CHECK(semi >= 0 && semi <= 36 && ((0x0AB5 >> (semi % 12)) & 1), "col %d: %d not in C major", x, p);
        if (x % 16) CHECK(p == sk_pitch(&s.d, t, 0, x - 1), "pitch changed inside a step at %d", x);
    }
    ons = 0; loop(&busy); sk_play(&s, 0);
    CHECK(ons == 16, "a ramp at 16 steps: 16 notes, got %d", ons);

    /* 8. offset slides and wraps */
    sk_clear(&s); s.d.amt_t = 0; s.d.amt_p = 0; s.d.off = 0; line(10, 100, 30, 100);
    s.d.off = 100; rebuild(); t = sk_front(&s);
    CHECK(t->view[0][115] == 100 && t->view[0][15] == SK_EMPTY, "offset 100 moves the line");
    s.d.off = 240; rebuild(); t = sk_front(&s);
    CHECK(t->view[0][5] == 100, "offset wraps");
    s.d.off = 0;

    /* 9. keys */
    sk_key_x(&s, 15); CHECK(s.d.cx == 240, "key 16 -> 240");
    sk_key_x(&s, 23); CHECK(s.d.cx == 224, "key 24 -> 224");
    sk_key_y(&s, 12); CHECK(s.d.cy == 80, "key 13 = one octave up = 1/3 height, got %d", s.d.cy);

    /* 10. save and load */
    static int v[SK_WORDS]; static sk_state u;
    sk_clear(&s); line(0, 40, 200, 40); line(50, 160, 255, 160); s.d.root = 7; s.d.amt_p = 40;
    int n = sk_serialize(&s.d, v, SK_WORDS);
    sk_init(&u);
    CHECK(n == 16 + 2 * s.d.npt && sk_parse(&u.d, v, n), "parse own output");
    int same = u.d.npt == s.d.npt;
    for (int i = 0; i < s.d.npt && same; i++) same = u.d.pt[i].x == s.d.pt[i].x && u.d.pt[i].y == s.d.pt[i].y && u.d.pt[i].first == s.d.pt[i].first;
    CHECK(same && u.d.root == 7 && u.d.amt_p == 40, "round trip");
    v[9] = 101; CHECK(!sk_parse(&u.d, v, n), "bad amount refused"); v[9] = 40;
    CHECK(!sk_parse(&u.d, v, n - 1), "short refused");
    v[0] = 1; CHECK(!sk_parse(&u.d, v, n), "old single-line format refused"); v[0] = 3;
    for (int i = 0; i < n; i++) if (v[i] < 0 || v[i] > 9999) { CHECK(0, "saved number %d out of range: %d", i, v[i]); break; }

    /* 11. full memory: drawing stops cleanly, erasing still works */
    sk_clear(&s);
    for (int i = 0; i < 400; i++) { s.pen = 0; s.d.cx = (uint8_t)(i % 250); s.d.cy = (uint8_t)(i % 200); sk_draw_to(&s, i % 250 + 3, i % 200 + 7); }
    CHECK(s.d.npt <= SK_MAX_PTS, "points %d over the cap", s.d.npt);
    s.d.cx = 120; s.d.cy = 100; for (int i = 0; i < 40; i++) sk_turn(&s, 2, 1, 1);
    rebuild();
    CHECK(s.d.npt <= SK_MAX_PTS && sk_front(&s)->n <= SK_MAX_TRACKS, "still within caps after erasing");
    loop(&busy); sk_play(&s, 0); CHECK(live == 0, "busy drawing leaves %d", live);

    /* 11b. a full drawing survives the firmware's text row: the same join / split, buffer sizes and length limit */
    {
        sk_clear(&s);
        for (int i = 0; s.d.npt < SK_MAX_PTS && i < 2000; i++) { s.pen = 0; s.d.cx = (uint8_t)((i * 37) % 256); s.d.cy = (uint8_t)((i * 53) % 241);
                                                               sk_draw_to(&s, (i * 37 + 5) % 256, (i * 53 + 9) % 241); }
        s.d.off = 200; s.d.cx = 255; s.d.cy = 240; s.d.amt_t = 100; s.d.amt_p = 100;
        static int w[SK_WORDS]; static char text[SK_TEXT_MAX + 64]; static sk_state u3;
        int k = sk_serialize(&s.d, w, SK_WORDS);
        int len = sq_join(text, (int)sizeof text - 46 - 4, w, k);   /* as the saver: room after "INSERT ... VALUES (1,'" */
        CHECK(len < SK_TEXT_MAX + 1, "row of %d chars over the load limit", len);
        sk_init(&u3);
        int ok = sk_parse(&u3.d, w, sq_split(text, len, w, SK_WORDS));
        int same = ok && u3.d.npt == s.d.npt && u3.d.off == 200 && u3.d.cx == 255 && u3.d.cy == 240;
        for (int i = 0; i < s.d.npt && same; i++) same = u3.d.pt[i].x == s.d.pt[i].x && u3.d.pt[i].y == s.d.pt[i].y && u3.d.pt[i].first == s.d.pt[i].first;
        CHECK(same && s.d.npt > 400, "a full drawing (%d points) comes back through the saved text", s.d.npt);
    }


    /* 12. glide: below 100 % PITCH a jump is played through the semitones between; at 100 % it jumps */
    {
        int counts[2];
        for (int pass = 0; pass < 2; pass++) {
            sk_clear(&s); s.pen = 0; s.d.cx = 0; s.d.cy = 20;
            sk_draw_to(&s, 128, 20); s.d.cx = 128; sk_draw_to(&s, 128, 220); s.d.cy = 220; sk_draw_to(&s, 255, 220);
            s.d.amt_t = 100; s.d.amt_p = pass ? 100 : 0; s.d.scale = 0; s.d.div = 3; s.d.bars = 0; rebuild();
            ons = 0; loop(&busy); sk_play(&s, 0);
            counts[pass] = ons;
        }
        CHECK(counts[1] == 2, "at 100%% PITCH a jump is 2 notes, got %d", counts[1]);
        CHECK(counts[0] > 6, "at 0%% PITCH the jump glides through the semitones, got %d notes", counts[0]);
        CHECK(live == 0, "glide leaves %d notes", live);
        static uint8_t row[SK_COLS];
        s.d.amt_p = 0; rebuild();
        CHECK(sk_shown(&s.d, sk_front(&s), 0, row) == 1, "screen glide on at TIME 100%% PITCH 0%%");
        CHECK(row[130] > 20 && row[130] < 200, "the screen line bends after the jump (col 130 = %d)", row[130]);
        s.d.amt_p = 100; rebuild();
        CHECK(sk_shown(&s.d, sk_front(&s), 0, row) == 0, "no screen glide at 100%% PITCH");
    }

    /* 13. play direction: forward, backward, ping-pong */
    {
        sk_draw d0; d0 = s.d; d0.speed = 2; d0.bars = 0;   /* 384 ticks a loop */
        d0.dir = SK_FWD;  CHECK(sk_play_x(&d0, 0) == 0 && sk_play_x(&d0, 383) == 255, "forward 0..255");
        d0.dir = SK_BWD;  CHECK(sk_play_x(&d0, 0) == 255 && sk_play_x(&d0, 383) == 0, "backward 255..0");
        d0.dir = SK_PING; CHECK(sk_play_x(&d0, 0) == 0 && sk_play_x(&d0, 383) == 255 && sk_play_x(&d0, 384) == 255 &&
                               sk_play_x(&d0, 767) == 0 && sk_play_x(&d0, 768) == 0, "ping-pong there and back");
        static int v2[SK_WORDS]; static sk_state u2; s.d.dir = SK_PING;
        int n2 = sk_serialize(&s.d, v2, SK_WORDS); sk_init(&u2);
        CHECK(sk_parse(&u2.d, v2, n2) && u2.d.dir == SK_PING, "direction is saved");
        s.d.dir = SK_FWD;
    }

    /* 14. off-page keys: play while held, transposed in the scale relative to the root key */
    {
        sk_clear(&s); line(0, 60, 255, 60);                       /* a flat line */
        s.d.amt_t = 100; s.d.amt_p = 100; s.d.scale = 1; s.d.oct = 3; s.d.root = 0; s.d.dir = SK_FWD; rebuild();
        int rb = sk_root_key(&s.d);                               /* C: 7 keys above key 1 (F) */
        const sk_tracks *tt = sk_front(&s);
        int base = sk_pitch(&s.d, tt, 0, 100);
        sk_play(&s, 0);
        sk_key_play(&s, rb);      CHECK(s.d.tr_deg == 0 && s.d.tr_semi == 0, "the root key plays as written");
        CHECK(sk_pitch(&s.d, tt, 0, 100) == base, "no shift at the root");
        sk_key_play(&s, rb + 2);  CHECK(s.d.tr_deg == 1 && s.d.tr_semi == 2, "D = one scale step up");
        sk_key_play(&s, rb + 1);  CHECK(s.d.tr_deg == 0, "C# is off the scale: snaps down to C");
        sk_key_play(&s, rb + 12); CHECK(s.d.tr_deg == 7 && s.d.tr_semi == 12, "an octave up = 7 steps of major");
        CHECK(sk_pitch(&s.d, tt, 0, 100) == base + 12, "octave transposes by 12");
        sk_key_play(&s, rb - 1);  CHECK(s.d.tr_deg == -1 && s.d.tr_semi == -1, "B below the root = one step down");
        { int p = sk_pitch(&s.d, tt, 0, 100) - rb, pc = ((p % 12) + 12) % 12;
          CHECK((0x0AB5 >> pc) & 1, "transposed notes stay in C major (got pitch class %d)", pc); }
        /* playing while held, stopping on the last release */
        for (int k = 0; k < 24; k++) s.keys = 0;
        s.keyplay = 0; s.playing = 0; live = 0;
        sk_key_play(&s, rb);
        CHECK(s.keyplay && s.pos == 0, "a key starts playback from the top");
        for (int t = 0; t < 100; t++) sk_tick(&s, 0);
        CHECK(live >= 1, "notes sound while the key is held");
        sk_key_play(&s, rb + 4);
        sk_key_release(&s, rb);
        CHECK(s.keyplay, "still playing while another key is held");
        sk_key_release(&s, rb + 4);
        CHECK(!s.keyplay && live == 0, "releasing the last key stops it, no stuck notes (live %d)", live);
        sk_play(&s, 1); sk_key_play(&s, rb + 2); sk_key_release(&s, rb + 2);
        CHECK(s.playing && !s.keyplay, "with hold on, releasing a key keeps playing");
        sk_play(&s, 0);
        CHECK(live == 0, "hold off: no stuck notes");
        s.d.tr_deg = 0; s.d.tr_semi = 0;
    }

    /* the default drawing (0.27): valid points, lines that start right, a cursor on the grid, and it saves and loads */
    {
        sk_init(&s); sk_default(&s); rebuild();
        int ok = s.d.npt > 0 && s.d.npt <= SK_MAX_PTS && s.d.pt[0].first, lines = 0;
        for (int i = 0; i < s.d.npt; i++) {
            ok &= s.d.pt[i].x >= 0 && s.d.pt[i].x < SK_COLS && s.d.pt[i].y <= SK_YMAX && s.d.pt[i].x % SK_DX == 0 && s.d.pt[i].y % SK_DY == 0;
            lines += s.d.pt[i].first;
        }
        CHECK(ok, "the default drawing's points are on the knobs' grid");
        CHECK(s.d.cx == 234 && s.d.cy == 52 && !s.pen, "its cursor rests on the dot, pen up");
        static int w[SK_WORDS]; static sk_state u5; sk_init(&u5);
        int k = sk_serialize(&s.d, w, SK_WORDS);
        CHECK(k && sk_parse(&u5.d, w, k) && u5.d.npt == s.d.npt, "it saves and loads (%d points)", s.d.npt);
        printf("default drawing: %d points, %d lines, %d tracks play\n", s.d.npt, lines, sk_front(&s)->n);
        ons = 0; loop(&busy); sk_play(&s, 0); CHECK(ons > 0 && live == 0, "it plays and stops clean (%d notes)", ons);
    }

    /* the corner egg (0.27, Tim): erasing into the top-left corner replaces the drawing with SKETCH+, where it sits
     * on a new install's screen; once per arrival, only while erasing */
    {
        static sk_state ref; sk_init(&ref); sk_default(&ref);
        sk_init(&s); line(60, 100, 120, 100); int base = s.d.npt;
        s.d.off = 10; s.erase = 1; s.d.cx = 8; s.d.cy = SK_YMAX; s.egg = 0;   /* 2 detents: 4 columns */
        sk_turn(&s, 1, -2, 0);
        CHECK(s.d.cx == 4 && s.d.npt == base && !s.egg, "erasing near the corner: nothing yet");
        sk_turn(&s, 1, -2, 0);
        CHECK(s.d.cx == 0 && s.egg && s.egg_from == 0 && s.egg_to == ref.d.npt && s.d.npt == ref.d.npt, "erasing into it: the egg replaces the drawing (%d points)", s.d.npt);
        int same = 1;
        for (int i = 0; i < ref.d.npt; i++) { sk_pt p = s.d.pt[i], q = ref.d.pt[i]; same &= p.x + s.d.off == q.x && p.y == q.y && p.first == q.first; }
        CHECK(same, "it lands where a new install shows it, whatever the offset");
        CHECK(sk_lines(&s.d) == 29, "the line drawn before is gone (%d lines)", sk_lines(&s.d));
        CHECK(s.erase && s.d.cx == 0 && s.d.cy == SK_YMAX && s.changed && s.d.off == 10, "erasing, the cursor and the offset stay; it saves");
        s.egg = 0; sk_turn(&s, 1, -3, 0); sk_turn(&s, 2, 2, 0);
        CHECK(!s.egg && s.d.npt == ref.d.npt, "staying in the corner doesn't draw it again");
        sk_turn(&s, 2, -1, 0); sk_turn(&s, 2, 1, 0);
        CHECK(s.egg && s.d.npt == ref.d.npt, "coming back up into it does (white): replaced again, %d points", s.d.npt);
        sk_init(&s); s.d.cx = 4; s.d.cy = SK_YMAX; sk_turn(&s, 1, -2, 0);
        CHECK(!s.egg && s.d.npt == 2, "drawing into the corner just draws");
        sk_init(&s); s.erase = 1; s.d.cx = 4; s.d.cy = SK_YMAX; sk_turn(&s, 1, -2, 1);
        CHECK(!s.egg && s.d.npt == 0, "moving into it with Shift (no erasing) doesn't");
        sk_init(&s); s.erase = 1; s.d.cx = 0; s.d.cy = SK_YMAX - 4; sk_turn(&s, 2, 1, 0); rebuild();
        static int w[SK_WORDS]; static sk_state u6; sk_init(&u6);
        int k = sk_serialize(&s.d, w, SK_WORDS);
        CHECK(s.egg && k && sk_parse(&u6.d, w, k) && u6.d.npt == ref.d.npt, "erasing up into it on an empty drawing: the egg, and it saves");
        ons = 0; loop(&busy); sk_play(&s, 0); CHECK(ons > 0 && live == 0, "it plays");
    }

    /* the top-right egg (0.27, Tim): erasing into it gives the riff; its notes are the horizontal lines only, as long
     * as drawn, in order: F# F# D B, B, E, E, E G# G# A B (semitones above key 1, F) */
    {
        static const int want_p[12] = { 13, 13, 9, 6, 6, 11, 11, 11, 15, 15, 16, 18 };
        static const int want_x0[12] = { 0, 18, 32, 48, 80, 112, 144, 176, 192, 206, 224, 240 };
        static const int want_x1[12] = { 6, 28, 40, 60, 94, 120, 154, 184, 196, 216, 228, 248 };
        sk_init(&s); line(60, 100, 120, 100);
        s.erase = 1; s.d.cx = 250; s.d.cy = SK_YMAX; s.egg = 0;
        sk_turn(&s, 1, 1, 0); CHECK(s.d.cx == 252 && !s.egg, "next to the top-right corner: nothing yet");
        sk_turn(&s, 1, 1, 0); CHECK(s.d.cx == 254 && s.egg && s.egg_from == 0 && s.egg_to == s.d.npt, "erasing into it draws the riff (%d points)", s.d.npt);
        s.egg = 0; sk_turn(&s, 1, 1, 0); CHECK(s.d.cx == 255 && !s.egg, "the last column is the same corner: once");
        rebuild(); const sk_tracks *t = sk_front(&s);
        CHECK(sk_lines(&s.d) == 34 && t->n == 12, "34 strokes, 12 of them sound (%d lines, %d tracks)", sk_lines(&s.d), t->n);
        rec = 1; rec_n = 0; ons = 0;
        { int L = sk_len(&s.d); sk_play(&s, 1); for (int i = 0; i < L; i++) { cur_x = sk_play_x(&s.d, s.pos); sk_tick(&s, 0); } cur_x = 256; sk_play(&s, 0); }
        rec = 0;
        int ok = rec_n == 12;
        for (int i = 0; ok && i < 12; i++)
            ok = rec_p[i] == want_p[i] && abs(rec_x0[i] - want_x0[i]) <= 1 && abs(rec_x1[i] - want_x1[i]) <= 1;
        CHECK(ok, "it plays the riff: %d notes", rec_n);
        if (!ok) for (int i = 0; i < rec_n; i++) printf("  note %d: pitch %d, columns %d..%d\n", i, rec_p[i], rec_x0[i], rec_x1[i]);
        CHECK(live == 0, "and stops clean");
        for (int o = 1; o < 256; o += 37) {                /* at any offset: on screen in the same place, the same notes */
            sk_init(&s); s.d.off = (uint8_t)o; s.erase = 1; s.d.cx = 254; s.d.cy = SK_YMAX - 4; sk_turn(&s, 2, 1, 0); rebuild();
            rec = 1; rec_n = 0;
            { int L = sk_len(&s.d); sk_play(&s, 1); for (int i = 0; i < L; i++) { cur_x = sk_play_x(&s.d, s.pos); sk_tick(&s, 0); } sk_play(&s, 0); }
            rec = 0;
            int same = rec_n == 12;
            for (int i = 0; same && i < 12; i++) same = rec_p[i] == want_p[i] && abs(rec_x0[i] - want_x0[i]) <= 1;
            CHECK(same, "offset %d: the riff, on screen where drawn (%d notes)", o, rec_n);
        }
    }

    /* the bottom eggs (0.28, Tim): the guy bottom left, the snake bottom right; both play and stop clean */
    {
        sk_init(&s); s.erase = 1; s.d.cx = 2; s.d.cy = 0; sk_turn(&s, 1, -1, 0); rebuild();
        CHECK(s.egg && s.d.npt > 250 && s.d.npt < 400 && s.d.cx == 0 && s.d.cy == 0, "bottom left: the guy (%d points, %d lines)", s.d.npt, sk_lines(&s.d));
        printf("the guy: %d points, %d lines, %d tracks play\n", s.d.npt, sk_lines(&s.d), sk_front(&s)->n);
        ons = 0; loop(&busy); sk_play(&s, 0); CHECK(ons > 0 && live == 0, "the guy plays and stops clean");
        sk_init(&s); s.erase = 1; s.d.cx = 254; s.d.cy = 4; sk_turn(&s, 2, -1, 0); rebuild();
        CHECK(s.egg && s.d.npt > 300 && s.d.npt <= 480, "bottom right: the snake (%d points, %d lines)", s.d.npt, sk_lines(&s.d));
        const sk_tracks *t = sk_front(&s); int kb = -1, kt = -1;
        for (int k = 0; k < t->n; k++) { if (t->line[k] == 0 && t->rank[k] == 0) kb = k; if (t->line[k] == 1 && t->rank[k] == 0) kt = k; }
        printf("the snake: %d points, %d lines, %d tracks play\n", s.d.npt, sk_lines(&s.d), t->n);
        CHECK(kb >= 0 && kt >= 0, "its two body edges each get a track");
        /* PITCH 100 % (root C, MAJOR, 3 octaves): troughs C + G, crests G + E (semitones above key 1, F: C 7, G 14, E 23) */
        static const int ext[7] = { 26, 60, 94, 126, 158, 194, 224 };
        s.d.amt_p = 100; int ok = 1, lo_ok = 1;
        for (int i = 0; i < 7 && kb >= 0 && kt >= 0; i++) {
            int bb = -1, tt = -1, crest = i & 1;
            for (int x = ext[i] - 6; x <= ext[i] + 6; x++) {
                int pb = sk_pitch(&s.d, t, kb, x), pt = sk_pitch(&s.d, t, kt, x);
                if (pb >= 0 && (bb < 0 || (crest ? pb > bb : pb < bb))) bb = pb;
                if (pt >= 0 && (tt < 0 || (crest ? pt > tt : pt < tt))) tt = pt;
            }
            if (bb != (crest ? 14 : 7) || tt != (crest ? 23 : 14)) { ok = 0; printf("  extreme %d (column %d): bottom %d, top %d\n", i, ext[i], bb, tt); }
        }
        for (int x = ext[0]; x <= ext[6] && kb >= 0 && kt >= 0; x++) {
            int pb = sk_pitch(&s.d, t, kb, x), pt = sk_pitch(&s.d, t, kt, x);
            if ((pb >= 0 && (pb < 7 || pb > 14)) || (pt >= 0 && (pt < 14 || pt > 23))) lo_ok = 0;
        }
        CHECK(ok, "at PITCH 100 %%: the troughs play C + G, the crests G + E");
        { int ok2 = 1; s.d.scale = 0;                       /* chromatic too: every extreme's nearest semitone is right */
          for (int i = 0; i < 7 && kb >= 0 && kt >= 0; i++) {
              int crest = i & 1, bb = -1, tt = -1;
              for (int x = ext[i] - 6; x <= ext[i] + 6; x++) {
                  int pb = sk_pitch(&s.d, t, kb, x), pt = sk_pitch(&s.d, t, kt, x);
                  if (pb >= 0 && (bb < 0 || (crest ? pb > bb : pb < bb))) bb = pb;
                  if (pt >= 0 && (tt < 0 || (crest ? pt > tt : pt < tt))) tt = pt;
              }
              ok2 &= bb == (crest ? 14 : 7) && tt == (crest ? 23 : 14);
          }
          s.d.scale = 1; CHECK(ok2, "and in CHROM"); }
        CHECK(lo_ok, "and in between, the bottom edge stays within C..G and the top within G..E");
        s.d.amt_p = 0; printf("  at PITCH 0 %%, the extremes (bottom / top):");
        for (int i = 0; i < 7 && kb >= 0; i++) {
            int x = ext[i]; printf(" %d/%d", sk_pitch(&s.d, t, kb, x), sk_pitch(&s.d, t, kt, x));
        }
        printf("\n");
        ons = 0; loop(&busy); sk_play(&s, 0); CHECK(ons > 0 && live == 0, "the snake plays and stops clean");
    }

    /* shake: the lines go, the QUANTIZE page is new again and the cursor goes back to far left, halfway up; speed and direction stay */
    {
        sk_clear(&s); line(10, 40, 200, 180);
        s.d.div = 5; s.d.bars = 2; s.d.scale = 4; s.d.oct = 1; s.d.root = 7; s.d.amt_t = 60; s.d.amt_p = 80; s.d.off = 30;
        s.d.speed = 4; s.d.dir = 2; s.d.cx = 99; s.d.cy = 50; s.changed = 0;
        sk_shake(&s);
        CHECK(s.d.npt == 0 && s.changed, "shake clears the lines and marks the state to save");
        CHECK(s.d.div == 3 && s.d.bars == 0 && s.d.scale == 1 && s.d.oct == 3 && s.d.root == 0, "shake resets the QUANTIZE settings");
        CHECK(s.d.amt_t == 0 && s.d.amt_p == 0 && s.d.off == 0, "shake resets TIME, PITCH and offset to 0");
        CHECK(s.d.cx == 0 && s.d.cy == SK_YMAX / 2, "shake puts the cursor back at far left, halfway up");
        { sk_state f; sk_init(&f); CHECK(s.d.cx == f.d.cx && s.d.cy == f.d.cy, "shake cursor matches a new sketch's"); }
        CHECK(s.d.speed == 4 && s.d.dir == 2, "shake keeps speed and direction");
        sk_draw u; int w[SK_WORDS], n = sk_serialize(&s.d, w, SK_WORDS);
        CHECK(sk_parse(&u, w, n) && u.amt_t == 0 && u.div == 3 && u.npt == 0, "the reset state saves and loads");
    }

    /* root with octave: turning past C changes the octave; a key sets root and octave; saved and loaded */
    {
        char nm[8]; sk_init(&s); s.page = SK_PAGE_QUANT;
        { sk_state q; sk_init(&q); q.page = SK_PAGE_QUANT; int o = q.d.oct, b = q.d.bars, f = q.d.off;
          sk_turn(&q, 0, -1, 1); sk_turn(&q, 2, 3, 1); sk_turn(&q, 3, 1, 1);
          CHECK(q.d.oct == o - 1 && q.d.off == (uint8_t)(f + 6) && q.d.bars == b + 1,
                "Quantize + Shift (0.24): blue octaves, white offset, red bars"); }
        CHECK(s.d.root == 0 && !strcmp((sk_root_name(&s.d, nm), nm), "C"), "root starts at C, got %s", nm);
        sk_turn(&s, 1, -1, 1); sk_root_name(&s.d, nm); CHECK(s.d.root == -1 && !strcmp(nm, "B-1"), "one down from C is B-1, got %s", nm);
        for (int i = 0; i < 11; i++) sk_turn(&s, 1, -1, 1);
        sk_root_name(&s.d, nm); CHECK(s.d.root == -12 && !strcmp(nm, "C-1"), "twelve down from C is C-1, got %s", nm);
        for (int i = 0; i < 24; i++) sk_turn(&s, 1, 1, 1);
        sk_root_name(&s.d, nm); CHECK(!strcmp(nm, "C+1"), "twelve up from C is C+1, got %s", nm);
        CHECK(sk_root_base(&s.d) == 19 && sk_root_key(&s.d) == 7, "C+1 sounds an octave up; its home key stays C");
        for (int i = 0; i < 200; i++) sk_turn(&s, 1, 1, 1);
        sk_root_name(&s.d, nm); CHECK(s.d.root == SK_ROOT_MAX && !strcmp(nm, "B+4"), "top is B+4, got %s", nm);
        sk_key_root(&s, 9, 0); sk_root_name(&s.d, nm); CHECK(!strcmp(nm, "D"), "key 10 at octave 0 is D, got %s", nm);
        sk_key_root(&s, 19, -2); sk_root_name(&s.d, nm); CHECK(!strcmp(nm, "C-1"), "upper C at octave -2 is C-1, got %s", nm);
        sk_key_root(&s, 0, 0); sk_root_name(&s.d, nm); CHECK(!strcmp(nm, "F-1"), "key 1 (F) at octave 0 is F-1, got %s", nm);
        static int w[SK_WORDS]; static sk_state u4; sk_init(&u4); s.d.root = -30;
        int k = sk_serialize(&s.d, w, SK_WORDS);
        CHECK(w[7] >= 0 && sk_parse(&u4.d, w, k) && u4.d.root == -30, "a low root saves and loads");
        w[0] = 3; w[7] = 9; CHECK(sk_parse(&u4.d, w, k) && u4.d.root == 9, "a version 3 root (no octave) still loads");
    }

    /* 0.29 (Tim): more than 16 tracks' worth of lines. The eggs dropped whole letters (SKETCH+ needs 36, the guy 38);
     * now every column of every line plays, at every division, bar count and offset */
    {
        static const char *const nm[4] = { "SKETCH+", "the riff", "the guy", "the snake" };
        for (int e = 0; e < 4; e++) {
            int bad = 0, worst = 0;
            for (int dv = 0; dv < SK_DIVS; dv++) for (int b = 0; b < SK_BARS; b++) for (int o = 0; o < SK_COLS; o += 34) {
                sk_init(&s); sk_egg(&s, e); s.d.div = (uint8_t)dv; s.d.bars = (uint8_t)b; s.d.off = (uint8_t)o; rebuild();
                int n = lost(&s.d, sk_front(&s)); if (n) bad++; if (n > worst) worst = n;
            }
            CHECK(!bad, "%s: every column plays (%d settings lose some, worst %d crossings)", nm[e], bad, worst);
        }
        /* 32 short lines in a row, each its own line: all 32 sound, and the 16 past the cap share a track only with
         * lines at least a step away (quantized on their own) */
        sk_init(&s); sk_clear(&s); s.d.div = 5;           /* 1/32: a step is 8 columns, so each 6-column line fills one */
        for (int i = 0; i < 32; i++) line(8 * i, 40 + (i % 5) * 30, 8 * i + 6, 40 + (i % 5) * 30);
        const sk_tracks *t = sk_front(&s);
        CHECK(sk_lines(&s.d) == 32 && t->n == SK_MAX_TRACKS && !lost(&s.d, t), "32 lines all in the tracks (%d lines, %d tracks, %d lost)", sk_lines(&s.d), t->n, lost(&s.d, t));
        int close = 0, n = t->steps;
        for (int k = 0; k < t->n; k++) {
            int prev = -100;
            for (int x = 0; x < SK_COLS; x++) if (t->view[k][x] != SK_EMPTY) {
                int st = x * n / SK_COLS;
                if (x > 0 && t->view[k][x - 1] == SK_EMPTY && prev >= 0 && st - prev < 2) close++;
                prev = st;
            }
        }
        CHECK(close == 0, "lines sharing a track are a step apart (%d too close)", close);
        ons = 0; loop(0); sk_play(&s, 0);
        CHECK(ons == 32 && live == 0, "32 lines, 32 notes (%d)", ons);
        s.d.amt_t = 100; ons = 0; loop(0); sk_play(&s, 0);
        CHECK(ons == 32, "at 100 %% TIME, still 32 (%d)", ons);
        s.d.amt_t = 0;
        /* up to 16, nothing changes: one track per line and crossing, as before */
        sk_clear(&s);
        for (int i = 0; i < 16; i++) line(8 * i, 40 + (i % 5) * 30, 8 * i + 6, 40 + (i % 5) * 30);
        t = sk_front(&s); int own = t->n == 16;
        for (int k = 0; k < t->n; k++) own &= t->line[k] == k && t->rank[k] == 0;
        CHECK(own, "16 lines, 16 tracks of their own");
    }

    /* tilt (0.30, Tim): smooth lines from the tilted path, erasing along it, Shift only moves, the speed curve */
    {
        /* straight paths at any angle, in small steps as the frames give them: one segment */
        static const int ang[6][2] = { { 10, 0 }, { 10, 3 }, { 7, 7 }, { 3, 10 }, { 10, -6 }, { -9, 4 } };
        for (int a = 0; a < 6; a++) {
            sk_init(&s); sk_clear(&s); s.d.cx = 128; s.d.cy = 120;
            int32_t fx = 128 * 256 + 128, fy = 120 * 256 + 128;
            for (int i = 0; i < 400; i++) {
                fx += ang[a][0] * 256 / 40; fy += ang[a][1] * 3 * 256 / 40;     /* screen-straight */
                if (fx < 0 || fx > 255 * 256 || fy < 0 || fy > 240 * 256) break;
                sk_tilt_to(&s, fx, fy, 0);
            }
            CHECK(s.d.npt == 2, "a straight tilt (%d, %d): one segment, got %d points", ang[a][0], ang[a][1], s.d.npt);
        }
        /* a circle: few points, and the drawing keeps within a unit and a half of the path */
        sk_init(&s); sk_clear(&s);
        { int R = 30, n = 0, worst = 0; double px[800], py[800];
          for (int i = 0; i <= 720; i++) {
              double t = i * 3.14159265 / 360, ux = 128 * 1.1875 + R * __builtin_cos(t), uy = 40 + R * __builtin_sin(t);
              int32_t qx = (int32_t)(ux / 1.1875 * 256 + 128), qy = (int32_t)(uy * 3 * 256 + 128);
              if (!i) { s.d.cx = (uint8_t)(qx >> 8); s.d.cy = (uint8_t)(qy >> 8); }
              else sk_tilt_to(&s, qx, qy, 0);
              px[n] = ux; py[n] = uy; n++;
          }
          for (int i = 0; i < n; i++) {                 /* each path sample's distance to the drawn polyline (units) */
              double best = 1e9;
              for (int k = 0; k + 1 < s.d.npt; k++) {
                  double ax = s.d.pt[k].x * 1.1875, ay = s.d.pt[k].y / 3.0, bx = s.d.pt[k + 1].x * 1.1875, by = s.d.pt[k + 1].y / 3.0;
                  double vx = bx - ax, vy = by - ay, l2 = vx * vx + vy * vy, u = l2 ? ((px[i] - ax) * vx + (py[i] - ay) * vy) / l2 : 0;
                  if (u < 0) u = 0; if (u > 1) u = 1;
                  double dx = ax + u * vx - px[i], dy = ay + u * vy - py[i], dd = __builtin_sqrt(dx * dx + dy * dy);
                  if (dd < best) best = dd;
              }
              if (best * 100 > worst) worst = (int)(best * 100);
          }
          printf("tilt: a circle of 30 units drawn in %d points, at most %d.%02d units off\n", s.d.npt, worst / 100, worst % 100);
          CHECK(sk_lines(&s.d) == 1 && s.d.npt >= 12 && s.d.npt <= 60, "a tilted circle, one line of few points (%d)", s.d.npt);
          CHECK(worst <= 150, "it keeps to the path (%d.%02d units)", worst / 100, worst % 100); }
        /* doubling back: a new segment, not a shorter one */
        sk_init(&s); sk_clear(&s); s.d.cx = 50; s.d.cy = 120;
        for (int x = 51; x <= 100; x++) TL(x, 120, 0);
        for (int x = 99; x >= 70; x--) TL(x, 120, 0);
        CHECK(s.d.npt == 3 && s.d.pt[1].x == 100 && s.d.pt[2].x == 70, "back over itself: 3 points (%d)", s.d.npt);
        rebuild(); CHECK(sk_front(&s)->n == 2, "and it plays twice there (%d tracks)", sk_front(&s)->n);
        /* after a knob's line, tilt goes on from the cursor with a segment of its own */
        sk_init(&s); sk_clear(&s); s.d.cx = 20; s.d.cy = 100;
        sk_turn(&s, 1, 5, 0); TL(40, 130, 0);
        CHECK(s.d.npt == 3 && sk_lines(&s.d) == 1 && s.d.pt[2].x == 40 && s.d.pt[2].y == 130, "knobs, then tilt: one line (%d points)", s.d.npt);
        /* Shift: it only moves (the pen lifts) */
        TL(90, 60, 1);
        CHECK(s.d.npt == 3 && !s.pen && s.d.cx == 90 && s.d.cy == 60, "Shift + tilt only moves");
        TL(120, 60, 0);
        CHECK(sk_lines(&s.d) == 2, "then the next tilt is a new line (%d lines)", sk_lines(&s.d));
        /* erasing along the way, even a big step at once */
        sk_init(&s); sk_clear(&s); line(0, 120, 255, 120); s.erase = 1; s.d.cx = 100; s.d.cy = 200;
        TL(100, 40, 0); rebuild();
        { const sk_tracks *t = sk_front(&s); int gap = 1; for (int k = 0; k < t->n; k++) if (t->view[k][100] != SK_EMPTY) gap = 0;
          CHECK(gap && sk_lines(&s.d) == 2, "tilting the eraser across a line cuts it (%d lines)", sk_lines(&s.d)); }
        /* into a corner while erasing: the egg */
        sk_init(&s); sk_clear(&s); s.erase = 1; s.d.cx = 10; s.d.cy = 230;
        TL(0, 240, 0);
        CHECK(s.egg && s.d.npt == 175, "erasing into the top-left corner by tilt brings SKETCH+ (%d)", s.d.npt);
        /* out of points: the cursor stays */
        sk_init(&s); sk_clear(&s); s.d.cx = 0; s.d.cy = 0;
        { static const int sq[4][2] = { { 20, 10 }, { 20, 30 }, { 10, 30 }, { 10, 10 } }; int ok = 1, i = 0;   /* round a square: a bend at each corner */
          s.d.cx = 10; s.d.cy = 10; while (ok && s.d.npt < SK_MAX_PTS) { ok = TL(sq[i & 3][0], sq[i & 3][1], 0); i++; }
          int np = s.d.npt, cx = s.d.cx; ok = TL(cx == 20 ? 10 : 20, s.d.cy, 0);
          CHECK(np == SK_MAX_PTS && !ok && s.d.cx == cx, "out of points: tilt stops (%d points)", np); }
        /* speed: nothing within 3 degrees; then faster the more it tilts; the knob scales it */
        CHECK(sk_tilt_v(SK_TILT_DEAD, 5) == 0 && sk_tilt_v(500, 9) == 0, "no movement inside 3 degrees");
        { int v10 = sk_tilt_v(2845, 5), v25 = sk_tilt_v(6924, 5);   /* 16384 sin 10, sin 25 */
          printf("tilt speed: 10 degrees %d.%d units a second (across in %d.%d s), 25 degrees %d (across in %d.%d s)\n",
                 v10 / 256, v10 * 10 / 256 % 10, 304 * 10 * 256 / v10 / 10, 304 * 10 * 256 / v10 % 10, v25 / 256, 304 * 10 * 256 / v25 / 10, 304 * 10 * 256 / v25 % 10);
          CHECK(v10 > 30 * 256 && v10 < 45 * 256 && v25 > 120 * 256 && v25 < 170 * 256, "10 and 25 degrees: about 38 and 150 units a second");
          CHECK(sk_tilt_v(2845, 9) > 3 * v10 && sk_tilt_v(2845, 1) < v10 / 3, "SLICK 1 and 9: a quarter and 4 x");
          int v4 = sk_tilt_v(2845, SK_SLICK_DEFAULT);
          printf("SLICK %d (the default): 10 degrees across in %d.%d s\n", SK_SLICK_DEFAULT, 304 * 10 * 256 / v4 / 10, 304 * 10 * 256 / v4 % 10);
          CHECK(sk_tilt_v(16384, 9) == 400 * 256, "at most 400 units a second"); }
        /* EDGE (0.33, Tim): STOP holds the cursor at the edge, ROLL brings it round, BOING bounces it */
        { sk_ball b = { { 250 * 256, 120 * 256 }, { 0, 0 }, { 0, 0 }, { 0, 0 } };
          for (int i = 0; i < 100; i++) sk_ball_step(&b, 5000, 0, 4, SK_EDGE_STOP, 160);
          CHECK(b.f[0] == SK_COLS * 256 - 1 && !b.bnc[0], "STOP: it stays at the edge");
          /* ROLL: off the right edge, a new line from the left at the same height; off the bottom, from the top */
          sk_init(&s); sk_clear(&s); s.d.cx = 240; s.d.cy = 200;
          sk_ball r = { { 240 * 256 + 128, 200 * 256 + 128 }, { 0, 0 }, { 0, 0 }, { 0, 0 } };
          int32_t px = r.f[0], py = r.f[1]; int wide = 0;
          for (int i = 0; i < 300; i++) {                 /* 4.8 s */
              sk_ball_step(&r, 5000, -1500, 4, SK_EDGE_ROLL, 160);
              int32_t fx = r.f[0], fy = r.f[1];
              CHECK(sk_tilt_path(&s, &fx, &fy, px, py, 0), "ROLL draws");
              r.f[0] = fx; r.f[1] = fy; px = fx; py = fy;
          }
          for (int k = 0; k + 1 < s.d.npt; k++) if (!s.d.pt[k + 1].first && s.d.pt[k + 1].x - s.d.pt[k].x < -20) wide++;   /* drawn back across */
          int ends_r = 0, starts_l = 0, ends_b = 0, starts_t = 0;
          for (int k = 0; k < s.d.npt; k++) {
              int last = k + 1 == s.d.npt || s.d.pt[k + 1].first;
              if (last && s.d.pt[k].x == 255) ends_r++;
              if (s.d.pt[k].first && s.d.pt[k].x == 0) starts_l++;
              if (last && s.d.pt[k].y == 0) ends_b++;
              if (s.d.pt[k].first && s.d.pt[k].y == SK_YMAX) starts_t++;
          }
          printf("ROLL: %d lines (%d off the right, %d off the bottom)\n", sk_lines(&s.d), ends_r, ends_b);
          CHECK(!wide && ends_r >= 1 && starts_l >= 1 && ends_b >= 1 && starts_t >= 1, "ROLL: round both ways, no line across the canvas (%d %d %d %d, %d wide)", ends_r, starts_l, ends_b, starts_t, wide);
          { int ok = 1; for (int k = 0; k + 1 < s.d.npt; k++) if (s.d.pt[k + 1].first && s.d.pt[k].x == 255 && s.d.pt[k + 1].x == 0 && abs(s.d.pt[k + 1].y - s.d.pt[k].y) > 2) ok = 0;
            CHECK(ok, "ROLL: back in on the left at the same height"); }
          /* BOING: tilted into the right edge it bounces back, each bounce smaller, then rests; never faster than the tilt */
          sk_ball g = { { 200 * 256, 120 * 256 }, { 0, 0 }, { 0, 0 }, { 0, 0 } };
          int32_t ux, uy; sk_tilt_vel(5000, 0, 4, &ux, &uy);
          int bounces = 0, rested = -1, runaway = 0, peak[8] = { 0 }; int32_t low = 1 << 30, pw = 0;
          for (int i = 0; i < 400; i++) {                 /* 6.4 s */
              int was = g.bnc[0];
              sk_ball_step(&g, 5000, 0, 4, SK_EDGE_BOING, 160);
              if (g.bnc[0] && g.w[0] < 0 && (!was || pw > 0)) {   /* it hit the edge: a bounce */
                  if (bounces && bounces <= 8) peak[bounces - 1] = SK_COLS * 256 - 1 - low;
                  bounces++; low = 1 << 30;
              }
              if (g.bnc[0] && g.f[0] < low) low = g.f[0];
              if (g.bnc[0] && absi_t(g.w[0]) > ux + ux / 20) runaway++;
              if (g.rest[0] && rested < 0) { rested = i; if (bounces && bounces <= 8) peak[bounces - 1] = SK_COLS * 256 - 1 - low; }
              pw = g.bnc[0] ? g.w[0] : 0;
          }
          printf("BOING: %d bounces, back %d.%02d, %d.%02d, %d.%02d columns, at rest after %d.%02d s\n", bounces,
                 peak[0] / 256, peak[0] % 256 * 100 / 256, peak[1] / 256, peak[1] % 256 * 100 / 256, peak[2] / 256, peak[2] % 256 * 100 / 256, rested * 16 / 1000, rested * 16 % 1000 / 10);
          CHECK(bounces >= 2 && peak[0] > peak[1] && peak[1] > peak[2], "BOING: bounces, each smaller (%d)", bounces);
          CHECK(rested > 0 && rested * 16 < 5500 && g.rest[0] == 1 && g.f[0] == SK_COLS * 256 - 1, "BOING: at rest at the edge in under 5.5 s (under a second to get there)");
          CHECK(peak[0] >= 10 * 256, "BOING: a first bounce of 10 columns or more at this tilt (Tim: bigger boing)");
          CHECK(!runaway, "BOING: never faster than the tilt (%d steps)", runaway);
          for (int i = 0; i < 60; i++) sk_ball_step(&g, 5000, 0, 4, SK_EDGE_BOING, 160);
          CHECK(g.rest[0] && g.f[0] == SK_COLS * 256 - 1, "BOING: still pressed there, it lies still");
          for (int i = 0; i < 30; i++) sk_ball_step(&g, -5000, 0, 4, SK_EDGE_BOING, 160);
          CHECK(!g.rest[0] && g.f[0] < 240 * 256, "BOING: tilted away, it rolls off");
          /* EDGE saves and loads; a save from before has STOP */
          static int w2[SK_WORDS]; static sk_state u2;
          sk_init(&s); CHECK(s.d.edge == SK_EDGE_STOP, "EDGE starts at STOP");
          s.d.edge = SK_EDGE_BOING; int k2 = sk_serialize(&s.d, w2, SK_WORDS);
          sk_init(&u2); CHECK(sk_parse(&u2.d, w2, k2) && u2.d.edge == SK_EDGE_BOING, "EDGE saves and loads");
          w2[15] = 0; CHECK(sk_parse(&u2.d, w2, k2) && u2.d.edge == SK_EDGE_STOP, "a save from before EDGE: STOP");
          CHECK(!strcmp(sk_edge_name[0], "BOING") && !strcmp(sk_edge_name[1], "STOP") && !strcmp(sk_edge_name[2], "ROLL"), "BOING, STOP, ROLL"); }
        /* SLICK is saved (0.33): a new sketch has Tim's 4, a save keeps it, a save from before has none (4), a shake keeps it */
        { static int w[SK_WORDS]; static sk_state u;
          sk_init(&s); CHECK(s.d.slick == SK_SLICK_DEFAULT && SK_SLICK_DEFAULT == 4, "SLICK starts at 4");
          s.d.slick = 7; int k = sk_serialize(&s.d, w, SK_WORDS);
          sk_init(&u); CHECK(sk_parse(&u.d, w, k) && u.d.slick == 7, "SLICK saves and loads (%d)", u.d.slick);
          w[14] = 0; CHECK(sk_parse(&u.d, w, k) && u.d.slick == SK_SLICK_DEFAULT, "a save from before SLICK loads with 4");
          w[14] = 12; CHECK(sk_parse(&u.d, w, k) && u.d.slick == SK_SLICK_DEFAULT, "out of range: 4");
          s.d.slick = 7; sk_shake(&s); CHECK(s.d.slick == 7, "a shake keeps SLICK"); }
        { int32_t fx = 0, fy = 0; sk_tilt_step(2845, 0, 5, 10000, &fx, &fy);    /* a second, in one step: dt is capped */
          int32_t gx = 0, gy = 0; for (int i = 0; i < 20; i++) sk_tilt_step(2845, 0, 5, 500, &gx, &gy);
          CHECK(gy == 0 && gx > 0 && fx * 19 < gx, "right tilt moves right only; a long gap counts as 50 ms (%d, %d)", (int)fx, (int)gx);
          int32_t hx = 0, hy = 0; sk_tilt_step(2012, 2012, 5, 160, &hx, &hy);
          CHECK(hx > 0 && hy > 0 && hy > hx, "diagonal: both ways (a height is smaller than a column)"); }
    }

    /* INT (0.34, Tim): the leftmost scale, left of CHROM; it follows the OP-1's own key and scale */
    {
        sk_init(&s); s.page = SK_PAGE_QUANT; sk_set_harmony(0, 0, 0);
        CHECK(s.d.scale == 1, "MAJOR to start");
        sk_turn(&s, 1, -1, 0); CHECK(s.d.scale == 0, "left of MAJOR: CHROM");
        sk_turn(&s, 1, -1, 0); CHECK(s.d.scale == SK_SCALE_INT && !strcmp(sk_scale_name[s.d.scale], "INT"), "then INT");
        sk_turn(&s, 1, -3, 0); CHECK(s.d.scale == SK_SCALE_INT, "INT is the left end");
        sk_turn(&s, 1, 2, 0); CHECK(s.d.scale == 1, "two right: MAJOR again");
        sk_turn(&s, 1, 30, 0); CHECK(s.d.scale == 9, "WHOLE is still the right end");
        /* INT with nothing to follow: every note, from Sketch+'s own root, which still turns */
        s.d.scale = SK_SCALE_INT; s.d.root = 0; uint8_t rows[64];
        CHECK(sk_rows(&s.d, rows) == 12 * s.d.oct + 1 && !sk_follows(&s.d), "INT, the OP-1's Scale off: chromatic");
        sk_turn(&s, 1, 2, 1); CHECK(s.d.root == 2, "and ROOT turns (%d)", s.d.root);
        /* the OP-1 on D major: INT follows it; ROOT is D and doesn't change */
        s.d.root = 5; sk_set_harmony(1, 2, 0xAB5);
        char nm[8]; sk_root_name(&s.d, nm);
        CHECK(sk_follows(&s.d) && !strcmp(nm, "D") && sk_root_base(&s.d) == 9, "INT follows D major (root %s)", nm);
        sk_turn(&s, 1, 3, 1); sk_key_root(&s, 9, 0);
        CHECK(s.d.root == 5, "ROOT can't change while following (a turn, a key)");
        sk_clear(&s); line(0, 0, 255, 240); s.d.amt_t = 0; s.d.amt_p = 100; s.d.oct = 2; rebuild();
        { const sk_tracks *t = sk_front(&s); int off = 0, n = 0;
          for (int x = 0; x < SK_COLS; x += 7) { int p = sk_pitch(&s.d, t, 0, x); if (p < 0) continue; n++;
              int pc = ((p + 5) % 12 + 12) % 12;          /* key 1 is F */
              if (!((0xAB5 >> ((pc - 2 + 12) % 12)) & 1)) off++; }
          CHECK(n > 20 && !off, "100 %% PITCH: every note in D major (%d of %d off)", off, n);
          /* off the page, a key transposes, staying in the OP-1's key */
          sk_key_play(&s, sk_root_key(&s.d) + 2); off = 0;
          for (int x = 0; x < SK_COLS; x += 7) { int p = sk_pitch(&s.d, t, 0, x); if (p < 0) continue;
              int pc = ((p + 5) % 12 + 12) % 12; if (!((0xAB5 >> ((pc - 2 + 12) % 12)) & 1)) off++; }
          CHECK(!off && s.d.tr_deg == 1, "a key up a step: still in D major (%d off, %d steps)", off, s.d.tr_deg);
          sk_key_release(&s, sk_root_key(&s.d) + 2);
          /* the OP-1 changes key while it plays: it follows at once */
          sk_set_harmony(1, 9, 0x5AD); sk_root_name(&s.d, nm); off = 0;
          for (int x = 0; x < SK_COLS; x += 7) { int p = sk_pitch(&s.d, t, 0, x); if (p < 0) continue;
              int pc = ((p + 5) % 12 + 12) % 12; if (!((0x5AD >> ((pc - 9 + 12) % 12)) & 1)) off++; }
          CHECK(!strcmp(nm, "A") && !off, "the OP-1 on A minor: it follows (%s, %d off)", nm, off); }
        /* INT saves; a shake goes back to MAJOR */
        { static int w3[SK_WORDS]; static sk_state u3; int k3 = sk_serialize(&s.d, w3, SK_WORDS);
          sk_init(&u3); CHECK(sk_parse(&u3.d, w3, k3) && u3.d.scale == SK_SCALE_INT, "INT saves and loads"); }
        sk_shake(&s); CHECK(s.d.scale == 1, "a shake: MAJOR");
        sk_set_harmony(0, 0, 0);
    }

    /* the liquid (0.35, Tim: drawing on a dish of thick liquid and shaking it) */
    {
        static sk_fluid f; static int bx[64], by[64];
        #define START(k) ({ int k_ = (k), i_ = 0; for (; i_ < s.d.npt; i_++) if (s.d.pt[i_].first && k_-- == 0) break; i_; })
        sk_init(&s); sk_clear(&s); line(10, 180, 246, 180);
        for (int x = 2; x < 250; x += 12) { s.pen = 0; s.d.cx = (uint8_t)x; s.d.cy = 100; sk_draw_to(&s, x + 4, 100); }   /* short dashes, wall to wall */
        const int np0 = s.d.npt, nl = sk_lines(&s.d), nd = nl - 1;
        for (int k = 1; k < nl; k++) { bx[k] = s.d.pt[START(k)].x; by[k] = s.d.pt[START(k)].y; }
        sk_fluid_reset(&f);
        CHECK(!sk_fluid_step(&f, &s, 0, 0, 0, 0) && !f.on, "no push: nothing flows");
        for (int i = 0; i < 5; i++) sk_fluid_step(&f, &s, 3000, 0, 0, 0);   /* a gentle push, as one swing of a shake */
        CHECK(f.on && s.d.npt > np0 && sk_lines(&s.d) == nl, "a push starts it, and the long line gets points along it (%d -> %d)", np0, s.d.npt);
        int mid = 0, edge = 0, jump = 0, prev = -999;
        for (int k = 1; k < nl; k++) {
            const int dx = s.d.pt[START(k)].x - bx[k];
            if (k == 1 || k == nl - 1) edge += abs(dx); else if (abs(k - nl / 2) <= 2) mid = mid > dx ? mid : dx;
        }
        for (int k = 1; k < nl; k++) {                     /* neighbours move alike, against how far the middle went */
            const int dx = s.d.pt[START(k)].x - bx[k];
            if (prev != -999 && abs(dx - prev) > 2 + mid / 3) jump++; prev = dx;
        }
        CHECK(mid > 2 && edge < mid && !jump, "pushed right, the middle goes right most, by the walls least, smoothly (%d, %d at the walls, %d jumps)", mid, edge, jump);
        int coast = 0; { static sk_pt was[SK_MAX_PTS]; for (int i = 0; i < s.d.npt; i++) was[i] = s.d.pt[i];
          for (int i = 0; i < 3; i++) sk_fluid_step(&f, &s, 0, 0, 0, 0);
          for (int i = 0; i < s.d.npt; i++) coast |= was[i].x != s.d.pt[i].x; }
        CHECK(coast, "it coasts on a moment after the push");
        int n = 0; while (f.on && n < 600) { sk_fluid_step(&f, &s, 0, 0, 0, 0); n++; }
        int fin = 0; for (int k = 1; k < nl; k++) if (abs(k - nl / 2) <= 2) { int dx = s.d.pt[START(k)].x - bx[k]; fin = fin > dx ? fin : dx; }
        CHECK(!f.on && n < 60 && fin >= mid, "then it settles quickly and stays where it was pushed (0.36: no spring back; %d frames, the middle %d from %d)", n, fin, mid);
        (void)nd;
        /* shaken: it stays warped, on the canvas */
        for (int i = 0; i < 60; i++) sk_fluid_step(&f, &s, (int)(9800 * sin(6.2831853 * 5 * i * 0.016)), (int)(4000 * sin(6.2831853 * 3 * i * 0.016)), 0, 0);
        n = 0; while (f.on && n < 600) { sk_fluid_step(&f, &s, 0, 0, 0, 0); n++; }
        { int warped = 0, ok = 1;
          for (int k = 1; k < nl && k < sk_lines(&s.d); k++) warped += abs(s.d.pt[START(k)].x - bx[k]) + abs(s.d.pt[START(k)].y - by[k]);
          for (int i = 0; i < s.d.npt; i++) ok &= s.d.pt[i].y <= SK_YMAX && s.d.pt[i].x + s.d.off >= 0 && s.d.pt[i].x + s.d.off < SK_COLS;
          CHECK(!f.on && warped > 4 && ok, "a shake leaves it warped (%d), on the canvas", warped); }
        /* the walls stop it */
        for (int i = 0; i < 200; i++) sk_fluid_step(&f, &s, 30000, 30000, 0, 0);
        { int ok = 1; for (int i = 0; i < s.d.npt; i++) ok &= s.d.pt[i].y <= SK_YMAX && s.d.pt[i].x + s.d.off >= 0 && s.d.pt[i].x + s.d.off < SK_COLS;
          CHECK(ok, "pushed hard into a corner, it stays on the canvas"); }
        n = 0; while (f.on && n < 900) { sk_fluid_step(&f, &s, 0, 0, 0, 0); n++; }
        /* tearing: stirred hard, lines break apart, and nothing is left alone to vanish */
        sk_clear(&s); line(20, 120, 236, 120); line(20, 160, 236, 160); line(20, 80, 236, 80); sk_fluid_reset(&f);
        for (int i = 0; i < 120; i++) { const double ph = 6.2831853 * 4 * i * 0.016;
            sk_fluid_step(&f, &s, (int)(16000 * cos(ph)), (int)(16000 * sin(ph)), 0, 0); }
        n = 0; while (f.on && n < 900) { sk_fluid_step(&f, &s, 0, 0, 0, 0); n++; }
        { int lone = 0; for (int i = 0; i < s.d.npt; i++) lone += s.d.pt[i].first && (i + 1 == s.d.npt || s.d.pt[i + 1].first);
          CHECK(sk_lines(&s.d) > 3 && !lone, "stirred hard, the lines tear apart (3 -> %d lines, %d alone)", sk_lines(&s.d), lone); }
        /* tilted while shaken: it pours downhill and stays; flat, it doesn't */
        { int shift[2];
          for (int g = 0; g < 2; g++) {
              sk_clear(&s); for (int x = 60; x < 196; x += 12) { s.pen = 0; s.d.cx = (uint8_t)x; s.d.cy = 120; sk_draw_to(&s, x + 4, 120); }
              int x0 = 0; for (int i = 0; i < s.d.npt; i++) x0 += s.d.pt[i].x; x0 /= s.d.npt;
              sk_fluid_reset(&f);
              for (int i = 0; i < 125; i++) {                 /* eased in and out: it starts and ends at rest, as a hand does */
                  const double u = i / 125.0, e = u < .2 ? u / .2 : u > .8 ? (1 - u) / .2 : 1;
                  sk_fluid_step(&f, &s, (int)(9800 * e * sin(6.2831853 * 5 * i * 0.016)), 0, g ? 5600 : 0, 0); }
              n = 0; while (f.on && n < 600) { sk_fluid_step(&f, &s, 0, 0, 0, 0); n++; }
              int x1 = 0; for (int i = 0; i < s.d.npt; i++) x1 += s.d.pt[i].x; shift[g] = x1 / s.d.npt - x0;
          }
          CHECK(shift[1] > 8 && abs(shift[0]) < shift[1] / 2, "shaken tilted right it pours right and stays (%d), flat not (%d)", shift[1], shift[0]);
          /* left and right pour 3 x as fast as up and down (0.38, Tim: more pronounced): the same tilt, far edge down */
          sk_clear(&s); for (int x = 60; x < 196; x += 12) { s.pen = 0; s.d.cx = (uint8_t)x; s.d.cy = 100; sk_draw_to(&s, x + 4, 100); }
          int y0 = 0; for (int i = 0; i < s.d.npt; i++) y0 += s.d.pt[i].y; y0 /= s.d.npt;
          sk_fluid_reset(&f);
          for (int i = 0; i < 125; i++) { const double u = i / 125.0, e = u < .2 ? u / .2 : u > .8 ? (1 - u) / .2 : 1;
              sk_fluid_step(&f, &s, (int)(9800 * e * sin(6.2831853 * 5 * i * 0.016)), 0, 0, 5600); }
          n = 0; while (f.on && n < 600) { sk_fluid_step(&f, &s, 0, 0, 0, 0); n++; }
          int y1 = 0; for (int i = 0; i < s.d.npt; i++) y1 += s.d.pt[i].y; y1 = y1 / s.d.npt - y0;
          const double ux = (shift[1] - shift[0]) * 1.1875, uy = y1 / 3.0;
          CHECK(uy > 1 && ux > 2.2 * uy, "sideways it pours about 3 x as far as up (%.1f units against %.1f)", ux, uy); }
        /* started again on what's already split: no more points (pieces already split stay whole; only a stroke a shake
         * stretched gets more) */
        { sk_clear(&s); line(10, 120, 246, 120); line(30, 40, 30, 230); sk_fluid_reset(&f);
          sk_fluid_step(&f, &s, 1, 0, 0, 0); n = 0; while (f.on && n < 600) { sk_fluid_step(&f, &s, 0, 0, 0, 0); n++; }
          const int np1 = s.d.npt;
          for (int k = 0; k < 5; k++) { sk_fluid_step(&f, &s, 1, 0, 0, 0); n = 0; while (f.on && n < 600) { sk_fluid_step(&f, &s, 0, 0, 0, 0); n++; } }
          CHECK(np1 > 4 && s.d.npt == np1, "started five times more: still %d points (%d)", np1, s.d.npt); }
        /* drawn while it flows: carried too */
        sk_clear(&s); line(20, 100, 120, 100); sk_fluid_reset(&f); for (int i = 0; i < 4; i++) sk_fluid_step(&f, &s, 8000, 0, 0, 0);
        line(140, 140, 240, 140); n = s.d.npt; sk_fluid_step(&f, &s, 8000, 0, 0, 0);
        CHECK(s.d.npt == n && f.np == n && sk_lines(&s.d) == 2, "a line drawn while it flows stays and rides it (%d points)", s.d.npt);
        /* a big drawing: no points added past the budget */
        sk_clear(&s); for (int k = 0; k < 200; k++) line(k % 250, 10 + k % 200, k % 250 + 5, 10 + k % 200);
        n = s.d.npt; sk_fluid_reset(&f); sk_fluid_step(&f, &s, 100, 0, 0, 0);
        CHECK(s.d.npt == n || s.d.npt <= SK_MAX_PTS * 3 / 4, "a big drawing stays in its budget (%d -> %d)", n, s.d.npt);
        #undef START
    }

    /* the Quantize Page's snap (0.39) */
    { sk_init(&s); s.changed = 0; s.d.amt_t = 0; s.d.amt_p = 99;
      sk_quant_snap(&s, 2); sk_quant_snap(&s, 3); CHECK(s.d.amt_t == 100 && s.d.amt_p == 100 && s.changed, "0 and 99 -> 100, and saved");
      sk_quant_snap(&s, 2); sk_quant_snap(&s, 3); CHECK(!s.d.amt_t && !s.d.amt_p, "100 -> 0");
      s.changed = 0; sk_quant_snap(&s, 0); sk_quant_snap(&s, 1); CHECK(!s.d.amt_t && !s.d.amt_p && !s.changed, "blue and green: nothing"); }
    printf(fails ? "%d FAILED\n" : "all model tests passed\n", fails);
    return fails != 0;
}
