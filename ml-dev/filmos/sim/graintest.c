/* graintest: the grain the darkroom draws is the film stock's.
 *
 *   ./out/graintest
 *
 * A film stock's look gives a strength (grain) and a clump width (grain_size). The print's
 * grain has to be as strong at every clump width, its clumps as wide as Darkrooms draws them
 * -- grain_size against the frame's short side, so wider on a bigger print -- and a clump must
 * not turn into a pattern of its own (no alternation: #104).
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../fos.h"
#include "../fos_dev.h"
#include "../fos_gfx.h"

/* the camera's port, as far as a test needs it: memory, which check_no_room can have run out
 * after a number of allocations, as a camera with too little free does, and what is still held */
static int alloc_left = -1, alloc_refused, alloc_live;
void *fos_port_alloc(int size)
{
    if (alloc_left == 0) { alloc_refused++; return NULL; }
    if (alloc_left > 0) alloc_left--;
    void *p = malloc(size);
    if (p) alloc_live++;
    return p;
}
void  fos_port_free(void *p) { if (p) alloc_live--; free(p); }
void  fos_port_log(const char *msg) { (void) msg; }
int   fos_port_ms(void) { return 0; }
int   fos_port_dev_cap(void) { return 0; }
void  fos_dev_test_sample(int x, int y, int v) { (void) x; (void) y; (void) v; }

#define W 720
#define H 160

static uint8_t print[H * W * 3];
static int fail;

/* the film stock's grain that lands the strength chain on 2400, which is what these checks were
 * read at */
#define STOCK_GRAIN 0.021226112f

static void ok(const char *what, int pass, const char *detail)
{
    if (!pass) fail = 1;
    printf("%s  %s%s%s\n", pass ? "ok  " : "FAIL", what, *detail ? ": " : "", detail);
}

/* Darkrooms' grain profile, read off its own prints of the same frames at 2736 x 1824 and
 * 5472 x 3648 (three film stocks at both sizes): at u = lag / clump, how much a pixel's grain
 * agrees with the one u clumps along. It is the same shape at every film stock and every size. */
static const double RHO[][2] = {
    { 0.0, 1.000 }, { 0.5, 0.887 }, { 0.667, 0.761 }, { 0.75, 0.699 }, { 1.0, 0.653 },
    { 1.333, 0.442 }, { 1.5, 0.400 }, { 2.0, 0.242 }, { 2.5, 0.104 }, { 3.0, 0.088 },
    { 3.5, 0.060 }, { 4.0, 0.039 }, { 5.0, 0.008 }, { 6.0, 0.002 }, { 8.0, 0.0 }
};

static double rho(double u)
{
    unsigned n = sizeof(RHO) / sizeof(RHO[0]);
    if (u <= RHO[0][0]) return RHO[0][1];
    for (unsigned i = 1; i < n; i++)
        if (u <= RHO[i][0])
            return RHO[i - 1][1] + (RHO[i][1] - RHO[i - 1][1]) *
                   (u - RHO[i - 1][0]) / (RHO[i][0] - RHO[i - 1][0]);
    return 0.0;
}

/* The font blob the camera reads, and what the loader has to refuse. tex_glyph and draw_glyph walk
 * a glyph's runs to the w * h pixels it claims, so a glyph pointing past its bits, or whose runs
 * cannot reach that many pixels, is read past the font: the loader has to turn both away. The
 * shipped blob is checked too, so a bound that refuses a good font is caught here rather than on a
 * camera drawing nothing. */
/* where out/FOSFONT.BIN is, from the way this was run: beside the binary */
static char font_blob[600];

