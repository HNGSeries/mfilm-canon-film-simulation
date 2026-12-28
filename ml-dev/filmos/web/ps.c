/* ps: M-Film for the PowerShots in a browser (mfilm.app), as WebAssembly.
 *
 * web.c plays the EOS cameras with this repository's film OS. The PowerShots have the same film OS as M-Film's
 * CHDK repository changes and extends it (chdk/core there: the looks Touchable, Dial and MLite, and the touch
 * screen), and this file is the port for that one, as chdk/core/mf_port.c, mf_screen.c, mf_rolls.c and mf_core.c
 * are on the camera. ps.sh builds it, a program for each camera, since the buttons' names, the looks and the
 * print sizes are fixed when it is compiled (mf_camera.h).
 *
 * The page (site/assets/sim/ps/camera.js) runs it. What differs from web.c for the page:
 *   - the picture is made here, in RGBA (web_rgba): a look may show photographs in colours of their own over the
 *     film OS's 254 (fos_port_tiles)
 *   - web.need waits for a file the page can fetch and the card has not got yet: a film's colour table, a language
 *   - web_touch: a finger on the screen, on the camera that M-Film can read it on
 */

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "fos.h"
#include "fos_ui.h"
#include "fos_dev.h"
#include "fos_lang.h"
#include "fos_touch.h"
#include "mfilm_config.h"

#define IMPORT(name) __attribute__((import_module("web"), import_name(name)))
#define EXPORT(name) __attribute__((export_name(name)))

IMPORT("sleep")   void web_sleep(int ms, int presented);   /* asynchronous: Asyncify unwinds here */
IMPORT("need")    void web_need(const char *path);         /* and here */
IMPORT("now")     int  web_now(void);
IMPORT("present") void web_present(void);
IMPORT("mode")    void web_mode(int ui);                   /* 1: M-Film is up, 0: the camera's own screen */
IMPORT("log")     void web_log(const char *msg);
IMPORT("clock")   void web_clock(char *buf, int size, int with_date);
IMPORT("event")   void web_event(int what, int a, int b);

/* as in web.c, as far as there is the same; EV_CANON_KEY: a button that is Canon's while M-Film is closed */
enum { EV_LOADED, EV_SHOT, EV_FINISHED, EV_REWOUND, EV_DEVELOPING, EV_WIND, EV_LV, EV_SCREEN, EV_CANON_KEY };

#define CARD "/card/"

static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

/* ---------------------------------------------------------------- the screen */

static uint8_t shadow[FOS_W * FOS_H];
static uint32_t out[FOS_W * FOS_H];             /* RGBA in memory, 0: the camera's picture shows through */
static uint32_t rgb[256];
static struct fos_tile tiles[FOS_TILES];
static int ntiles, dirty0 = FOS_H, dirty1, presented, dimmed;
static uint8_t async_data[256 * 1024];          /* Asyncify's stack (its first 8 bytes: start, end) */

EXPORT("web_rgba")  uint32_t *web_rgba(void) { return out; }
EXPORT("web_async") uint8_t *web_async_ptr(void)
{
    ((uint32_t *) async_data)[0] = (uint32_t) (uintptr_t) (async_data + 8);
    ((uint32_t *) async_data)[1] = (uint32_t) (uintptr_t) (async_data + sizeof(async_data));
    return async_data;
}

static uint32_t rgba(uint32_t c) { return 0xFF000000u | (c & 0xFF) << 16 | (c & 0xFF00) | (c >> 16 & 0xFF); }

static void dirty(int y0, int y1)
{
    if (y0 < dirty0) dirty0 = y0 < 0 ? 0 : y0;
    if (y1 > dirty1) dirty1 = y1 > FOS_H ? FOS_H : y1;
}

static void tile_row(int y, uint32_t *d)
{
    const uint8_t *s = shadow + y * FOS_W;
    for (int i = 0; i < ntiles; i++)
    {
        const struct fos_tile *t = &tiles[i];
        if (y < t->y || y >= t->y + t->h) continue;
        const uint16_t *p = t->px + (y - t->y) * t->w - t->x;
        for (int x = t->x < 0 ? 0 : t->x; x < t->x + t->w && x < FOS_W; x++)
        {
            if (s[x] != IX_TILE) continue;
            uint32_t c = p[x], r = c >> 11, g = c >> 5 & 63, b = c & 31;
            d[x] = 0xFF000000u | (b << 3 | b >> 2) << 16 | (g << 2 | g >> 4) << 8 | (r << 3 | r >> 2);
        }
    }
}

