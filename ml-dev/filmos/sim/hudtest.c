/* hudtest: the viewfinder HUD over a made-up LiveView picture, with a
 * stand-in for Canon's palette (white 1, black 2, red 8, dark red 12,
 * greys 38..79)
 *   hudtest [1|0|e|p|w1|w2|pw1|pw2|wg|sp] [liveview.ppm]   the picture: a 720 x 480 binary PPM;
 *   p: the top plate a DSLR shows instead when you shoot through the viewfinder;
 *   w1/w2: the end-of-roll band (warn 1/2); wg: the band, then the warning gone, in the same buffer;
 *   sp: prints the width of row 200's span before, while the band is up, on the pass that wipes it,
 *       and after
 *   HUD_STYLE=0..3 (classic, minimal, rangefinder, clean), HUD_BATT=percent, HUD_OUT=file.ppm */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../fos.h"

void sim_fonts();             /* fonts.c */

/* the HUD's texts are read through the language table like the rest: English here */
const char *fos_tr(const char *text) { return text; }

void *fos_port_alloc(int size) { return malloc(size); }
void fos_port_free(void *p) { free(p); }
/* no card: the canisters keep their painted labels (fos_film.c reads FOSCANS.BIN off one) */
const char *fos_port_card() { return ""; }
void *fos_port_open(const char *path, int write) { return NULL; }
int fos_port_read(void *f, void *buf, int size) { return 0; }
int fos_port_seek(void *f, int offset) { return -1; }
void fos_port_close(void *f) { }

static uint8_t ov[480 * 960];

/* the HUD put together 48 rows at a time, as the camera puts it together (hud_put): the rows stay in
 * ov, and the spans are asked for row by row as hud_put asks. row200 gets the width of the span row
 * 200 had in the pass, 0 if none */
static void band_pass(const struct fos_hud *h, const struct fos_hud_palette *p, int *row200)
{
    for (int y0 = 0; y0 < 480; y0 += 48)
    {
        fos_hud_draw_rows(ov + y0 * 960, 960, y0, 48, h, p);
        for (int y = y0; y < y0 + 48; y++)
        {
            int x[4], n = fos_hud_spans(h->style, y, x);
            if (y == 200 && row200) *row200 = n ? x[1] - x[0] : 0;
        }
    }
}

int main(int argc, char **argv)
{
    struct fos_hud_palette p = { 0, 2, 1, 8, 12, { 0 } };
    for (int i = 0; i <= 100; i++) p.gray[i] = 38 + i * 41 / 100;
    struct fos_hud h = { 1, 1, 1, 13, 6, 15, "125", 12, 36, 0, 1, 1, "PORTRA 400" };
    if (argc > 1 && argv[1][0] == '0') { h.lit = 0; h.need_wind = 1; }
    if (argc > 1 && argv[1][0] == 'e') { h.finished = 1; strcpy(h.shutter, "0.5\""); h.want = 30; }
    int wg = argc > 1 && !strcmp(argv[1], "wg");
    int sp = argc > 1 && !strcmp(argv[1], "sp");
    if (argc > 1 && (argv[1][0] == 'w' || !strncmp(argv[1], "pw", 2)) && !wg)
    {
        const char *a = argv[1] + (argv[1][0] == 'w' ? 1 : 2);
        h.finished = 1;
        h.warn = *a == '2' ? 2 : 1;
    }
    h.iso = 400;
    h.style = getenv("HUD_STYLE") ? atoi(getenv("HUD_STYLE")) : 0;
    h.batt = getenv("HUD_BATT") ? atoi(getenv("HUD_BATT")) : 82;
    h.batt_exact = 1;
    h.flash = 1;
    if (h.style) h.need_wind = 0;           /* the other viewfinders as they are between frames */
    fos_gfx_init();
    sim_fonts();
    if (sp)
    {
        /* the band's rows are claimed while it is up, and for the one pass that wipes it: row 200 is
         * inside the classic viewfinder's focusing box (296..425) the rest of the time */
        int x[4], n, up = 0, wipe = 0;
        h.warn = 0;
        n = fos_hud_spans(h.style, 200, x); printf("before %d\n", n ? x[1] - x[0] : 0);
        h.warn = 1;
        band_pass(&h, &p, &up);
        printf("up %d\n", up);
        h.warn = 0;
        band_pass(&h, &p, &wipe);
        printf("wipe %d\n", wipe);
        n = fos_hud_spans(h.style, 200, x); printf("after %d\n", n ? x[1] - x[0] : 0);
        return 0;
    }
    if (wg)
    {
        /* drawn straight onto the screen: the band is steady, and the second draw, with the warning
         * gone, wipes it */
        h.finished = 1;
        h.warn = 1;
        fos_hud_draw(ov, 960, &h, &p);
        h.warn = 0;
        fos_hud_draw(ov, 960, &h, &p);
    }
    else if (argc > 1 && argv[1][0] == 'p') { h.want = h.fstop + 2; fos_hud_plate(ov, 960, &h, &p); }
    else fos_hud_draw(ov, 960, &h, &p);

    static uint8_t lv[480 * 720 * 3];
    int have_lv = 0;
    if (argc > 2)
    {
        FILE *pf = fopen(argv[2], "rb");
        int w = 0, ht = 0, mx = 0;
        if (pf && fscanf(pf, "P6 %d %d %d", &w, &ht, &mx) == 3 && w == 720 && ht == 480 && mx == 255 && fgetc(pf) != EOF)
            have_lv = fread(lv, 1, sizeof(lv), pf) == sizeof(lv);
        if (!have_lv) fprintf(stderr, "%s: not a 720 x 480 PPM, using the made-up picture\n", argv[2]);
        if (pf) fclose(pf);
    }

    /* a dusk street as LiveView: sky gradient, a sun, dark buildings */
    FILE *f = fopen(getenv("HUD_OUT") ? getenv("HUD_OUT") : "out/hud.ppm", "wb");
    fprintf(f, "P6 720 480 255\n");
    for (int y = 0; y < 480; y++)
        for (int x = 0; x < 720; x++)
        {
            int r, g, b;
            float t = y / 480.0f;
            r = (int) (230 - 120 * t); g = (int) (150 - 70 * t); b = (int) (120 + 40 * t);
            float d = sqrtf((x - 250.0f) * (x - 250.0f) + (y - 230.0f) * (y - 230.0f));
            if (d < 40) { r = 255; g = 230; b = 190; }
            int roof = 300 + (int) (30 * sinf(x / 37.0f)) + ((x / 90) % 2) * 40;
            if (y > roof) { r = 40; g = 34; b = 38; }
            if (have_lv) { const uint8_t *q = lv + (y * 720 + x) * 3; r = q[0]; g = q[1]; b = q[2]; }
            int k = ov[y * 960 + x];
            if (k == 1) r = g = b = 255;
            else if (k == 2) r = g = b = 0;
            else if (k == 8) { r = 240; g = 30; b = 30; }
            else if (k == 12) { r = 120; g = 12; b = 12; }
            else if (k >= 38 && k <= 79) r = g = b = (k - 38) * 255 / 41;
            fputc(r, f); fputc(g, f); fputc(b, f);
        }
    fclose(f);
    return 0;
}