static void font_checks(void)
{
    char b[200];
    static uint8_t blob[1 << 20], bad[1 << 20];
    FILE *fp = fopen(font_blob, "rb");
    if (!fp) { ok("the font blob is where the card keeps it", 0, font_blob); return; }
    int size = (int) fread(blob, 1, sizeof(blob), fp);
    fclose(fp);
    if (size == (int) sizeof(blob)) { ok("the font blob fits the buffer", 0, "1 MB or larger"); return; }

    int loaded = fos_fonts_load(blob, size);
    ok("the shipped font blob loads", loaded == 1, font_blob);
    if (!loaded) return;

    /* everything taken from the good blob is taken now: a refused blob zeroes the slot it was
     * reading and leaves the fonts after it pointing into the refused copy, so the live fonts cannot
     * be asked for offsets once a refusal has happened */
    size_t goff = (size_t) ((const uint8_t *) fos_font_xs.glyphs - blob);
    /* where xs's bits end: the glyph table starts there, so the distance is the bitmap and the
     * padding after it, not the gap to the next font, which also holds this one's glyphs, lut and
     * kerning. It is 4272 here, and the bitmap itself 4270 */
    size_t bits_xs = (size_t) ((const uint8_t *) fos_font_xs.glyphs - (const uint8_t *) fos_font_xs.bits);
    size_t lo = (size_t) ((const uint8_t *) fos_font_xs.lut - blob);
    size_t nglyphs_xs = (size_t) ((const uint8_t *) fos_font_xs.lut - (const uint8_t *) fos_font_xs.glyphs) / 8;
    struct fos_glyph *g;

    /* a glyph pointing past its bitmap */
    memcpy(bad, blob, size);
    g = (struct fos_glyph *) (void *) (bad + goff);
    g[1].off = 0xFFFF;
    snprintf(b, sizeof(b), "a glyph at 0xFFFF in a %d byte bitmap", (int) bits_xs);
    int r = fos_fonts_load(bad, size);
    ok("a glyph past its bitmap is refused", r == 0, b);
    fos_fonts_load(blob, size);

    /* a glyph whose runs cannot reach the pixels it claims */
    memcpy(bad, blob, size);
    g = (struct fos_glyph *) (void *) (bad + goff);
    g[1].w = 255; g[1].h = 255;
    snprintf(b, sizeof(b), "a glyph claiming 255 by 255 pixels in %d bytes", (int) bits_xs);
    r = fos_fonts_load(bad, size);
    ok("a glyph whose runs cannot reach its pixels is refused", r == 0, b);
    fos_fonts_load(blob, size);

    /* a glyph of no width: it never advances a column, so every reader of its runs walks off the
     * end rather than stopping. Its rows are left as they were, so this is not a space glyph, whose
     * width is the thing that is real about it */
    memcpy(bad, blob, size);
    g = (struct fos_glyph *) (void *) (bad + goff);
    g[1].w = 0;
    snprintf(b, sizeof(b), "a glyph of no width and %d rows, at %d", (int) g[1].h, (int) g[1].off);
    r = fos_fonts_load(bad, size);
    ok("a glyph of no width is refused", r == 0, b);
    fos_fonts_load(blob, size);

    /* a refusal that happens after nine fonts have been read: every slot has to come back zero, or
     * the fonts the live-view HUD draws through point into the blob, which the caller frees. The last
     * font's own header is 20 bytes before its bits, and its kerning count is its third word */
    memcpy(bad, blob, size);
    {
        uint32_t *hdr = (uint32_t *) (void *) ((uint8_t *) bad + (size_t) ((const uint8_t *) fos_font_lsm.bits - blob) - 20);
        hdr[2] = 0x40000;                 /* 262144 kerning pairs: not a font any camera carries */
    }
    static const struct fos_font *slots[] = { &fos_font_xs, &fos_font_sm, &fos_font_md, &fos_font_mdb,
                                             &fos_font_lg, &fos_font_xl, &fos_font_num, &fos_font_lbig,
                                             &fos_font_lname, &fos_font_lsm,
                                             &fos_font_xs_fine, &fos_font_sm_fine, &fos_font_mdb_fine };
    r = fos_fonts_load(bad, size);
    int left = 0;                        /* counted after the refusal, which is the whole point */
    for (unsigned i = 0; i < sizeof(slots) / sizeof(slots[0]); i++) if (slots[i]->lut) left++;
    snprintf(b, sizeof(b), "refused in the last of ten fonts: %d of %d fonts still point at the blob",
             left, (int) (sizeof(slots) / sizeof(slots[0])));
    ok("a refusal leaves no font pointing at the blob", r == 0 && left == 0, b);
    fos_fonts_load(blob, size);

    /* and a lut naming a glyph the font has not got: nglyphs is one past the end of them */
    if (nglyphs_xs < 255)
    {
        memcpy(bad, blob, size);
        bad[lo] = (uint8_t) nglyphs_xs;
        snprintf(b, sizeof(b), "a lut naming glyph %d of %d", (int) nglyphs_xs, (int) nglyphs_xs);
        r = fos_fonts_load(bad, size);
        ok("a lut naming a glyph that is not there is refused", r == 0, b);
        fos_fonts_load(blob, size);
    }
    else
        ok("a lut naming a glyph that is not there is refused", 1, "skipped: this font has 255 glyphs");
}

