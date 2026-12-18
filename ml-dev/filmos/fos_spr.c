/* fos_spr.c: sprites for Film OS 2 (fos_spr.h) */

#include <string.h>
#include "fos.h"
#include "fos_spr.h"

/* a gap shorter than this inside a run is copied with it: the backdrop is the same along a row, so
 * the gap's pixels are the backdrop's wherever the sprite goes, and one run costs less than two */
#define GAP_MERGE 8

#define RUN_HDR 4                   /* uint16_t skip, uint16_t len */

static int row_runs(const uint8_t *px, const uint8_t *bg, int w, uint8_t *out)
{
    int n = 0, x = 0;
    while (x < w)
    {
        int s = x;
        while (x < w && px[x] == bg[x]) x++;
        if (x == w) break;
        int a = x, b = x;
        while (x < w)
        {
            if (px[x] != bg[x]) { b = ++x; continue; }
            int g = x;
            while (x < w && px[x] == bg[x] && x - g < GAP_MERGE) x++;
            if (x == w || px[x] == bg[x]) { x = b; break; }
        }
        int len = b - a, pad = len & 1;
        if (out)
        {
            uint16_t hdr[2] = { (uint16_t)(a - s), (uint16_t)len };
            memcpy(out + n, hdr, RUN_HDR);
            memcpy(out + n + RUN_HDR, px + a, len);
            if (pad) out[n + RUN_HDR + len] = 0;
        }
        n += RUN_HDR + len + pad;
        x = b;
    }
    if (out) memset(out + n, 0, RUN_HDR);
    return n + RUN_HDR;
}

struct fos_spr *fos_spr_take(const struct fos_canvas *cv, const uint8_t *bg, int x, int y, int w, int h)
{
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > cv->w) w = cv->w - x;
    if (y + h > cv->h) h = cv->h - y;
    if (w <= 0 || h <= 0) return 0;

    /* the box tight round what differs */
    int y0 = h, y1 = -1, x0 = w, x1 = -1;
    for (int j = 0; j < h; j++)
    {
        const uint8_t *p = cv->px + (y + j) * cv->pitch + x, *b = bg + (y + j) * cv->pitch + x;
        for (int i = 0; i < w; i++)
            if (p[i] != b[i])
            {
                if (j < y0) y0 = j;
                y1 = j;
                if (i < x0) x0 = i;
                if (i > x1) x1 = i;
            }
    }
    if (y1 < 0) return 0;
    x += x0; y += y0; w = x1 - x0 + 1; h = y1 - y0 + 1;

    int head = (int)sizeof(struct fos_spr) + h * 4, size = head;
    for (int j = 0; j < h; j++)
        size += row_runs(cv->px + (y + j) * cv->pitch + x, bg + (y + j) * cv->pitch + x, w, 0);

    struct fos_spr *s = fos_port_alloc(size);
    if (!s) return 0;
    s->w = w; s->h = h; s->ox = x; s->oy = y; s->size = size;
    uint8_t *out = (uint8_t *)s;
    int at = head;
    for (int j = 0; j < h; j++)
    {
        s->rows[j] = at;
        at += row_runs(cv->px + (y + j) * cv->pitch + x, bg + (y + j) * cv->pitch + x, w, out + at);
    }
    return s;
}

static void copy_remap(uint8_t *d, const uint8_t *s, int n, const uint8_t *remap)
{
    while (n >= 4)
    {
        d[0] = remap[s[0]]; d[1] = remap[s[1]]; d[2] = remap[s[2]]; d[3] = remap[s[3]];
        d += 4; s += 4; n -= 4;
    }
    while (n--) *d++ = remap[*s++];
}

void fos_spr_put(struct fos_canvas *cv, const struct fos_spr *s, int x, int y, const uint8_t *remap)
{
    if (!s) return;
    int ja = cv->cy0 - y, jb = cv->cy1 - y;
    if (ja < 0) ja = 0;
    if (jb > s->h) jb = s->h;
    if (x >= cv->cx1 || x + s->w <= cv->cx0) return;
    int whole = x >= cv->cx0 && x + s->w <= cv->cx1;
    const uint8_t *base = (const uint8_t *)s;
    for (int j = ja; j < jb; j++)
    {
        const uint8_t *r = base + s->rows[j];
        uint8_t *row = cv->px + (y + j) * cv->pitch;
        int at = x;
        for (;;)
        {
            const uint16_t *hdr = (const uint16_t *)r;
            int len = hdr[1];
            if (!len) break;
            at += hdr[0];
            const uint8_t *px = r + RUN_HDR;
            r += RUN_HDR + len + (len & 1);
            int a = at, n = len;
            at += len;
            if (!whole)
            {
                if (a < cv->cx0) { px += cv->cx0 - a; n -= cv->cx0 - a; a = cv->cx0; }
                if (a + n > cv->cx1) n = cv->cx1 - a;
                if (n <= 0) continue;
            }
            if (remap) copy_remap(row + a, px, n, remap);
            else memcpy(row + a, px, n);
        }
    }
}

void fos_spr_free(struct fos_spr *s)
{
    if (s) fos_port_free(s);
}
