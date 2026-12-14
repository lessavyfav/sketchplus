#include <math.h>
/* host tests for the Shift latch (0.26) through sketchplus.c's own input, turn, push and key paths:
 * cc -std=gnu99 -DOP1_HOST -I mock -I ../sketchplus -I $SDK/plugins/crush -I $SDK latch_test.c ../sketchplus/sketchplus.c ../sketchplus/sk_model.c -lm */
#include <stdio.h>
#include <string.h>
#include "../sketchplus/sk_model.h"
#include "op1_plugin.h"
#include "op1_feature_seq.h"
int32_t host_bank = 0, host_drum_oct = 0, host_screen = 7; uint8_t host_shift = 0, host_sweep = 0;
const char *host_row[2];                                  /* synth: none (a new install), drums: an empty saved drawing */
extern uint32_t host_cycles;
extern sk_state bank[2];
extern const op1_screen_t SCREEN_sketchplus;
extern const op1_feature_t FEATURE_sketchplus;
static int drawn;                                          /* lines the screen drew */
static uint32_t host_rast[4] = { 0, 200, 512, 400 }; uint16_t *host_rast_pix;   /* no pixels here */
void *host_raster(void) { return host_rast; }
void host_line(void *r, const void *a, const void *b, int32_t w, const uint8_t *c) { (void)r; (void)a; (void)b; (void)w; (void)c; drawn++; }
int host_shaking(void);
static int red_n;                                        /* the header's red letters this frame (the erase meter, 0.35) */
void host_text(int32_t xq, int y, int size, int align, const char *s, const uint8_t *c) { (void)xq; (void)size; (void)align; (void)s; red_n += y == 6 && c[0] == 0xFF && c[1] == 0x5B && c[2] == 0x37; }
int op1_seq_note_on_quantized(int m, int n, int k, int v) { (void)m; (void)n; (void)k; (void)v; return 1; }
int op1_seq_note_on(int m, int n, int k, int v) { (void)m; (void)n; (void)k; (void)v; return 1; }
void op1_seq_note_off(int id) { (void)id; }
void op1_seq_position(int m, int c, int p) { (void)m; (void)c; (void)p; }
void op1_db_write(void *db, const char *sql) { (void)db; (void)sql; }
int host_tape;
int32_t host_harmony[4]; int host_harmony_on;   /* the OP-1's key for INT (0.34) */
int16_t host_sine[8192], host_vel[8], host_xyz[3];
static int fails;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
#define MS(n) ((uint32_t)(n) * 400000u)                   /* 400 MHz */
static void frame(void) { red_n = 0; SCREEN_sketchplus.update(0, 16); }
static void key(int code, int pressed, int scr)
{
    op1_input in = { OP1_IN_KEY, (uint8_t)code, (uint8_t)pressed, host_shift, 0, 0, scr };
    FEATURE_sketchplus.input(&in);
}
static void tap_shift(int scr) { key(0x26, 1, scr); host_cycles += MS(80); key(0x26, 0, scr); }
static void turn(int knob, int detents)
{
    op1_input in = { OP1_IN_KNOB, (uint8_t)knob, 0, host_shift, (int16_t)(detents * 1024), 0, host_screen };
    FEATURE_sketchplus.input(&in);
    FEATURE_sketchplus.seq->turn(0, knob, detents * 1024, host_shift);
}
static void push(int knob) { FEATURE_sketchplus.seq->press(0, knob, host_shift); host_cycles += MS(50); key(0x3B + knob, 0, host_screen); }
static int latched(void)                                  /* Shift + blue on the draw page is speed; without, QUANTIZE */
{
    sk_state *s = &bank[0]; int page = s->page, sp = s->d.speed;
    s->page = SK_PAGE_DRAW; s->d.speed = 2; host_cycles += MS(200); frame();   /* past blue's swallow; frames keep coming */
    turn(0, 1);
    int on = s->d.speed == 3 && s->page == SK_PAGE_DRAW;
    s->page = page; s->d.speed = (uint8_t)sp; host_cycles += MS(200); frame();
    return on;
}
int main(void)
{
    /* the default drawing (0.27): a new install (no saved row) opens on Tim's SKETCH+; a saved row, even an empty one, wins */
    host_row[1] = "4,2,0,3,0,1,3,48,0,0,0,0,120,0,0,0";       /* drums: a saved row with no lines */
    host_cycles = MS(1000); frame();
    CHECK(bank[0].d.npt > 100 && bank[0].d.pt[0].first && bank[0].d.cx == 234 && bank[0].d.cy == 52, "synth, nothing saved: the default drawing (%d points)", bank[0].d.npt);
    CHECK(sk_front(&bank[0])->n > 0, "and it builds tracks (%d)", sk_front(&bank[0])->n);
    CHECK(bank[1].d.npt == 0, "drums, an empty row saved: stays empty (%d points)", bank[1].d.npt);
    CHECK(!bank[0].changed, "the default isn't written back until something changes");
    sk_state *s = &bank[0]; s->page = SK_PAGE_DRAW;
    CHECK(!latched(), "starts unlatched");
    frame(); tap_shift(host_screen); frame();
    CHECK(latched(), "a quick tap of Shift latches");
    frame(); tap_shift(host_screen); frame();
    CHECK(!latched(), "another tap lets it go");
    /* held Shift + a turn, then let go: no latch */
    frame(); key(0x26, 1, host_screen); host_shift = 1; turn(1, 2); host_shift = 0; host_cycles += MS(50); key(0x26, 0, host_screen); frame();
    CHECK(!latched(), "holding Shift and turning doesn't latch");
    /* held Shift + a key */
    frame(); key(0x26, 1, host_screen); host_cycles += MS(20); key(0x05, 1, host_screen); key(0x05, 0, host_screen); key(0x26, 0, host_screen); frame();
    CHECK(!latched(), "Shift + a key doesn't latch");
    /* slow press */
    frame(); key(0x26, 1, host_screen); host_cycles += MS(400); key(0x26, 0, host_screen); frame();
    CHECK(!latched(), "a long press of Shift doesn't latch");
    /* a tap on another screen */
    frame(); tap_shift(host_screen + 1); frame();
    CHECK(!latched(), "a tap elsewhere doesn't latch");
    /* latched, then an event on another screen: off */
    frame(); tap_shift(host_screen); frame(); CHECK(latched(), "latched again");
    key(0x05, 1, host_screen + 1); key(0x05, 0, host_screen + 1); frame();
    CHECK(!latched(), "an event elsewhere lets the latch go");
    /* latched, then a gap in the frames (the page wasn't drawn): off */
    frame(); tap_shift(host_screen); frame(); CHECK(latched(), "latched again");
    host_cycles += MS(2000); frame();
    CHECK(!latched(), "a gap in the frames lets the latch go");
    /* pushes ignore the latch: blue still goes to QUANTIZE and back, green still flips erase */
    frame(); tap_shift(host_screen); frame(); s->page = SK_PAGE_DRAW; s->erase = 0;
    push(0); CHECK(s->page == SK_PAGE_QUANT, "latched: blue's push still opens QUANTIZE");
    frame(); push(0); CHECK(s->page == SK_PAGE_DRAW, "and comes back");
    frame(); push(1); CHECK(s->erase, "latched: green's push still flips erase"); push(1); CHECK(!s->erase, "and back");
    push(2); CHECK(s->tilt && !s->erase, "white's push turns tilt on (0.30), not erase"); push(2); CHECK(!s->tilt, "and off");
    /* latched on QUANTIZE: the Shift row's knobs (blue octaves) and a key sets the root */
    frame(); s->page = SK_PAGE_QUANT; { int o = s->d.oct; turn(0, -1); CHECK(s->d.oct == o - 1, "latched QUANTIZE: blue = octaves"); }
    { const uintptr_t *vt = *(const uintptr_t **)FEATURE_sketchplus.seq->player();
      int (*down)(void *, int) = (int (*)(void *, int))vt[5];
      s->d.root = 0; FEATURE_sketchplus.seq->key(0, 0x10, 1, 0); int took = down(0, 9);
      CHECK(took && s->d.root != 0, "latched QUANTIZE: a key sets the root (root %d)", s->d.root); }
    /* the screen shows the Shift row while latched: SPEED on the draw page */
    s->page = SK_PAGE_DRAW;
    /* the corner egg (0.27) through the plugin's own turn and screen: erasing into the top-left corner draws SKETCH+
     * in over half a second, then it stays */
    frame(); if (latched()) tap_shift(host_screen);
    host_cycles += MS(2000); frame(); CHECK(!latched(), "unlatched for the egg");
    sk_clear(s); s->erase = 1; s->d.cx = 0; s->d.cy = SK_YMAX - 4; s->d.amt_t = s->d.amt_p = 0;
    host_cycles += MS(300); frame(); drawn = 0; frame(); const int bare = drawn;
    turn(2, 1);
    CHECK(s->d.npt == 175 && !s->egg, "erasing up into the corner: the egg's 175 points (%d)", s->d.npt);
    int seen[4];
    for (int i = 0; i < 4; i++) { drawn = 0; frame(); seen[i] = drawn - bare; host_cycles += MS(150); }
    CHECK(seen[0] < seen[1] && seen[1] < seen[2] && seen[2] < seen[3], "it draws in: %d, %d, %d, %d pieces", seen[0], seen[1], seen[2], seen[3]);
    host_cycles += MS(100); drawn = 0; frame(); int all = drawn - bare;
    CHECK(all > seen[3] && seen[3] < all, "after half a second it's all there (%d pieces)", all);
    host_cycles += MS(1000); drawn = 0; frame(); CHECK(drawn - bare == all, "and stays");
    turn(2, -1); turn(2, 1); host_cycles += MS(100); { int np = s->d.npt; sk_shake(s); drawn = 0; frame();
      CHECK(np == 175 && drawn == bare, "a shake mid-way ends it (%d pieces after)", drawn - bare); }
    /* tilt (0.30, Tim) through the plugin: white's push, the screen's frames and the accelerometer. Axes as in
     * sketchplus.c: tilting right side down reads +X, far edge down +Y (Tim: downhill) */
    {
        if (latched()) tap_shift(host_screen);
        sk_clear(s); s->page = SK_PAGE_DRAW; s->erase = 0; s->tilt = 0; s->d.cx = 60; s->d.cy = 120; s->pen = 0;
        host_xyz[0] = 1000; host_xyz[1] = -500; host_xyz[2] = 16000;        /* held at a slant when tilt comes on */
        host_cycles += MS(300); frame(); push(2); CHECK(s->tilt, "white's push: tilt on");
        for (int i = 0; i < 60; i++) { host_cycles += MS(16); frame(); }
        CHECK(s->d.cx == 60 && s->d.cy == 120 && s->d.npt == 0, "level is however it was held: it stays (%d, %d)", s->d.cx, s->d.cy);
        host_xyz[0] = 1000 + 600;                                            /* 2 degrees: inside the dead zone */
        for (int i = 0; i < 60; i++) { host_cycles += MS(16); frame(); }
        CHECK(s->d.cx == 60 && s->d.npt == 0, "2 degrees: nothing");
        host_xyz[0] = 1000 + 2845;                                           /* 10 degrees further, right side down */
        for (int i = 0; i < 62; i++) { host_cycles += MS(16); frame(); }     /* a second */
        int moved = s->d.cx - 60;
        CHECK(moved >= 18 && moved <= 27 && s->d.cy == 120, "10 degrees right at SLICK 4: about 22 columns a second (%d, height %d)", moved, s->d.cy);
        CHECK(s->d.npt == 2, "a straight line, one segment (%d points)", s->d.npt);
        host_xyz[1] = -500 - 2845;                                           /* and toward you: down and right */
        for (int i = 0; i < 30; i++) { host_cycles += MS(16); frame(); }
        CHECK(s->d.cy < 120 && s->d.cx > 60 + moved && s->d.npt == 3, "then diagonally down: one bend (%d points, height %d)", s->d.npt, s->d.cy);
        /* shaking in tilt mode doesn't clear */
        { int np = s->d.npt;
          for (int i = 0; i < 20; i++) { host_xyz[0] = (int16_t)(i & 1 ? 14000 : -14000); host_cycles += MS(16); frame(); }
          CHECK(s->d.npt >= np && s->d.npt > 0, "tilt on: a shake doesn't clear (%d points)", s->d.npt); }
        host_xyz[0] = 1000 + 2845; host_xyz[1] = -500;
        /* Shift + tilt: it only moves */
        { host_cycles += MS(16); frame(); int np = s->d.npt, cx = s->d.cx; host_shift = 1;
          for (int i = 0; i < 20; i++) { host_cycles += MS(16); frame(); }
          host_shift = 0;
          CHECK(s->d.npt == np && !s->pen && s->d.cx != cx, "Shift + tilt only moves (%d -> %d)", cx, s->d.cx); }
        /* tilt on: white sets SLICK (0.33), one value for synth and drums, saved; it starts at Tim's 4 */
        { CHECK(s->d.slick == 4 && bank[1].d.slick == 4, "SLICK starts at 4 (%d, %d)", s->d.slick, bank[1].d.slick);
          int cy = s->d.cy; s->changed = bank[1].changed = 0;
          turn(2, 2); turn(2, -1);
          CHECK(s->d.slick == 5 && bank[1].d.slick == 5 && s->changed && bank[1].changed && s->d.cy == cy,
                "white sets SLICK for both modes, and doesn't draw (%d, %d)", s->d.slick, bank[1].d.slick);
          turn(2, 20); CHECK(s->d.slick == 9, "at most 9"); turn(2, -20); CHECK(s->d.slick == 1, "at least 1");
          turn(2, 3); CHECK(s->d.slick == 4, "back to 4");
          /* and green sets EDGE (0.33): left BOING, STOP to start, right ROLL; both modes; it doesn't draw */
          int cx = s->d.cx; s->changed = bank[1].changed = 0;
          CHECK(s->d.edge == SK_EDGE_STOP && bank[1].d.edge == SK_EDGE_STOP, "EDGE starts at STOP");
          turn(1, 1); CHECK(s->d.edge == SK_EDGE_ROLL && bank[1].d.edge == SK_EDGE_ROLL && s->changed && s->d.cx == cx, "green right: ROLL, both modes, no drawing");
          turn(1, 5); CHECK(s->d.edge == SK_EDGE_ROLL, "ROLL is the right end");
          turn(1, -2); CHECK(s->d.edge == SK_EDGE_BOING, "two left: BOING");
          turn(1, -3); CHECK(s->d.edge == SK_EDGE_BOING, "BOING is the left end");
          turn(1, 1); CHECK(s->d.edge == SK_EDGE_STOP, "back to STOP");
          host_cycles += MS(300); frame(); }
        /* the Quantize page: tilt rests, and coming back is level again */
        { s->page = SK_PAGE_QUANT; int cx = s->d.cx; for (int i = 0; i < 20; i++) { host_cycles += MS(16); frame(); }
          CHECK(s->d.cx == cx, "on the Quantize page tilt rests");
          s->page = SK_PAGE_DRAW; host_cycles += MS(16); frame();
          for (int i = 0; i < 20; i++) { host_cycles += MS(16); frame(); }
          CHECK(s->d.cx == cx, "back on the draw page: level is how it's held now"); }
        /* erasing by tilt, into the top-left corner: the egg draws in */
        { host_xyz[0] = 1000; host_xyz[1] = -500; host_cycles += MS(300); frame();
          sk_clear(s); s->erase = 1; s->d.cx = 6; s->d.cy = SK_YMAX - 10;
          host_xyz[0] = 1000 - 5000; host_xyz[1] = -500 + 5000;              /* left side and far edge down */
          for (int i = 0; i < 40 && s->d.npt != 175; i++) { host_cycles += MS(16); frame(); }
          CHECK(s->d.npt == 175 && s->d.cx == 0 && s->d.cy == SK_YMAX, "tilting the eraser into the corner: SKETCH+ (%d points)", s->d.npt);
          host_xyz[0] = 1000; host_xyz[1] = -500; }
        /* tilt off: a shake clears again */
        { push(2); CHECK(!s->tilt, "white's push: tilt off"); s->erase = 0;
          for (int i = 0; i < 40; i++) { host_xyz[0] = (int16_t)(i & 1 ? 14000 : -14000); host_cycles += MS(16); frame(); }
          CHECK(s->d.npt == 0, "tilt off: a hard shake clears (%d points)", s->d.npt);
          host_xyz[0] = 1000; }
    }
    /* hold and the tape (0.30, Tim): while holding, PLAY starts the drawing again from its top; STOP lets go of hold */
    {
        s->tilt = 0; s->erase = 0; sk_clear(s); s->pen = 0; s->d.cx = 0; s->d.cy = 120; sk_draw_to(s, 250, 120); sk_build(s); sk_swap(s);
        bank[1].playing = 0;
        s->playing = 1; s->pos = 777; host_tape = 0;
        host_tape = 1; FEATURE_sketchplus.event(OP1_EV_TRANSPORT, 10);
        CHECK(s->playing && s->pos == 0, "holding: PLAY starts it again from the top (pos %u)", (unsigned)s->pos);
        CHECK(!bank[1].playing, "a part not holding stays stopped");
        s->pos = 300; host_tape = 2; FEATURE_sketchplus.event(OP1_EV_TRANSPORT, 4);
        CHECK(s->pos == 300, "already rolling (punching in): no jump");
        host_tape = 0; FEATURE_sketchplus.event(OP1_EV_TRANSPORT, 3);
        host_tape = 2; FEATURE_sketchplus.event(OP1_EV_TRANSPORT, 4);
        CHECK(s->pos == 0, "REC + PLAY from stopped: from the top too");
        /* PLAY again while the tape plays (0.32, Tim): the tape's head goes back, and so does the drawing */
        host_tape = 1; FEATURE_sketchplus.event(OP1_EV_TRANSPORT, 10);
        s->pos = 400; key(0x22, 1, host_screen); key(0x22, 0, host_screen);
        CHECK(s->pos == 0 && s->playing, "PLAY again while playing: from the top (pos %u)", (unsigned)s->pos);
        s->pos = 400; host_shift = 1; key(0x22, 1, host_screen); key(0x22, 0, host_screen); host_shift = 0;
        CHECK(s->pos == 400, "Shift + PLAY: no jump");
        host_tape = 0; FEATURE_sketchplus.event(OP1_EV_TRANSPORT, 3);
        s->pos = 400; key(0x22, 1, host_screen);
        CHECK(s->pos == 400, "PLAY with the tape stopped: left to the tape starting (no restart twice)");
        host_tape = 1; FEATURE_sketchplus.event(OP1_EV_TRANSPORT, 10); key(0x22, 0, host_screen);
        CHECK(s->pos == 0, "then the tape starting restarts it once");
        key(0x23, 1, host_screen); key(0x23, 0, host_screen);
        CHECK(!s->playing, "STOP lets go of hold");
        host_tape = 0; FEATURE_sketchplus.event(OP1_EV_TRANSPORT, 3);
        host_tape = 1; FEATURE_sketchplus.event(OP1_EV_TRANSPORT, 10);
        CHECK(!s->playing, "not holding: PLAY doesn't start it");
        key(0x22, 1, host_screen); key(0x22, 0, host_screen);
        CHECK(!s->playing, "nor PLAY again");
        host_tape = 0; FEATURE_sketchplus.event(OP1_EV_TRANSPORT, 3);
    }
    /* INT (0.34) through the plugin: the player reads the OP-1's key; ROOT (Shift + green) can't change while following */
    {
        if (latched()) tap_shift(host_screen);
        s->page = SK_PAGE_QUANT; s->d.scale = SK_SCALE_INT; s->d.root = 0;
        host_harmony_on = 1; host_harmony[0] = 7; host_harmony[1] = 0xAB5;   /* the OP-1's Scale: G major */
        host_cycles += MS(16); frame();
        { char nm[8]; sk_root_name(&s->d, nm); CHECK(sk_follows(&s->d) && !strcmp(nm, "G"), "the screen's frame picks up G major (%s)", nm); }
        host_shift = 1; turn(1, 2); host_shift = 0;
        CHECK(s->d.root == 0, "Shift + green while following: ROOT stays");
        host_harmony_on = 0; host_cycles += MS(16); frame();
        CHECK(!sk_follows(&s->d), "the OP-1's Scale off: nothing to follow");
        host_shift = 1; turn(1, 2); host_shift = 0;
        CHECK(s->d.root == 2, "then ROOT turns again (%d)", s->d.root);
        s->d.scale = 1; s->page = SK_PAGE_DRAW;
    }
    /* 0.35 (Tim): with Shift held, white's push still turns tilt on (and green's erase), so the cursor can be placed by
     * tilt with nothing drawn */
    {
        if (latched()) tap_shift(host_screen);
        s->page = SK_PAGE_DRAW; s->tilt = 0; s->erase = 0; sk_clear(s);
        host_shift = 1; push(2); CHECK(s->tilt, "Shift held + white's push: tilt on");
        push(1); CHECK(s->erase, "Shift held + green's push: erase on"); push(1); push(2); host_shift = 0;
        CHECK(!s->tilt && !s->erase, "and off again");
    }
    /* shake the liquid (0.35, Tim): a medium shake warps the drawing, a single knock or picking it up doesn't, a shake
     * through the screen pushes nothing, a hard shake still clears, and in tilt mode none of it */
    {
        static sk_pt keep[SK_MAX_PTS]; int np;
        sk_clear(s); s->tilt = 0; s->pen = 0; s->d.cx = 20; s->d.cy = 120; sk_draw_to(s, 230, 120); s->pen = 0;
        for (int x = 30; x < 220; x += 20) { s->pen = 0; s->d.cx = (uint8_t)x; s->d.cy = 60; sk_draw_to(s, x + 6, 60); }
        np = s->d.npt; for (int i = 0; i < np; i++) keep[i] = s->d.pt[i];
        host_xyz[0] = 0; host_xyz[1] = 0; host_xyz[2] = 16000; for (int i = 0; i < 90; i++) { host_cycles += MS(16); frame(); }   /* set down flat (and the last test's shake over: a second, 0.37) */
        #define MOVED() ({ int m_ = 0; for (int i = 0; i < np; i++) m_ |= s->d.pt[i].x != keep[i].x || s->d.pt[i].y != keep[i].y; m_; })
        #define STILL(n) for (int k_ = 0; k_ < (n); k_++) { host_cycles += MS(16); frame(); }
        #define SHAKE(ax, g, hz, n) for (int k_ = 0; k_ < (n); k_++) { host_xyz[ax] = (int16_t)((ax == 2 ? 16000 : 0) + (g) * sin(6.2831853 * (hz) * k_ * 0.016)); host_cycles += MS(16); frame(); } host_xyz[ax] = (int16_t)(ax == 2 ? 16000 : 0)
        host_xyz[1] = 8000; host_cycles += MS(16); frame(); host_xyz[1] = 0; STILL(60);
        CHECK(!MOVED() && s->d.npt == np, "one knock: nothing moves");
        for (int i = 0; i < 4; i++) { host_xyz[1] = (int16_t)(i & 1 ? 8000 : 0); host_cycles += MS(16); frame(); host_xyz[1] = 0; STILL(30); }
        CHECK(!MOVED(), "knock, knock, knock: nothing moves");
        host_xyz[0] = 6000; STILL(90); host_xyz[0] = 0; STILL(90);
        CHECK(!MOVED(), "tilted and back: nothing moves");
        SHAKE(1, 3300, 5, 60); STILL(60);
        CHECK(!MOVED() && s->d.npt == np, "a wobble from handling it (0.2 g): not a shake (0.36, Tim: higher)");
        SHAKE(1, 9800, 5, 60);
        { static sk_pt was[SK_MAX_PTS]; const int n0 = s->d.npt; for (int i = 0; i < n0; i++) was[i] = s->d.pt[i];
          STILL(200); int back = 0, gone = 0;
          for (int i = 0; i < n0 && i < s->d.npt; i++) back += abs(s->d.pt[i].x - was[i].x) + abs(s->d.pt[i].y - was[i].y) / 3;
          for (int i = 0; i < n0 && i < np; i++) gone += abs(was[i].x - keep[i].x) + abs(was[i].y - keep[i].y) / 3;
          CHECK(back * 4 < gone, "after a shake it stays where it's left, no spring back (0.36: moved %d, then %d settling)", gone, back); }
        CHECK(s->d.npt >= np && MOVED(), "a medium shake warps it, nothing cleared (%d points)", s->d.npt);
        np = s->d.npt; for (int i = 0; i < np; i++) keep[i] = s->d.pt[i];
        SHAKE(2, 9800, 5, 60); STILL(200);
        CHECK(s->d.npt == np && !MOVED(), "a shake through the screen: nothing (the twist is gone)");
        push(2); CHECK(s->tilt, "tilt on");
        SHAKE(0, 9800, 5, 60); STILL(30); push(2);
        CHECK(!s->tilt && !MOVED(), "tilt mode: a shake doesn't move it");
        /* tilted toward the right while shaken, it pours that way (Tim), and stays */
        host_xyz[0] = 5600; host_xyz[2] = 15400; STILL(120);
        CHECK(!MOVED(), "held tilted: nothing");
        { int x0 = 0; for (int i = 0; i < np; i++) x0 += s->d.pt[i].x;
          for (int k = 0; k < 90; k++) { host_xyz[1] = (int16_t)(9800 * sin(6.2831853 * 5 * k * 0.016)); host_cycles += MS(16); frame(); }
          host_xyz[1] = 0; STILL(200);
          int x1 = 0; for (int i = 0; i < s->d.npt; i++) x1 += s->d.pt[i].x;
          CHECK(s->d.npt >= np && x1 / s->d.npt - x0 / np > 3, "shaken tilted right, it pours right (%d -> %d)", x0 / np, x1 / s->d.npt); }
        host_xyz[0] = 0; host_xyz[2] = 16000; STILL(120);
        np = s->d.npt; for (int i = 0; i < np; i++) keep[i] = s->d.pt[i];
        /* Tim's scale (0.37): a clear shake (5, ~0.55 g) starts it; then shaking more gently, down to 3 (~0.33 g), keeps it
         * going and shapes it subtly; gentle (0.4 g) and firm (0.8 g) differ; tilted, a gentle shake pours less than a firm
         * one (shaking loosens it) */
        #define ENGAGE() for (int k_ = 0; k_ < 30; k_++) { host_xyz[1] = (int16_t)(11000 * sin(6.2831853 * 5 * k_ * 0.016)); host_cycles += MS(16); frame(); }
        { int peak[2], pour[2];
          for (int g = 0; g < 2; g++) {
              sk_clear(s); s->pen = 0; s->d.cx = 20; s->d.cy = 120; sk_draw_to(s, 230, 120);
              for (int x = 30; x < 220; x += 20) { s->pen = 0; s->d.cx = (uint8_t)x; s->d.cy = 60; sk_draw_to(s, x + 6, 60); }
              STILL(200); np = s->d.npt; for (int i = 0; i < np; i++) keep[i] = s->d.pt[i];
              if (!g) { SHAKE(1, 7400, 5, 60); STILL(30);
                        CHECK(!MOVED() && s->d.npt == np, "a gentle shake (0.45 g, under 5) alone: not a shake, nothing moves"); }
              ENGAGE(); host_xyz[1] = 0; STILL(12);           /* a clear start, settled (still inside the second) */
              np = s->d.npt; for (int i = 0; i < np; i++) keep[i] = s->d.pt[i];
              peak[g] = 0;
              for (int k = 0; k < 60; k++) {
                  host_xyz[1] = (int16_t)((g ? 13100 : 6550) * sin(6.2831853 * 5 * k * 0.016)); host_cycles += MS(16); frame();
                  if (s->d.npt != np) { np = s->d.npt; for (int i = 0; i < np; i++) keep[i] = s->d.pt[i]; }
                  int sum = 0; for (int i = 0; i < np && i < s->d.npt; i++) sum += abs(s->d.pt[i].x - keep[i].x) * 19 / 16 + abs(s->d.pt[i].y - keep[i].y) / 3;
                  if (sum > peak[g]) peak[g] = sum;
              }
              host_xyz[1] = 0; STILL(200);
              sk_clear(s); for (int x = 60; x < 196; x += 12) { s->pen = 0; s->d.cx = (uint8_t)x; s->d.cy = 120; sk_draw_to(s, x + 4, 120); }
              host_xyz[0] = 5600; host_xyz[2] = 15400; STILL(120);
              ENGAGE();
              int x0 = 0; for (int i = 0; i < s->d.npt; i++) x0 += s->d.pt[i].x; x0 /= s->d.npt;
              for (int k = 0; k < 90; k++) { host_xyz[1] = (int16_t)((g ? 13100 : 6550) * sin(6.2831853 * 5 * k * 0.016)); host_cycles += MS(16); frame(); }
              host_xyz[1] = 0; STILL(200);
              int x1 = 0; for (int i = 0; i < s->d.npt; i++) x1 += s->d.pt[i].x; pour[g] = x1 / s->d.npt - x0;
              host_xyz[0] = 0; host_xyz[2] = 16000; STILL(120);
          }
          CHECK(peak[0] > 0 && peak[1] > 2 * peak[0], "after a clear start, a gentle shake (0.4 g) shapes it a little (%d), a firm one much more (%d)", peak[0], peak[1]);
          CHECK(pour[1] > 3 && pour[0] < pour[1], "tilted, a gentle shake pours less (%d) than a firm one (%d)", pour[0], pour[1]);
          sk_clear(s); s->pen = 0; s->d.cx = 20; s->d.cy = 120; sk_draw_to(s, 230, 120);
          for (int x = 30; x < 220; x += 20) { s->pen = 0; s->d.cx = (uint8_t)x; s->d.cy = 60; sk_draw_to(s, x + 6, 60); }
          np = s->d.npt; for (int i = 0; i < np; i++) keep[i] = s->d.pt[i]; }
        /* gentle shaking keeps it going for as long as it's past 3; under 3 for a second, over, and gentle alone doesn't
         * start it again */
        { ENGAGE(); SHAKE(1, 6550, 5, 180);                    /* three seconds of gentle shaking */
          np = s->d.npt; for (int i = 0; i < np; i++) keep[i] = s->d.pt[i];
          SHAKE(1, 6550, 5, 30);
          CHECK(MOVED(), "three seconds of gentle shaking after a clear start: still shaping it");
          SHAKE(1, 3300, 5, 75); STILL(10);                    /* under 3 (0.2 g) for over a second */
          np = s->d.npt; for (int i = 0; i < np; i++) keep[i] = s->d.pt[i];
          SHAKE(1, 7400, 5, 60); STILL(30);
          CHECK(!MOVED(), "under 3 for a second: over; then a gentle shake alone moves nothing"); }
        /* a second under the threshold and the shake is over (0.37, Tim: 0.36 stayed shaking): just after a shake a gentle
         * wobble still moves it; a second and more after, nothing does */
        { int on = 0; for (int k_ = 0; k_ < 40; k_++) { host_xyz[0] = (int16_t)(9800 * sin(6.2831853 * 5 * k_ * 0.016)); host_cycles += MS(16); frame(); if (host_shaking() && !on) on = k_ + 1; }
          host_xyz[0] = 0; CHECK(on && on < 30, "a clear 0.6 g shake starts a shake within half a second (frame %d)", on); }
        STILL(15); np = s->d.npt; for (int i = 0; i < np; i++) keep[i] = s->d.pt[i];
        SHAKE(1, 4900, 5, 20);
        CHECK(MOVED(), "within the second after a shake, a gentle wobble (0.3 g) still moves it");
        STILL(80); np = s->d.npt; for (int i = 0; i < np; i++) keep[i] = s->d.pt[i];
        SHAKE(1, 4900, 5, 60); STILL(30);
        CHECK(!MOVED() && s->d.npt == np, "a second and more after: the shake is over, the same wobble moves nothing, it stays put");
        /* only clear shakes (0.37, Tim: small tilts deformed it): tilting back and forth, or one big tilt, never counts */
        STILL(120); np = s->d.npt; for (int i = 0; i < np; i++) keep[i] = s->d.pt[i];
        for (int k = 0; k < 6; k++) { host_xyz[0] = (int16_t)(k & 1 ? -5600 : 5600); STILL(20); }   /* 20 degrees, rocking */
        host_xyz[0] = 0; STILL(60);
        CHECK(!MOVED() && s->d.npt == np, "tilting it back and forth (20 degrees): not a shake, nothing moves");
        host_xyz[0] = 11600; host_xyz[2] = 11600; STILL(60); host_xyz[0] = 0; host_xyz[2] = 16000; STILL(60);
        CHECK(!MOVED() && s->d.npt == np, "one big tilt (45 degrees) and back: nothing moves");
        /* tipped up or down toward upright while shaking: it pours out, at once (0.37, Tim) */
        SHAKE(0, 9800, 5, 40);
        { int k = 0; for (; k < 30 && s->d.npt; k++) { const double a = (k < 12 ? k / 12.0 : 1) * 1.45;   /* to ~83 degrees */
              host_xyz[1] = (int16_t)(16384 * sin(a)); host_xyz[2] = (int16_t)(16384 * cos(a)); host_cycles += MS(16); frame(); }
          CHECK(s->d.npt == 0 && red_n == 5 && k < 20, "shaken, then tipped up toward upright: poured out at once (%d frames), ERASE red", k); }
        host_xyz[1] = 0; host_xyz[2] = 16000; STILL(120);
        #define REDRAW() { sk_clear(s); s->pen = 0; s->d.cx = 20; s->d.cy = 120; sk_draw_to(s, 230, 120); \
            for (int x_ = 30; x_ < 220; x_ += 20) { s->pen = 0; s->d.cx = (uint8_t)x_; s->d.cy = 60; sk_draw_to(s, x_ + 6, 60); } np = s->d.npt; }
        /* a quick flick to 90 degrees and straight back, mid-shake: poured out (0.38, Tim) */
        REDRAW(); SHAKE(0, 9800, 5, 40);
        { int gone = 0; for (int k = 0; k < 12; k++) { const double a = (k < 4 ? k / 4.0 : k < 6 ? 1 : k < 10 ? (10 - k) / 4.0 : 0) * 1.5708;
              host_xyz[1] = (int16_t)(-16384 * sin(a)); host_xyz[2] = (int16_t)(16384 * cos(a)); host_cycles += MS(16); frame(); if (!s->d.npt && !gone) gone = k + 1; }
          CHECK(gone && gone <= 8, "mid-shake, a quick flick down to 90 degrees and back (0.2 s): poured out (frame %d)", gone); }
        host_xyz[1] = 0; host_xyz[2] = 16000; STILL(120);
        /* but a hard shake up and down along the screen, held flat, is not a tip; nor is tipping it sideways to 90 */
        REDRAW(); { int most = 0; for (int k = 0; k < 120; k++) { host_xyz[1] = (int16_t)(14700 * sin(6.2831853 * 5 * k * 0.016)); host_cycles += MS(16); frame(); if (red_n > most) most = red_n; }
          host_xyz[1] = 0; STILL(60);
          CHECK(s->d.npt > 0 && most == 0, "a hard up-down shake (0.9 g) held flat: not poured out, ERASE never fills (%d red)", most); }
        REDRAW(); SHAKE(0, 9800, 5, 40);
        for (int k = 0; k < 20; k++) { const double a = (k < 6 ? k / 6.0 : 1) * 1.5708;
            host_xyz[0] = (int16_t)(16384 * sin(a)); host_xyz[2] = (int16_t)(16384 * cos(a)); host_cycles += MS(16); frame(); }
        host_xyz[0] = 0; host_xyz[2] = 16000; STILL(120);
        CHECK(s->d.npt > 0, "mid-shake, tipped sideways to 90 degrees: not poured out (only up or down)");
        REDRAW();
        for (int k = 0; k < 20; k++) { const double a = (k < 12 ? k / 12.0 : 1) * 1.45;
            host_xyz[1] = (int16_t)(-16384 * sin(a)); host_xyz[2] = (int16_t)(16384 * cos(a)); host_cycles += MS(16); frame(); }
        STILL(60);
        CHECK(s->d.npt == np, "held upright without shaking: nothing (%d points)", s->d.npt);
        host_xyz[1] = 0; host_xyz[2] = 16000; STILL(120);
        SHAKE(0, 9800, 5, 40);
        for (int k = 0; k < 20; k++) { const double a = (k < 12 ? k / 12.0 : 1) * 0.785;
            host_xyz[1] = (int16_t)(16384 * sin(a)); host_xyz[2] = (int16_t)(16384 * cos(a)); host_cycles += MS(16); frame(); }
        STILL(60);
        CHECK(s->d.npt > 0, "shaken, then tipped only 45 degrees: not poured out");
        host_xyz[1] = 0; host_xyz[2] = 16000; STILL(120);
        np = s->d.npt; for (int i = 0; i < np; i++) keep[i] = s->d.pt[i];
        /* the erase meter (Tim: an erase shake should be clear, expected, never an accident) */
        host_xyz[0] = 14000; host_cycles += MS(16); frame(); host_xyz[0] = 0; host_cycles += MS(16); frame();
        CHECK(red_n >= 1 && red_n < 5 && s->d.npt == np, "one hard jolt: ERASE starts filling red (%d), nothing cleared", red_n);
        STILL(80);
        CHECK(red_n == 0 && s->d.npt == np, "let up: it drains away (%d red)", red_n);
        SHAKE(0, 26000, 6, 25); host_cycles += MS(16); frame();
        { const int r = red_n; STILL(120);
          CHECK(r >= 1 && r < 5 && s->d.npt > 0 && red_n == 0, "a short hard burst: part filled (%d), drains, not cleared", r); }
        { int most = 0; for (int k = 0; k < 125; k++) { host_xyz[0] = (int16_t)(13100 * sin(6.2831853 * 5 * k * 0.016)); host_cycles += MS(16); frame(); if (red_n > most) most = red_n; }
          host_xyz[0] = 0; STILL(60);
          CHECK(most == 0 && s->d.npt > 0, "two seconds of a firm shake (0.8 g): ERASE never fills (%d red), not cleared", most); }
        SHAKE(0, 19700, 5, 100); host_cycles += MS(16); frame();
        CHECK(s->d.npt == 0 && red_n == 5, "harder (1.2 g) for a second or so: past the useful range it clears, ERASE all red (%d points, %d red)", s->d.npt, red_n);
        STILL(40);
        CHECK(red_n == 0, "and then ERASE goes back (%d red)", red_n);
        #undef MOVED
        #undef STILL
        #undef SHAKE
        #undef ENGAGE
        #undef REDRAW
    }
    /* the Quantize Page: white's push snaps TIME, orange's PITCH, to 100 or from 100 to 0 (0.39, Tim: he mostly wants
     * the extremes); green's does nothing; Shift doesn't change it; orange no longer holds there */
    {
        if (latched()) tap_shift(host_screen);
        s->page = SK_PAGE_DRAW; s->tilt = 0; s->erase = 0; push(0); CHECK(s->page == SK_PAGE_QUANT, "on the Quantize Page");
        s->d.amt_t = 0; s->d.amt_p = 37; const int playing = s->playing;
        push(2); CHECK(s->d.amt_t == 100 && s->d.amt_p == 37, "white's push: TIME 0 -> 100 (%d)", s->d.amt_t);
        push(2); CHECK(s->d.amt_t == 0, "again: 100 -> 0 (%d)", s->d.amt_t);
        push(3); CHECK(s->d.amt_p == 100 && s->d.amt_t == 0, "orange's push: PITCH 37 -> 100 (%d)", s->d.amt_p);
        push(3); CHECK(s->d.amt_p == 0 && s->playing == playing, "again: 100 -> 0, and no hold (%d)", s->d.amt_p);
        push(1); CHECK(s->d.amt_t == 0 && s->d.amt_p == 0 && s->page == SK_PAGE_QUANT && !s->erase && !s->tilt, "green's push: nothing");
        host_shift = 1; push(2); push(3); host_shift = 0;
        CHECK(s->d.amt_t == 100 && s->d.amt_p == 100, "with Shift held, the same");
        s->d.amt_t = 50; turn(2, 3); CHECK(s->d.amt_t == 56, "turning white still sets TIME in steps (%d)", s->d.amt_t);
        push(0); CHECK(s->page == SK_PAGE_DRAW, "blue's push: back to the Draw Page");
        push(2); CHECK(s->tilt && s->d.amt_t == 56, "and there white's push is tilt again"); push(2);
        push(3); CHECK(s->playing != playing, "and orange's is hold"); push(3);
    }
    printf(fails ? "%d FAILED\n" : "all latch tests passed\n", fails);
    return fails != 0;
}