/* the grain drawn: its strength in levels, and how much a pixel's grain agrees with the one
 * beside it (the clump's width) and with the one two along */
static void measure(int mono, int c, int level, double *strength, double *r1, double *r2)
{
    fos_dev_test_grain(print, W, H, c, W, STOCK_GRAIN, mono, level);
    double m = 0, v = 0, c1 = 0, c2 = 0;
    long n = 0;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) m += print[3 * (y * W + x) + 1], n++;
    m /= n;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++)
        {
            double a = print[3 * (y * W + x) + 1] - m;
            v += a * a;
            if (x + 1 < W) c1 += a * (print[3 * (y * W + x + 1) + 1] - m);
            if (x + 2 < W) c2 += a * (print[3 * (y * W + x + 2) + 1] - m);
        }
    v /= n;
    *strength = sqrt(v);
    *r1 = c1 / (v * n);
    *r2 = c2 / (v * n);
}

/* the drawn grain's own clump, for the plated runs to be held to */
static double drawn_a1, drawn_a2;

/* the mean and the variance of a field's green channel */
static void mean_var(const uint8_t *p, int w, int h, double *m, double *v)
{
    double s = 0, q = 0;
    long n = (long) w * h;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) s += p[3 * (y * w + x) + 1];
    s /= n;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) { double a = p[3 * (y * w + x) + 1] - s; q += a * a; }
    *m = s; *v = q / n;
}

/* how much a pixel's grain agrees with the one d along the row, and with the one d down the
 * column, in the terms measure() uses */
/* Both columns are centred on the field's own mean, not on their own: a pair that repeats still
 * reads exactly 1, which is what the repeat guard turns on, while the edge readings are a shifted
 * correlation whose bounds are the measured ones.  v is past the point of the correlation. */
static double col_agree(const uint8_t *p, int w, int h, int x, int d, double m, double v)
{
    double s = 0, a2 = 0, b2 = 0;
    (void) v;
    for (int y = 0; y < h; y++)
    {
        double a = p[3 * (y * w + x) + 1] - m, b = p[3 * (y * w + x + d) + 1] - m;
        s += a * b; a2 += a * a; b2 += b * b;
    }
    return s / sqrt(a2 * b2 + 1e-9);      /* the correlation: a column that repeats reads 1 */
}

static double row_agree(const uint8_t *p, int w, int h, int y, int d, double m, double v)
{
    double s = 0, a2 = 0, b2 = 0;
    (void) v;
    for (int x = 0; x < w; x++)
    {
        double a = p[3 * (y * w + x) + 1] - m, b = p[3 * ((y + d) * w + x) + 1] - m;
        s += a * b; a2 += a * a; b2 += b * b;
    }
    return s / sqrt(a2 * b2 + 1e-9);
}

/* A field tall enough to hold several of every plate's row edges, and wide enough for its column
 * edges: WF x W is 1000 rows an edge column, and 4 and 6 edge columns for the camera's pair (10 and
 * 14 for 128+127), which is what lets the check see a seam at all. */
#define WF 1000
static uint8_t platef[WF * W * 3];

/* The plate's checks, for one configuration: with no FOS_PLATE the grain is drawn, and the
 * strength is still the absolute the stock asks for.  With a plate, its edges have to meet
 * themselves on both axes and a pair must not repeat a column inside the print (#188, review). */