#if MF_PALETTE
/* Canon's screen on these cameras has 240 rows: two of the film OS's make one (mf_screen8.inc) */
static uint32_t mean(uint32_t a, uint32_t b)
{
    if (!a || !b) return a | b;
    return (a & 0xFEFEFEFEu) / 2 + (b & 0xFEFEFEFEu) / 2 + (a & b & 0x01010101u);
}
#endif

static void flush(void)
{
    if (dirty1 <= dirty0) return;
    int y0 = dirty0 & ~1, y1 = (dirty1 + 1) & ~1;
    dirty0 = FOS_H;
    dirty1 = 0;
    for (int y = y0; y < y1; y++)
    {
        const uint8_t *s = shadow + y * FOS_W;
        uint32_t *d = out + y * FOS_W;
        for (int x = 0; x < FOS_W; x++) d[x] = rgb[s[x]];
        if (ntiles) tile_row(y, d);
    }
#if MF_PALETTE
    for (int y = y0; y < y1; y += 2)
    {
        uint32_t *a = out + y * FOS_W, *b = a + FOS_W;
        for (int x = 0; x < FOS_W; x++) a[x] = b[x] = mean(a[x], b[x]);
    }
#endif
    web_present();
    presented = 1;
}

void fos_port_present(const uint8_t *rows, int pitch, int y0, int y1)
{
    if (rows != shadow + y0 * FOS_W)
        for (int y = y0; y < y1; y++) memcpy(shadow + y * FOS_W, rows + (y - y0) * pitch, FOS_W);
    dirty(y0, y1);
}

uint8_t *fos_port_screen(void) { return shadow; }

void fos_port_tiles(const struct fos_tile *t, int n)
{
    ntiles = n > FOS_TILES ? FOS_TILES : n;
    memcpy(tiles, t, (size_t) ntiles * sizeof(*t));
}

static uint32_t tuned(uint32_t c)
{
    int sat = fos_port_get(FS_SCR_SAT), warm = fos_port_get(FS_SCR_WARM), bright = fos_port_get(FS_SCR_BRIGHT);
    if (!sat && !warm && !bright) return c;
    return fos_screen_rgb(fos_screen_yuv_rgb(c, 235, 0, sat, warm, bright), 235);
}

static uint32_t shown(uint32_t c, int k)
{
#if MF_PALETTE
    k = k < 128 ? 0 : 256;                      /* no fades there: a picture is up or the screen is black */
#endif
    if (dimmed) k /= 5;
    return rgba((c >> 16) * k >> 8 << 16 | (c >> 8 & 0xFF) * k >> 8 << 8 | (c & 0xFF) * k >> 8);
}

static uint8_t photo[FOS_PRINT_COLOURS][3];
static int photo_up, photo_n, photo_k;

void fos_port_palette(void)
{
    photo_up = 0;
    for (int i = 1; i < 256; i++) rgb[i] = shown(tuned(fos_pal[i]), 256);
    dirty(0, FOS_H);
}

void fos_port_photo(const uint8_t (*p)[3], int n, int k)
{
    if (n > FOS_PRINT_COLOURS) n = FOS_PRINT_COLOURS;
    if (p != (const uint8_t (*)[3]) photo) memcpy(photo, p, (size_t) n * 3);
    photo_up = 1; photo_n = n; photo_k = k;
    for (int i = 1; i < 256; i++)
    {
        const uint8_t *c = i <= n ? photo[i - 1] : i >= FOS_FIXED_BASE && i < FOS_FIXED_BASE + FOS_FIXED_N ?
                           fos_fixed_rgb[i - FOS_FIXED_BASE] : (const uint8_t *) "\0\0\0";
        rgb[i] = shown(tuned((uint32_t) c[0] << 16 | (uint32_t) c[1] << 8 | c[2]), k);
    }
    dirty(0, FOS_H);
}

static void dim(int on)
{
    if (on == dimmed) return;
    dimmed = on;
    if (photo_up) fos_port_photo((const uint8_t (*)[3]) photo, photo_n, photo_k);
    else fos_port_palette();
}

/* ---------------------------------------------------------------- keys and fingers */

static int keyq[64], kq_head, kq_tail;
static struct fos_touch touchq[64];
static int tq_head, tq_tail;
static int ui_running, open_req = -1, abort_req, half_press;

