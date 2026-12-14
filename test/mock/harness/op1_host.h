/* minimal host mock for previewing SKETCH+'s screen (the SDK's own harness/op1_host.h is not in the source bundle) */
#ifndef SK_OP1_HOST_H
#define SK_OP1_HOST_H
#include <stdint.h>
#include <stdlib.h>
void host_line(void *r, const void *a, const void *b, int32_t w, const uint8_t *c);
extern int16_t host_sine[8192];
#define OP1_VOICE_BASE 0
#define OP1_VOICE_VEL host_vel
extern int16_t host_vel[8];
#define OP1_SINE_TABLE host_sine
#define op1_node_set_transform(node, m9) ((void)(node), (void)(m9))
void host_text(int32_t xq, int y, int size, int align, const char *s, const uint8_t *c);
void *host_raster(void);                          /* { pixels, columns, bytes per row, rows } (the tests') */
#define op1_raster() host_raster()
#define op1_raster_line(r, p0, p1, w, c) host_line((r), (p0), (p1), (w), (c))
#define op1_screen_draw(scr, dt) ((void)(scr), (void)(dt))
#endif