static void check_plate(const char *lg, const char *p2)
{
    char b[200];
    int p0 = lg ? 1 << atoi(lg) : 0;
    int p1 = lg && p2 && atoi(p2) >= 64 ? atoi(p2) : 0;
    /* The checks read the field at x + these and count edges modulo them: refuse a pair that would
     * read past the field, leave no edge to find, or be too small for the plate to be built at all
     * - plate_lg under 6 leaves the grain drawn, and the checks would then pass on nothing (#188). */
    if (lg && (p0 < 64 || p0 > W - 2 || p0 > WF - 2))
    { printf("skip  a plate of %d is not checkable here\n", p0); return; }
    if (p1 && (p1 < 64 || p1 > W - 2 || p1 > WF - 2))
    { printf("skip  a second plate of %d is not checkable here\n", p1); return; }
    if (lg)
    {
        setenv("FOS_PLATE", lg, 1);
        setenv("FOS_PLATE2", p2 ? p2 : "0", 1);
        setenv("FOS_PLATE_ORIGIN", "0", 1);   /* so the test knows where the plate's edges fall */
    }
    else
    {
        unsetenv("FOS_PLATE");
        unsetenv("FOS_PLATE2");
    }
    fos_dev_test_plate_reset();               /* nothing left of the configuration before */

    /* the strength is an absolute number of levels at a one pixel clump, where the grain is a draw
     * a pixel: a plate has to come to the same number, not to a fraction or a multiple of it.  The
     * grain itself draws 5.33 levels in colour at 120 (#188, review). */
    {
        double s, a1, a2;
        measure(0, 256, 120, &s, &a1, &a2);
        snprintf(b, sizeof(b), "%s clump 1 px: %.2f levels against the grain's own 5.33",
                 lg ? "plated," : "drawn,", s);
        ok("the strength is the stock's, not a fraction of it", fabs(s - 5.33) < 0.25, b);
        if (!lg) { drawn_a1 = a1; drawn_a2 = a2; return; }
        /* the clump is the taps' doing: a plate built from the wrong taps keeps its strength and
         * loses this, which the strength check alone cannot see (#188, review) */
        snprintf(b, sizeof(b), "plated, clump 1 px: %.3f and %.3f against the drawn %.3f and %.3f",
                 a1, a2, drawn_a1, drawn_a2);
        ok("the plate's clump is the drawn grain's", fabs(a1 - drawn_a1) < 0.06 && fabs(a2 - drawn_a2) < 0.06, b);
    }

    {
        double m, v, e, in, r0, r1;
        int ne, ni;

        fos_dev_test_grain(platef, W, WF, 256, W, STOCK_GRAIN, 0, 120);
        mean_var(platef, W, WF, &m, &v);

        /* every place the plate's index runs off one of its edges in this field, against the same
         * field's own inside: the seam this is for takes about 0.6 off the agreement, and the
         * estimate itself wanders by a tenth or two, so the bound catches the seam, not the wander */
        e = in = 0; ne = ni = 0;
        for (int x = 0; x + 1 < W; x++)
        {
            double a = col_agree(platef, W, WF, x, 1, m, v);
            if ((x + 1) % p0 == 0 || (p1 && (x + 1) % p1 == 0)) { e += a; ne++; }
            else if (x % 5 == 0) { in += a; ni++; }
        }
        e /= ne; in /= ni;
        snprintf(b, sizeof(b), "%d+%d across its edges %.3f at %d of them, inside it %.3f",
                 p0, p1, e, ne, in);
        ok("the plate's edges meet themselves", fabs(e - in) < 0.25, b);

        e = in = 0; ne = ni = 0;
        for (int y = 0; y + 1 < WF; y++)
        {
            double a = row_agree(platef, W, WF, y, 1, m, v);
            if ((y + 1) % p0 == 0 || (p1 && (y + 1) % p1 == 0)) { e += a; ne++; }
            else if (y % 5 == 0) { in += a; ni++; }
        }
        e /= ne; in /= ni;
        snprintf(b, sizeof(b), "%d+%d down its edges %.3f at %d of them, inside it %.3f",
                 p0, p1, e, ne, in);
        ok("the plate's edges meet themselves down the print", fabs(e - in) < 0.25, b);

        if (p1)
        {
            /* read from column 0, which is what makes the clamp's p <= W - 2 the whole bound */
            r0 = col_agree(platef, W, WF, 0, p0, m, v);
            r1 = col_agree(platef, W, WF, 0, p1, m, v);
            snprintf(b, sizeof(b), "%d+%d one plate along: %.3f at %d columns, %.3f at %d",
                     p0, p1, r0, p0, r1, p1);
            /* a repeat is 1.000 here, the camera's pair 0.87 and 0.80: an unnormalised sum read the
             * repeat *lower* than the healthy pair and passed it (#188, review) */
            ok("the pair does not repeat a column", fabs(r0) < 0.95 && fabs(r1) < 0.95, b);
        }
    }
}