EXPORT("web_key") void web_key(int k)
{
    int next = (kq_tail + 1) % 64;
    if (next != kq_head) { keyq[kq_tail] = k; kq_tail = next; }
}
static int key_pop(void)
{
    if (kq_head == kq_tail) return FK_NONE;
    int k = keyq[kq_head];
    kq_head = (kq_head + 1) % 64;
    return k;
}

/* Whether M-Film reads this camera's touch screen; what: TOUCH_DOWN .. TOUCH_LOST */
EXPORT("web_touches") int web_touches(void) { return MF_TOUCH; }
EXPORT("web_touch") void web_touch(int what, int x, int y)
{
    int next = (tq_tail + 1) % 64;
    if (!MF_TOUCH || !ui_running || next == tq_head) return;
    touchq[tq_tail] = (struct fos_touch) { what, clampi(x, 0, FOS_W - 1), clampi(y, 0, FOS_H - 1), web_now() };
    tq_tail = next;
}
int fos_port_touch(struct fos_touch *t)
{
    if (tq_head == tq_tail) return 0;
    *t = touchq[tq_head];
    tq_head = (tq_head + 1) % 64;
    return 1;
}

int fos_port_key() { return key_pop(); }
int fos_port_abort() { return abort_req; }
int fos_port_ms() { return web_now(); }
void fos_port_sleep(int ms)
{
    flush();
    web_sleep(ms, presented);
    presented = 0;
}

/* ---------------------------------------------------------------- memory and the card */

void *fos_port_alloc(int size) { return malloc((size_t) size); }
void *fos_port_spare(int size) { return malloc((size_t) size); }
void *fos_port_keep(int size) { return malloc((size_t) size); }
void fos_port_unkeep(void *p) { free(p); }
void fos_port_free(void *p) { free(p); }

const char *fos_port_card() { return CARD; }

static int size_of(const char *path)
{
    struct stat st;
    return stat(path, &st) || S_ISDIR(st.st_mode) ? -1 : (int) st.st_size;
}

/* a file of the camera's card that the page fetches only once it is wanted */
static void fetched(const char *path)
{
    if ((strstr(path, "ML/DARKROOM/LOOK") || strstr(path, FOS_LANG_DIR)) && size_of(path) < 0) web_need(path);
}

void *fos_port_open(const char *path, int write)
{
    if (!write) fetched(path);
    return fopen(path, write ? "wb" : "rb");
}
int  fos_port_read(void *f, void *buf, int size) { return (int) fread(buf, 1, (size_t) size, f); }
int  fos_port_write(void *f, const void *buf, int size) { return (int) fwrite(buf, 1, (size_t) size, f); }
int  fos_port_seek(void *f, int offset) { return fseek(f, offset, SEEK_SET); }
int  fos_port_close(void *f) { return f && !fclose(f); }
int  fos_port_size(const char *path) { fetched(path); return size_of(path); }

static int listed_size;
int fos_port_listed_size() { return listed_size; }

int fos_port_list(const char *dir, int (*fn)(void *ctx, const char *name, int is_dir), void *ctx)
{
    DIR *d = opendir(dir);
    if (!d) return -1;
    struct dirent *e;
    int n = 0;
    while ((e = readdir(d)))
    {
        if (e->d_name[0] == '.') continue;
        char path[300];
        struct stat st;
        snprintf(path, sizeof(path), "%s/%s", dir, e->d_name);
        int found = !stat(path, &st), is_dir = found && S_ISDIR(st.st_mode);
        listed_size = found && !is_dir ? (int) st.st_size : 0;
        n++;
        if (!fn(ctx, e->d_name, is_dir)) break;
    }
    closedir(d);
    return n;
}

int fos_port_mkdir(const char *path)
{
    struct stat st;
    if (!stat(path, &st)) return S_ISDIR(st.st_mode) ? 0 : -1;
    return mkdir(path, 0777);
}

int fos_port_remove(const char *path)
{
    struct stat st;
    return stat(path, &st) ? 0 : remove(path) ? -1 : 0;
}

static void *read_whole(const char *path, int *size)
{
    *size = size_of(path);
    FILE *f = *size > 0 ? fopen(path, "rb") : 0;
    void *p = f ? malloc((size_t) *size) : 0;
    if (p && fread(p, 1, (size_t) *size, f) != (size_t) *size) { free(p); p = 0; }
    if (f) fclose(f);
    return p;
}

