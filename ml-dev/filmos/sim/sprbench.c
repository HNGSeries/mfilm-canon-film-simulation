/* sprbench: a canister drawn (fos_can_draw) against the same canister put as a sprite (fos_spr_put).
 *   ./out/sprbench draw|put|none N      (count instructions with qemu-arm on the ARM build) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../fos_ui.h"
#include "../fos_spr.h"
void sim_fonts(); void sim_films();
void *fos_port_alloc(int size) { return malloc(size); }
void fos_port_free(void *p) { free(p); }
int fos_port_get(int s) { return 0; }
void fos_port_set(int s, int v) {}
void fos_port_action(int a, int x, int y) {}
void fos_port_roll(struct fos_roll *r) { r->loaded = 0; }
void fos_port_clock(char *b, int n) { snprintf(b, n, "09:41"); }
int fos_port_battery(int *exact) { if (exact) *exact = 1; return 82; }
int fos_port_ms() { return 0; }
void fos_port_sleep(int ms) {}
int fos_port_key() { return 0; }
int fos_port_abort() { return 1; }
void fos_port_present(const uint8_t *r, int p, int a, int b) {}
void fos_port_palette() {}
int fos_port_lens_manual() { return 1; }
const char *fos_port_lens_name() { return ""; }
const char *fos_port_version() { return ""; }
void fos_port_stat(const struct fos_stat *s) { }
void fos_port_log(const char *m) {}
void fos_port_photo(const uint8_t (*pal)[3], int n, int k) {}
int fos_port_dev_cap() { return 0; }
int main(int argc, char **argv)
{
    static uint8_t a[FOS_W * FOS_H], b[FOS_W * FOS_H];
    static struct fos_canvas c;
    const char *mode = argc > 1 ? argv[1] : "put";
    int n = argc > 2 ? atoi(argv[2]) : 10;
    fos_gfx_init(); sim_fonts(); sim_films();
    fos_canvas_init(&c, a, FOS_W, FOS_W, FOS_H);
    cv = &c; ui_bg = b;
    for (int y = 0; y < FOS_H; y++) memset(b + y * FOS_W, FC(RAMP_GRAY, 11 + y / 40), FOS_W);
    memcpy(a, b, sizeof a);
    struct fos_can *can = ui_can(0);
    struct fos_can_pose p = { .cx8 = 360 << 8, .floor_y = 270, .scale = 256, .rot = 0, .light = 256, .leader = 256, .reflect = 0 };
    fos_can_draw(&c, can, &p);
    struct fos_spr *s = fos_spr_take(&c, b, 0, 0, FOS_W, FOS_H);
    fprintf(stderr, "sprite %dx%d at %d,%d: %d bytes\n", s->w, s->h, s->ox, s->oy, s->size);
    /* check: put on the backdrop gives the drawn picture back */
    static uint8_t d[FOS_W * FOS_H];
    memcpy(d, a, sizeof a); memcpy(a, b, sizeof a);
    fos_spr_put(&c, s, s->ox, s->oy, 0);
    fprintf(stderr, "put == draw: %s\n", memcmp(a, d, sizeof a) ? "NO" : "yes");
    if (argc > 3) { FILE *f = fopen(argv[3], "wb"); fwrite(a, 1, sizeof a, f); fclose(f); }
    for (int i = 0; i < n; i++)
    {
        if (!strcmp(mode, "draw")) { p.cx8 = (300 + i) << 8; fos_can_draw(&c, can, &p); }
        else if (!strcmp(mode, "put")) fos_spr_put(&c, s, s->ox - 60 + i, s->oy, 0);
    }
    return 0;
}