/* No room for the plate: the camera's own case, where the memory free is less than the plate asks
 * (the 6D's 1.7 MB against the pair's 2.07 MB), so every frame there takes this road.  At each
 * allocation the build makes, the camera says no: the grain is then drawn, byte for byte as with no
 * plate, and what the build had already got is given back.  Under ASan (graintest-san) a read of the
 * plate it let go, or one it never got, stops the test as well. */
static uint8_t room_drawn[H * W * 3], room_got[H * W * 3];
static void check_no_room(void)
{
    char b[200];
    unsetenv("FOS_PLATE");
    unsetenv("FOS_PLATE2");
    fos_dev_test_plate_reset();
    fos_dev_test_grain(room_drawn, W, H, 256, W, STOCK_GRAIN, 0, 120);

    setenv("FOS_PLATE", "8", 1);              /* the camera's sizes */
    setenv("FOS_PLATE2", "257", 1);
    setenv("FOS_PLATE_ORIGIN", "0", 1);
    int refused = 0, same = 1, held = 0, built = 0;
    for (int k = 0; k < 16; k++)
    {
        fos_dev_test_plate_reset();
        int live = alloc_live;
        alloc_left = k; alloc_refused = 0;
        fos_dev_test_grain(room_got, W, H, 256, W, STOCK_GRAIN, 0, 120);
        alloc_left = -1;
        if (!alloc_refused) { built = 1; break; }   /* the build had all it asked for */
        refused++;
        if (memcmp(room_got, room_drawn, sizeof(room_got))) same = 0;
        if (alloc_live != live) held = 1;          /* a failed build keeps nothing */
    }
    fos_dev_test_plate_reset();
    unsetenv("FOS_PLATE");
    unsetenv("FOS_PLATE2");
    unsetenv("FOS_PLATE_ORIGIN");

    snprintf(b, sizeof(b), "refused at %d of the build's allocations: %s, %s", refused,
             same ? "the drawn grain each time" : "a print not the drawn grain's",
             held ? "and memory still held" : "nothing held");
    ok("with no room for the plate, the grain is drawn and nothing is kept", built && refused > 0 && same && !held, b);
}