/* ---------------------------------------------------------------- the camera */

int fos_port_kind(void) { return MF_KIND; }
const char *fos_port_model() { return MF_MODEL; }
const char *fos_port_version() { return MF_VERSION_CORE; }
const char *fos_port_lens_name() { return MF_LENS; }
int  fos_port_lens_manual() { return 0; }
void fos_port_log(const char *msg) { web_log(msg); }
void fos_port_stat(const struct fos_stat *s) { (void) s; }
void fos_port_clock(char *buf, int size) { web_clock(buf, size, 0); }
int  fos_port_battery(int *exact)
{
    if (exact) *exact = 0;
    return 100;
}

/* how much of a frame the darkroom does at a time: as fast as it goes, a roll would be done before the page has
 * shown its darkroom (web.c). About a second a frame. */
static int dev_cap = 36;
EXPORT("web_dev_pace") void web_dev_pace(int cap) { dev_cap = cap; }
int  fos_port_dev_cap() { return dev_cap; }

/* the settings a new card starts with (mf_port.c) */
static int set[FS_COUNT] = {
    [FS_HUD] = 1, [FS_LEDS] = 1, [FS_FOCUS] = 1, [FS_WIND] = 1,
    [FS_PLAYLOCK] = 1, [FS_BOOTANIM] = 1, [FS_DEBUG] = 1,
    [FS_HUD_BATT] = 1, [FS_FADE] = 1, [FS_SHARP] = 1,
};
static int widest, fstop;               /* the lens's, and the aperture that Canon's dial has: places in fos_fstops */
static int lit_until;

int fos_port_get(int s)
{
    switch (s)
    {
        case FS_LENS_WIDE: case FS_SCR_STD: case FS_SCR_FLIP: case FS_EXPSIM: case FS_CANON_OFF: case FS_FLASH:
        case FS_CAM_LANG:
#if !MF_PLAY_CLOSED
        case FS_PLAYLOCK:
#endif
#if MF_PALETTE
        case FS_SHARP:
#endif
            return -1;
        case FS_CAF: return 0;
        case FS_FSTOP: return fstop;
    }
    return s >= 0 && s < FS_COUNT ? set[s] : 0;
}

void fos_port_set(int s, int v)
{
    if (s < 0 || s >= FS_COUNT || set[s] == v) return;
    set[s] = v;
    if (s == FS_SCR_SAT || s == FS_SCR_WARM || s == FS_SCR_BRIGHT) fos_port_palette();
}

/* ---------------------------------------------------------------- the roll */

static struct fos_roll roll;
static int file_no = 100;                       /* the card's last IMG_nnnn */
static int end_due;
#define FINISHED (roll.loaded && roll.shot >= roll.exposures)

void fos_port_roll(struct fos_roll *r)
{
    *r = roll;
    if (!r->exposures) r->exposures = 36;
}

static void log_append(const char *line)
{
    char path[64];
    snprintf(path, sizeof(path), CARD "ML/ROLLS/ROLL_%03d.TXT", roll.number);
    FILE *f = fopen(path, "ab");
    if (f) { fputs(line, f); fclose(f); }
}

static void rewind_roll(void)
{
    char line[96], when[20];
    if (!roll.loaded) return;
    web_clock(when, sizeof(when), 1);
    snprintf(line, sizeof(line), "\n# rewound %s:00 after %d of %d frames\n", when, roll.shot, roll.exposures);
    log_append(line);
    roll.loaded = roll.need_wind = 0;
    web_event(EV_REWOUND, 0, 0);
}

static void load_roll(int film, int exposures)
{
    int number = roll.number + 1;
    char head[240];
    rewind_roll();
    memset(&roll, 0, sizeof(roll));
    roll.loaded = 1;
    roll.number = number;
    roll.film = film;
    roll.exposures = exposures;
    web_clock(roll.loaded_at, sizeof(roll.loaded_at), 1);
    snprintf(head, sizeof(head), "# M-Film CHDK roll log\nroll = %03d\nfilm = %s\nexposures = %d\nloaded = %s:00\n"
             "# shots after 100CANON/IMG_%04d.CR2\n\n# in 100CANON\n", number, fos_films[film].key, exposures, roll.loaded_at, file_no);
    log_append(head);
    web_event(EV_LOADED, film, exposures);
}

void fos_port_action(int a, int x, int y)
{
    if (a == FA_LOAD) load_roll(x, fos_exposure_choices[clampi(y, 0, FOS_NEXP - 1)]);
    if (a == FA_REWIND) rewind_roll();
    if (a == FA_DIM) dim(x);
    if (a == FA_BUSY) web_event(EV_DEVELOPING, x, 0);
}

/* the file number the next frame gets, 0 if it would be none of the roll's */
EXPORT("web_shot_begin") int web_shot_begin(void) { return ui_running || !roll.loaded || FINISHED ? 0 : file_no + 1; }

/* the page has written IMG_nnnn.CR2: the roll's next frame */
EXPORT("web_shot_end") void web_shot_end(void)
{
    char when[20], f[8], line[112];
    file_no++;
    roll.shot++;
    web_clock(when, sizeof(when), 1);
    fos_format_fstop(f, sizeof(f), fstop);
    snprintf(line, sizeof(line), "%d  IMG_%04d.CR2  %s:00  f/%s\n", roll.shot, file_no, when, f);
    log_append(line);
    memmove(&roll.recent[1], &roll.recent[0], sizeof(roll.recent[0]) * (FOS_RECENT - 1));
    roll.recent[0].no = roll.shot;
    web_clock(roll.recent[0].time, sizeof(roll.recent[0].time), 0);
    fos_copy(roll.recent[0].fstop, sizeof(roll.recent[0].fstop), f, 5);
    if (roll.nrecent < FOS_RECENT) roll.nrecent++;
    roll.need_wind = !FINISHED && set[FS_WIND] == 1;
    lit_until = web_now() + 2500;
    web_event(EV_SHOT, roll.shot, roll.exposures);
    if (FINISHED)
    {
        end_due = web_now() + 1500;
        web_event(EV_FINISHED, 0, 0);
    }
}

/* the shutter button, half down: the camera's at once, as there */
EXPORT("web_half") void web_half(int down)
{
    half_press = down;
    if (down && ui_running) abort_req = 1;
}

EXPORT("web_open") void web_open(int open) { if (!ui_running) open_req = open; }
EXPORT("web_roll_shot")      int web_roll_shot(void) { return roll.shot; }
EXPORT("web_roll_exposures") int web_roll_exposures(void) { return roll.loaded ? roll.exposures : 0; }
EXPORT("web_roll_wind")      int web_roll_wind(void) { return roll.need_wind; }
EXPORT("web_roll_film")      const char *web_roll_film(void) { return roll.loaded ? fos_films[roll.film].key : ""; }

/* ---------------------------------------------------------------- the viewfinder (mf_core.c: hud_step) */

static struct fos_hud_palette hud_pal;

static void hud_palette(void)
{
    hud_pal.clear = IX_CLEAR;
    hud_pal.black = fos_ix(FC(RAMP_GRAY, 0));
    hud_pal.white = fos_ix(FC(RAMP_GRAY, 255));
    hud_pal.red = fos_ix(FC(RAMP_RED, 190));
    hud_pal.dark_red = fos_ix(FC(RAMP_RED, 80));
    for (int i = 0; i <= 100; i++) hud_pal.gray[i] = fos_ix(FC(RAMP_GRAY, i * 255 / 100));
}

static void hud_draw(int now)
{
    static int wobble;
    memset(shadow, IX_CLEAR, sizeof(shadow));
    if (now / 700 % 4 == 0) wobble = now / 2800 % 3 - 1;
    if (roll.loaded && set[FS_HUD])
    {
        struct fos_hud h;
        memset(&h, 0, sizeof(h));
        h.flash = now - lit_until < 0;
        h.lit = !set[FS_LEDS] || half_press || h.flash;
        h.need_wind = roll.need_wind;
        h.finished = FINISHED;
        h.blink = h.lit || h.need_wind || h.finished ? now / 400 % 2 : 0;
        h.fstop = fstop;
        h.widest = widest;
        if (h.lit) { h.meter = 1; h.want = clampi(fstop + wobble, 0, fos_nfstops - 1); }
        static const char *const speeds[] = { "1000", "500", "250", "125", "60" };
        snprintf(h.shutter, sizeof(h.shutter), "%s", speeds[clampi((fstop - widest) / 3, 0, 4)]);
        h.frame = roll.shot + 1;
        h.exposures = roll.exposures;
        h.focus_screen = set[FS_FOCUS];
        h.film = fos_films[roll.film].name;
        h.iso = fos_films[roll.film].box_iso;
        h.style = clampi(set[FS_HUD_STYLE], 0, FOS_HUD_STYLES - 1);
        h.batt = set[FS_HUD_BATT] ? fos_port_battery(&h.batt_exact) : -1;
        fos_hud_draw(shadow, FOS_W, &h, &hud_pal);
    }
    dirty(0, FOS_H);
}