int main(int argc, char **argv)
{
    char b[200];
    (void) argc;
    /* FOSFONT.BIN, from wherever this was run: beside the binary, or under the repository root. The
     * first that opens is the one the checks read, and whichever it settles on is printed with them,
     * so a run that cannot find the blob says which name it used */
    static char beside[600];
    static const char *cand[] = { beside, "FOSFONT.BIN", "out/FOSFONT.BIN", "ml-dev/filmos/sim/out/FOSFONT.BIN" };
    if (argv && argv[0] && strrchr(argv[0], '/'))
    {
        snprintf(beside, sizeof(beside), "%s", argv[0]);
        char *slash = strrchr(beside, '/');
        snprintf(slash + 1, sizeof(beside) - (size_t) (slash + 1 - beside), "FOSFONT.BIN");
    }
    for (unsigned i = 0; i < sizeof(cand) / sizeof(cand[0]); i++)
    {
        if (!cand[i][0]) continue;
        FILE *t = fopen(cand[i], "rb");
        if (t) { fclose(t); snprintf(font_blob, sizeof(font_blob), "%s", cand[i]); break; }
    }
    if (!font_blob[0]) snprintf(font_blob, sizeof(font_blob), "%s", cand[3]);
    static const int mono[2] = { 0, 1 };
    /* the clumps, in 1/256 of a print pixel: a draw a pixel, then a quarter of one and up */
    static const int cs[] = { 0, 64, 128, 256, 384, 512, 640 };

    /* the strength is the film stock's at every clump */
    for (int m = 0; m < 2; m++)
    {
        double s0, r1, r2, s, a1, a2;
        measure(mono[m], 0, 120, &s0, &r1, &r2);
        for (unsigned i = 1; i < sizeof(cs) / sizeof(cs[0]); i++)
        {
            measure(mono[m], cs[i], 120, &s, &a1, &a2);
            snprintf(b, sizeof(b), "%s clump of %d/256 of a pixel: %.2f levels against %.2f at a draw a pixel",
                     mono[m] ? "mono" : "colour", cs[i], s, s0);
            ok("the same strength", s > s0 * 0.85 && s < s0 * 1.15, b);
        }
    }

    /* and the clump drawn is Darkrooms': its agreement with the pixel beside it and with the one
     * two along is the profile read off Darkrooms' prints at that clump, from a quarter of a pixel
     * to a pixel and a half (#104) */
    for (unsigned i = 1; i < sizeof(cs) / sizeof(cs[0]) && cs[i] <= 384; i++)
    {
        double s, a1, a2, sd = cs[i] / 256.0;
        measure(0, cs[i], 120, &s, &a1, &a2);
        double want1 = rho(1.0 / sd), want2 = rho(2.0 / sd);
        snprintf(b, sizeof(b), "clump %.2f px: %.3f against Darkrooms' %.3f at one, %.3f against %.3f at two",
                 sd, a1, want1, a2, want2);
        ok("the clump is the one Darkrooms draws", fabs(a1 - want1) < 0.06 && fabs(a2 - want2) < 0.06, b);
    }

    /* the clumps are the film stock's: a wider one agrees more with its neighbour */
    for (int m = 0; m < 2; m++)
    {
        double s, a1, a2, prev = -1;
        /* from a clump of a third of a pixel up: below that the grain is one draw a pixel and cannot
         * be finer, so there is nothing there to widen */
        for (int c = 96; c <= 384; c += 32)
        {
            measure(mono[m], c, 120, &s, &a1, &a2);
            snprintf(b, sizeof(b), "%s, %d/256 of a pixel: %.3f (was %.3f at less)", mono[m] ? "mono" : "colour", c, a1, prev);
            ok("clumps wider with the size", a1 > prev, b);
            prev = a1;
        }
    }

    /* the weight the grain is added by is the lab's, strongest in the mid tones:
     * 160/247 at 40, 206/247 at 190 (#104, #186) */
    {
        double s40, s96, s190, d1, d2;
        measure(0, 1, 40, &s40, &d1, &d2);
        measure(0, 1, 96, &s96, &d1, &d2);
        measure(0, 1, 190, &s190, &d1, &d2);
        snprintf(b, sizeof(b), "40: %.2f, 96: %.2f, 190: %.2f levels", s40, s96, s190);
        ok("the weight is a dome over the tones", s96 > s40 * 1.4 && s96 > s190 * 1.1, b);
        snprintf(b, sizeof(b), "%.2f levels against the mid tones' %.2f, the lab's 160/247", s40, s96);
        ok("the weight over the shadows is the lab's", fabs(s40 - s96 * 160.0 / 247.0) < s96 * 0.05, b);
        snprintf(b, sizeof(b), "%.2f levels against the mid tones' %.2f, the lab's 206/247", s190, s96);
        ok("the weight at 190 is the lab's", fabs(s190 - s96 * 206.0 / 247.0) < s96 * 0.05, b);
    }

    /* and a clump is not a pattern: no alternation of the grain */
    for (int m = 0; m < 2; m++)
        for (int c = 0; c <= 768; c += 32)
        {
            double s, a1, a2;
            measure(mono[m], c, 120, &s, &a1, &a2);
            if (a2 <= -0.05)
            {
                snprintf(b, sizeof(b), "%s, %d/256 of a pixel: %.3f at two", mono[m] ? "mono" : "colour", c, a2);
                ok("no alternation", 0, b);
            }
        }
    ok("no alternation", 1, "every clump 0..1.5 pixels agrees with the one two along");

    /* the looks map: a coarser stock's grain is wider on every print, on a print a third of
     * the frame wide as wide as the stock's, and wider on a bigger print */
    {
        const struct fos_look *fast = 0, *slow = 0;
        for (int i = 0; i < fos_nlooks; i++)
        {
            if (!strcmp(fos_looks[i].key, "trix400")) fast = &fos_looks[i];
            if (!strcmp(fos_looks[i].key, "ektar100")) slow = &fos_looks[i];
        }
        if (!fast || !slow) ok("two film stocks to compare", 0, "trix400 and ektar100 are not in fos_looks");
        else
        {
            int f, s;
            f = fos_dev_test_grain_clump(fast, 1728, 3456);
            s = fos_dev_test_grain_clump(slow, 1728, 3456);
            snprintf(b, sizeof(b), "trix400 %d/256 of a pixel, ektar100 %d/256, on a third of the frame", f, s);
            ok("the coarser stock's grain is wider", f > s, b);

            int f3 = fos_dev_test_grain_clump(fast, 2592, 3456), s3 = fos_dev_test_grain_clump(slow, 2592, 3456);
            snprintf(b, sizeof(b), "large: trix400 %d/256 of a pixel, ektar100 %d/256", f3, s3);
            ok("a bigger print shows the same grain wider", f3 > f && s3 > s, b);

            /* the clump's width goes with the print's, one to one */
            snprintf(b, sizeof(b), "a third of the frame %d/256, half of it %d/256 (1.5 times)", f, f3);
            ok("in step with the print's width", (f3 * 10 > f * 14 && f3 * 10 < f * 16), b);

            snprintf(b, sizeof(b), "a print smaller than a twelfth of the frame: %d/256 of a pixel",
                     fos_dev_test_grain_clump(slow, 400, 3456));
            ok("no clump at all where the print can't show it", fos_dev_test_grain_clump(slow, 400, 3456) <= 26, b);
        }
    }

    /* The scale a frame is divided by comes from the body's own name now, and the
     * computer build has no camera configured: without the lookup every frame
     * would be divided by the fallback, the EOS M's, which is 13.9 per cent out
     * for a 6D (#132). */
    {
        ok("a 6D's name takes its own scale", fos_dev_test_white_for("Canon EOS 6D") == 15490, "15490");
        ok("an alias is the same body", fos_dev_test_white_for("Canon EOS Rebel T3i") == 13584, "the 600D's 13584");
        ok("the padding a body writes is trimmed", fos_dev_test_white_for("Canon EOS 6D    ") == 15490, "15490");
        ok("a name we do not know leaves the build's scale", fos_dev_test_white_for("Canon EOS 9D") == 0, "0");
        ok("a damaged name is not a body", fos_dev_test_white_for("Ca") == 0, "0");
    }

    /* The sensor's colours are per camera too, in the chain beside the scale, and the
     * computer build has no camera configured: the frame's name has to take it to the
     * ones its body has (#132). */
    {
        const float (*sixd)[3] = fos_dev_test_xyz_for("Canon EOS 6D");
        const float (*eosm)[3] = fos_dev_test_xyz_for("Canon EOS M");
        snprintf(b, sizeof(b), "the 6D's %.4f against the EOS M's %.4f",
                 sixd ? (double) sixd[0][0] : -1.0, eosm ? (double) eosm[0][0] : -1.0);
        ok("the frame's name takes its own sensor's colours",
           sixd && eosm && sixd[0][0] > 0.70 && eosm[0][0] > 0.65 && sixd[0][0] != eosm[0][0], b);
        ok("an unknown body leaves the build's own colours", fos_dev_test_xyz_for("Canon EOS 9D") == 0, "0");
    }

    /* the camera's 257 fold, which the simulator never takes, has to be the modulo exactly */
    {
        int bad = 0;
        for (int x = -300; x < 40000; x++)
            if (fos_dev_test_fold257(x) != ((x % 257) + 257) % 257) bad++;
        snprintf(b, sizeof(b), "%d of 40300 differ from the modulo", bad);
        ok("the 257 fold is the modulo", bad == 0, b);
    }

    /* the same checks with the grain drawn into a plate: the camera's own pair of 256 and 257, one
     * plate on its own, and a smaller pair whose second plate, 127, is awkwardly sized as well --
     * so the one run of this test covers the plate, and CI does not have to set anything */
    check_plate(NULL, NULL);
    check_plate("8", "257");
    check_plate("8", NULL);            /* one plate alone, which the camera never builds */
    check_plate("7", "127");
    /* Below the width Darkrooms' own smallest print comes to -- half the sensor each way, which is
     * the camera's Large -- the paper cannot resolve the grain, and a pixel averages several clumps,
     * so the grain is drawn in proportion to the print's width: a print that small used to carry as
     * much grain as the Large, which reads as coarse grain (#104, #186). Both draws come through the
     * strength the camera draws with, so the law cannot be missing there and pass here. The same
     * clump both times: only the width is under test. */
    {
        double s[2] = { 0, 0 };
        const int w[2] = { 720, 320 };
        for (int i = 0; i < 2; i++)
        {
            fos_dev_test_grain(print, w[i], H, 179, 1824, STOCK_GRAIN, 0, 120);
            double m = 0, v = 0;
            long n = 0;
            for (int y = 0; y < H; y++)
                for (int x = 0; x < w[i]; x++)
                {
                    double t = print[3 * (y * w[i] + x) + 1];
                    m += t; v += t * t; n++;
                }
            m /= n; v = v / n - m * m;
            s[i] = sqrt(v);
        }
        snprintf(b, sizeof(b), "%.2f levels at 320 against %.2f at 720, %.3f of it against the width's %.3f",
                 s[1], s[0], s[1] / s[0], 320.0 / 720.0);
        ok("a print below Darkrooms' size carries the grain its width does",
           fabs(s[1] / s[0] - 320.0 / 720.0) < 0.03, b);

        /* and the width it is measured against is the camera's Large print, in the frame's own
         * orientation: read the frame's short side where the print's width goes and every print
         * under the Large is scaled by the wrong number, which no other check here would see */
        snprintf(b, sizeof(b), "6D 3:2 %d and %d, a 2:1 crop %d and %d",
                 fos_dev_test_grain_half_w(5472, 3648, 0), fos_dev_test_grain_half_w(5472, 3648, 1),
                 fos_dev_test_grain_half_w(5472, 2736, 0), fos_dev_test_grain_half_w(5472, 2736, 1));
        ok("the reference is the Large print's own width",
           fos_dev_test_grain_half_w(5472, 3648, 0) == 2736 && fos_dev_test_grain_half_w(5472, 3648, 1) == 1824 &&
           fos_dev_test_grain_half_w(5472, 2736, 0) == 2736 && fos_dev_test_grain_half_w(5472, 2736, 1) == 1368, b);
    }

    /* The chain's own number, not a ratio of two draws: a uniform error in the strength leaves every
     * other check here passing. This is the value the rest of the suite's numbers were read at
     * (#188, review). */
    {
        int s = fos_dev_test_grain_strength(STOCK_GRAIN);
        snprintf(b, sizeof(b), "STOCK_GRAIN with no spread comes to %d, against the 2400 the rest of the suite's numbers were read at", s);
        ok("the strength's absolute scale is the one the checks were read at", s == 2400, b);
    }
    check_no_room();
    font_checks();

    printf("graintest: %s\n", fail ? "failed" : "all passed");
    return fail;
}