/* a button while M-Film is closed (mf_core.c: kbd_process): all but these are Canon's */
static void closed_key(int k)
{
    enum { KEY_WIFI = 1, KEY_PRINT, KEY_ERASE, KEY_DISPLAY, KEY_AE_LOCK, KEY_PLAYBACK };
    if (k & FK_RELEASE) return;
    if (k == FK_HOME || (k == FK_INFO && MF_KEY_OPEN == MF_KEY_INFO)) open_req = FOS_OPEN_HOME;
    else if (k == FK_PLAY && fos_port_get(FS_PLAYLOCK) == 1) open_req = FOS_OPEN_PRINTS;
    else if (k == FK_SET && FINISHED) open_req = FOS_OPEN_END;
    else if (k == FK_SET && roll.need_wind)
    {
        roll.need_wind = 0;
        lit_until = web_now() + 1500;
        web_event(EV_WIND, 0, 0);
    }
    else if (k == FK_WHEEL_L || k == FK_WHEEL_R || k == FK_DIAL_L || k == FK_DIAL_R)
    {
        /* Canon's own dial, in Av: the aperture */
        fstop = clampi(fstop + (k == FK_WHEEL_R || k == FK_DIAL_R ? 1 : -1), widest, widest + 14);
        lit_until = web_now() + 2000;
    }
    else web_event(EV_CANON_KEY, k, 0);
}

static void open_ui(int open)
{
    static int booted;
    if (open == FOS_OPEN_HOME && !booted && set[FS_BOOTANIM]) open = FOS_OPEN_BOOT;     /* and then home */
    booted = 1;
    ui_running = 1;
    abort_req = 0;
    kq_head = kq_tail = tq_head = tq_tail = 0;
    web_mode(1);
#if MF_PALETTE                          /* black until it draws */
    memset(shadow, fos_ix(FC(RAMP_GRAY, 0)), sizeof(shadow));
    dirty(0, FOS_H);
#endif
    fos_ui_run(open);
    ui_running = 0;
    abort_req = 0;
    ntiles = 0;
    dimmed = 0;
    kq_head = kq_tail = tq_head = tq_tail = 0;
    fos_port_palette();
    web_mode(0);
}

static void start(void)
{
    int size;
    static const char *const dirs[] = { "ML", "ML/ROLLS", "ML/PRINTS", "ML/DARKROOM" };
    for (int i = 0; i < 4; i++)
    {
        char path[40];
        snprintf(path, sizeof(path), CARD "%s", dirs[i]);
        fos_port_mkdir(path);
    }
    const char *w = strstr(MF_LENS, "f/");
    int f100 = w ? (int) (atof(w + 2) * 100 + 0.5) : 280;
    while (widest < fos_nfstops - 1 && fos_fstops[widest] < f100) widest++;
    fstop = widest + 3;
    fos_ui_init();
    uint8_t *p = read_whole(CARD "ML/DATA/" FOS_FONT_FILE, &size);
    if (!p || !fos_fonts_load(p, size)) { web_log("no fonts"); abort(); }
    fos_port_palette();
    fos_ui_lang();
    p = read_whole(CARD "ML/DATA/" FOS_FILM_FILE, &size);
    if (!p || !fos_films_load(p, size)) web_log("the built-in films only");
    hud_palette();
}

EXPORT("web_main") void web_main(void)
{
    static int started;
    if (!started)
    {
        start();
        started = 1;
        open_req = FOS_OPEN_HOME;
    }
    for (;;)
    {
        int now = web_now(), k;
        if (end_due && now - end_due > 0 && !half_press)
        {
            end_due = 0;
            if (FINISHED) open_req = FOS_OPEN_END;
        }
        if (open_req >= 0)
        {
            int o = open_req;
            open_req = -1;
            end_due = 0;
            open_ui(o);
            continue;
        }
        while (open_req < 0 && (k = key_pop()) != FK_NONE) closed_key(k);
        hud_draw(now);
        fos_port_sleep(50);
    }
}
