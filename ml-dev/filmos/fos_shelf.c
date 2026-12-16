/* fos_shelf: the film shelf - the canisters on a dark stage, turning
 * towards you as they glide past - and loading a roll.
 *
 * The carousel position is a spring that chases the selected film, so
 * quick turns of the dial pile up into one smooth glide, and every
 * canister's place, size, light and turn follow from how far it is from
 * that position. The text below follows the same position: it slides out
 * with the film leaving the middle and in with the one arriving.
 *
 * The films stand on shelves by kind (colour, slide, B&W, cine): up and
 * down change shelf, and the canisters of the next one drop in. Above them
 * is the shelf of the films loaded last: the shelf opens on it, at the last
 * one, so the same film again is one press. Above that is the shelf of the
 * films starred with TRASH (at most FOS_NFAV, kept in the order starred): the
 * shelf opens there when the film in hand is one of them.
 *
 * PLAY shows the film's sample: one photo developed with every film when
 * the card was made (ML/SAMPLES), full screen on its own palette.
 */

#include "fos_ui.h"
#include "fos_dev.h"
#include <string.h>

static const char *zh_desc(const struct fos_film *f) { static const struct { const char *key, *desc; } names[]={{"cinestill400t","电影色调 暗部偏冷"},{"portra160","细颗粒 自然肤色"},{"portra800","弱光人像 暖调颗粒"},{"portra160nc","自然色彩 低反差"},{"portra160vc","色彩鲜活的人像卷"},{"portra400nc","肤色中性 色彩淡雅"},{"portra400vc","色彩浓郁 肤色自然"},{"portra400uc","鲜明浓烈的日常色彩"},{"elite200","明亮的日常色彩"},{"elite400","日常高感光度彩卷"},{"pro160c","清透冷调 色彩鲜明"},{"pro400h","淡彩通透 四层感色"},{"pro800z","夜景人像 色彩柔和"},{"reala100","自然色彩 细颗粒"},{"superia100","清透日光色彩"},{"superia200","富士绿 适合日常"},{"superia800","适合室内的富士色彩"},{"superia1600","夜景随拍 颗粒鲜明"},{"xtra800","高速通用卷 暗部偏冷"},{"vista200","暖红色调 假日氛围"},{"ultra100","饱和鲜明的爱克发色彩"},{"redscale100","反装拍摄 红橙色调"},{"velvia100","色彩浓郁 比50更柔和"},{"provia100f","中性反转片 色彩均衡"},{"provia400f","高速反转片 色彩干净"},{"provia400x","高速反转片 颗粒更细"},{"astia100f","柔和反转片 适合人像"},{"sensia100","明亮的日常反转片"},{"kodachrome25","细腻颗粒 深红色调"},{"kodachrome64","七十年代杂志色彩"},{"kodachrome200","高速柯达克罗姆 暖调颗粒"},{"e100gx","温暖柔和的反转片"},{"e100vs","高饱和度反转片"},{"elitechrome200","日常柯达反转片"},{"elitechrome400","高速柯达反转片 颗粒明显"},{"extracolor100","高饱和度柯达反转片"},{"precisa100","清冷锐利的爱克发反转片"},{"elite100xpro","反转负冲 强烈反差"},{"superia200xpro","交叉冲洗 高光偏黄"},{"xproslide200","交叉冲洗 蓝黄色调"},{"tmax100","极细颗粒 层次平滑"},{"tmax400","锐利的现代黑白"},{"tmax3200","适合迫冲 夜景颗粒明显"},{"bw400cn","染料黑白 颗粒柔和"},{"hie","模拟红外 树叶泛白"},{"delta100","细腻锐利的现代黑白"},{"delta400","400感光度 颗粒柔和"},{"delta3200","暗光迫冲"},{"fp4","经典中速黑白"},{"panf50","低速 超细颗粒"},{"hps800","经典高速伊尔福"},{"xp2","彩冲黑白 层次柔和"},{"acros100","细颗粒 黑色深沉"},{"neopan1600","高速高反差黑白"},{"apx25","爱克发低速黑白 颗粒极细"},{"apx100","经典爱克发黑白"},{"retro80s","扩展感红 天空深沉"},{"retro100","柔和黑白层次"},{"ortho25","正色黑白 红色变暗"},{"ir400","模拟红外 树叶明亮"},{"portra800p1","按1600拍摄 迫冲一档"},{"portra800p2","按3200拍摄 迫冲两档"},{"ultramax400","柯达暖调日常卷 色彩明亮"},{"c200","富士日光卷 轻快明亮"},{"xtra400","富士通用卷 绿色偏冷"},{"e100","清透现代反转片 色彩中性"},{"vision50d","日光电影卷 颗粒极细"},{"vision200t","灯光电影卷 夜景偏蓝"},{"vision250d","日光电影卷 色彩柔和"},{"vision500t","夜景电影卷 蓝色灯光调"},{"verita200d","柯达日光电影卷"}}; for (unsigned i=0;i<sizeof(names)/sizeof(names[0]);i++) if (!strcmp(f->key,names[i].key)) return names[i].desc; return f->desc; }
#define FLOOR_Y     262
#define DOTS_Y      290
#define BRAND_Y     320
#define NAME_Y      366
#define DESC_Y      392
#define CHIPS_Y     406

#define TABS_Y      56
#define MAX_CANS    10      /* labels painted at a time: the shelf's middle and a few around */
#define MAX_LIST    96      /* films on a shelf */

/* everything that moves on the shelf is between these rows, except while a shelf is dropping in:
 * that draws the canisters DROP_REACH rows above where they settle, which is above the status bar,
 * so the rows that have to be repaired reach higher then (see shelf_band_y0, #183) */
#define MOVING_Y0   (STATUS_H - 8)
#define MOVING_Y1   HINTS_Y
#define DROP_REACH  90      /* the drop offset in draw_canisters, at its highest */

static struct { int film; struct fos_can *c; unsigned used; } cans[MAX_CANS];
static unsigned can_clock;
static uint8_t *info_mask;         /* the name block for fading, see info_build() */
static int info_film = -1, info_x0, info_x1;
static int16_t info_row0[128], info_row1[128];     /* inked span of each row */

static struct spring pos;           /* carousel, in places on the shelf */
static int target;                  /* the selected film's place on the shelf */
#define G_RECENT    FOS_NGROUPS     /* the shelf of the films loaded last */
#define G_FAV       (FOS_NGROUPS + 1)   /* the shelf of the starred films */
#define NSHELVES    (FOS_NGROUPS + 2)
static const int8_t shelf_order[NSHELVES] = { G_FAV, G_RECENT, FOS_GROUP_COLOUR, FOS_GROUP_SLIDE, FOS_GROUP_BW, FOS_GROUP_CINE };
static int group;                   /* the shelf: FOS_GROUP_*, G_RECENT or G_FAV */
static int favs[FOS_NFAV], nfavs;   /* the starred films, as the shelf last read them */
static int list[MAX_LIST], nlist;   /* its films */
static int group_at[NSHELVES];      /* the place last chosen on each shelf */
static struct spring drop;          /* a new shelf's canisters dropping in, 1 -> 0 */
static int drop_dir;
static int exp_sel;
static struct spring exp_roll;      /* the exposures chip rolls to the new number */
static int exp_prev;
static int nudge;                   /* bump at either end */

/* rewind-and-load question */
static int asking;
static struct spring sheet;

/* loading a roll */
static int loading, load_t;

static int sheet_drawn;             /* the last frame had the sheet on it */

static char baked_clock[16];
static void bake();
#ifdef CONFIG_6D2
static int shelf_pending;
#endif

/* the sample, full screen; changing what is shown goes through black, as
 * the prints do (fos_dark.c) */
enum { SM_OFF, SM_WAIT, SM_IN, SM_SHOW, SM_OUT };
enum { SM_NEXT_LOAD, SM_NEXT_BACK, SM_NEXT_ROLL };
static int sm_state, sm_t, sm_next;
static int sm_black;                /* the black before the picture is on screen */
static int has_samples;             /* the card has them (made for this camera) */

/* the top row the shelf has to repair: the status bar's, unless a shelf is dropping in, when a
 * canister is drawn above it and leaving those rows out freezes its top on screen (#183) */
static int shelf_band_y0()
{
    if (drop.x <= 0.002f) return MOVING_Y0;
    int top = MOVING_Y0 - DROP_REACH;
    return top < 0 ? 0 : top;
}
static struct fos_print sm_print;
static int sm_have;                 /* sm_print holds the film's sample */
static int sm_info = 1;             /* the film's details along the bottom */
static int sm_dirty;
#define SM_FADE_MS  180
#define SM_INFO_H   44

static void sample_path(char *buf, int size, int film)
{
    snprintf(buf, size, "%sML/SAMPLES/F%03d.BMP", fos_port_card(), film);
}

/* ---------------------------------------------------------------- canisters */

/* a film's canister: kept painted for the last few asked for */
struct fos_can *ui_can(int film)
{
    if (film < 0 || film >= fos_nfilms) return 0;
    int slot = 0;
    for (int i = 0; i < MAX_CANS; i++)
    {
        if (cans[i].c && cans[i].film == film)
        {
            cans[i].used = ++can_clock;
            return cans[i].c;
        }
        if (!cans[i].c || (cans[slot].c && cans[i].used < cans[slot].used)) slot = i;
    }
    fos_can_free(cans[slot].c);
    cans[slot].c = fos_can_new(film, fos_exposure_choices[exp_sel]);
    cans[slot].film = film;
    cans[slot].used = ++can_clock;
    return cans[slot].c;
}

void ui_cans_free()
{
    fos_port_free(info_mask);
    info_mask = 0;
    info_film = -1;
    for (int i = 0; i < MAX_CANS; i++)
    {
        fos_can_free(cans[i].c);
        cans[i].c = 0;
    }
}

void ui_cans_exposures(int exposures)
{
    for (int i = 0; i < MAX_CANS; i++)
        if (cans[i].c) fos_can_set_exposures(cans[i].c, exposures);
}

/* ---------------------------------------------------------------- favourites */

/* the starred films, in the order starred, into out (FOS_NFAV of them at most); a film the card's set
 * of films doesn't have, and the same film twice, are left out */
int fos_fav_list(int *out)
{
    unsigned w[2] = { (unsigned) fos_port_get(FS_FAV), (unsigned) fos_port_get(FS_FAV2) };
    int n = 0;
    for (int k = 0; k < 8 && n < FOS_NFAV; k++)
    {
        int i = (int) (w[k >> 2] >> (8 * (k & 3)) & 0xFF) - 1, seen = 0;
        for (int j = 0; j < n; j++) seen |= out[j] == i;
        if (i < 0 || i >= fos_nfilms || seen) continue;
        out[n++] = i;
    }
    return n;
}

static void fav_put(const int *f, int n)
{
    unsigned w[2] = { 0, 0 };
    for (int k = 0; k < n && k < FOS_NFAV; k++)
        w[k >> 2] |= (unsigned) (f[k] + 1) << (8 * (k & 3));
    fos_port_set(FS_FAV, (int) w[0]);
    fos_port_set(FS_FAV2, (int) w[1]);
}

/* the film starred, or its star taken off: 1 starred, 0 unstarred, -1 not starred, as FOS_NFAV are */
int fos_fav_toggle(int film)
{
    int f[FOS_NFAV], n = fos_fav_list(f);
    for (int k = 0; k < n; k++)
        if (f[k] == film)
        {
            for (; k < n - 1; k++) f[k] = f[k + 1];
            fav_put(f, n - 1);
            return 0;
        }
    if (n >= FOS_NFAV) return -1;
    f[n++] = film;
    fav_put(f, n);
    return 1;
}

static int is_fav(int film)
{
    for (int k = 0; k < nfavs; k++)
        if (favs[k] == film) return 1;
    return 0;
}

/* the shelf's list, and where the film stands on it, or -1 when the film is not on this shelf at
 * all.  The films loaded last need not hold the one in the camera, and the shelf opened on the first
 * of them instead, marking a stock the reader never chose and loading that one on SET */
static int shelf_list(int g, int film)
{
    int at = -1;
    group = g;
    nlist = 0;
    if (g == G_FAV)
    {
        for (int k = 0; k < nfavs; k++)
        {
            if (favs[k] == film) at = nlist;
            list[nlist++] = favs[k];
        }
        return at;
    }
    if (g == G_RECENT)
    {
        unsigned r = (unsigned) fos_port_get(FS_RECENT);
        for (int k = 0; k < FOS_NRECENT; k++, r >>= 8)
        {
            int i = (int) (r & 0xFF) - 1, seen = 0;
            for (int j = 0; j < nlist; j++) seen |= list[j] == i;
            if (i < 0 || i >= fos_nfilms || seen) continue;
            if (i == film) at = nlist;
            list[nlist++] = i;
        }
        return at;
    }
    for (int i = 0; i < fos_nfilms && nlist < MAX_LIST; i++)
        if (fos_films[i].group == g)
        {
            if (i == film) at = nlist;
            list[nlist++] = i;
        }
    return at;
}

/* the labels the shelf will show first, painted now rather than mid-glide */
static void paint_around(int at)
{
#ifdef CONFIG_6D2
    for (int d = 0; d <= 1; d++)
#else
    for (int d = 0; d <= 3; d++)
#endif
    {
        if (at + d < nlist) ui_can(list[at + d]);
        if (d && at - d >= 0) ui_can(list[at - d]);
    }
}

/* ---------------------------------------------------------------- the stage */

static float absf(float v) { return v < 0 ? -v : v; }

#ifndef ABS
#define ABS(v) ((v) < 0 ? -(v) : (v))
#endif

/* the stage's light at (x, y), 12-bit */
static int stage_lv(int x, int y)
{
    int dx = x - 360;
    int lv;
    if (y < FLOOR_Y - 6)
    {
        /* backdrop: a soft spotlight behind the middle canister */
        int dy = (y - 150) * 3 / 2;
        int d2 = (dx * dx + dy * dy) >> 4;
        int spot = d2 < 9000 ? (9000 - d2) * (9000 - d2) / 9000 * LV12(20) / 9000 : 0;
        lv = LV12(10) + spot + (FLOOR_Y - y) * LV12(3) / FLOOR_Y;
    }
    else
    {
        /* floor: a lit ellipse under the canister fading into the dark */
        int dy = (y - (FLOOR_Y + 4)) * 5;
        int d2 = (dx * dx + dy * dy) >> 4;
        int pool = d2 < 7000 ? (7000 - d2) * LV12(13) / 7000 : 0;
        int fall = fos_clamp((y - FLOOR_Y) * LV12(6) / 60, 0, LV12(6));
        lv = LV12(13) + pool - fall;
        if (y > FLOOR_Y + 40) lv = lv * (FOS_H - y) / (FOS_H - FLOOR_Y - 40);
        lv = fos_clamp(lv, LV12(4), LV_MAX);
    }
    /* the seam between backdrop and floor, very soft */
    if (y >= FLOOR_Y - 6 && y < FLOOR_Y + 2)
        lv = lv * (256 - (4 - ABS(y - (FLOOR_Y - 2))) * 10) / 256;
    return lv;
}

/* the stage: a backdrop lit from above, a floor, a pool of light in the
 * middle. The light changes slowly, so it is worked out every 8 px and
 * stepped in between; rows y0..y1-1 only */
static void stage_bg(int y0, int y1)
{
    const int mul = fos_ramp_mul[RAMP_GRAY];
    const int base = fos_ramp_base[RAMP_GRAY], last = fos_ramp_last[RAMP_GRAY];
    for (int y = y0; y < y1; y++)
    {
        uint8_t *row = &ui_bg[y * FOS_W];
        const uint8_t *bay = fos_bayer[y & 3];
        int p1 = stage_lv(0, y) * mul;
        for (int x = 0; x < FOS_W; x += 8)
        {
            int p0 = p1;
            p1 = stage_lv(x + 8, y) * mul;
            int p = p0, dp = (p1 - p0) >> 3;
            for (int i = 0; i < 8; i++, p += dp)
            {
                int q = ((p >> 16) + bay[i & 3]) >> 4;
                row[x + i] = base + (q > last ? last : q);
            }
        }
    }
}

/* where film i stands for carousel offset d (films from the middle) */
static void pose_of(float d, struct fos_can_pose *p, float lift, float spread)
{
    float ad = absf(d);
    float n = clampf(ad, 0, 1), f = clampf(ad - 1, 0, 1.8f);
    float sx = d < 0 ? -1 : 1;
    float x = 360 + sx * (n * 192 + f * 122) * spread;
    float scale = 1.0f - n * 0.27f - f * 0.17f;
    float light = 1.0f - n * 0.42f - f * 0.30f;
    float rot = d * 0.085f;                         /* turns: faces the middle */
    p->cx8 = (int) (x * 256);
    p->floor_y = (int) (FLOOR_Y - n * 12 - f * 8 - lift);
    p->scale = (int) (scale * 256);
    p->rot = (int) (rot * 65536);
    p->light = (int) (clampf(light, 0, 1) * 256);
    p->leader = 256;
    p->fast = absf(pos.v) > 1.2f;      /* films a second: too quick to see the fine print */
    /* the middle one is mirrored in the floor, fading as it leaves */
    p->reflect = (int) (64 * clampf(1.25f - absf(d), 0, 1));
}

/* a soft contact shadow under a canister */
static void contact_shadow(int cx, int y, int rx, int ry, int strength)
{
    if (rx <= 0 || ry <= 0) return;
    int x0 = fos_clamp(cx - rx, cv->cx0, cv->cx1), x1 = fos_clamp(cx + rx, cv->cx0, cv->cx1);
    int y0 = fos_clamp(y - ry, cv->cy0, cv->cy1), y1 = fos_clamp(y + ry, cv->cy0, cv->cy1);
    int sx = 65536 / rx, sy = 65536 / ry;       /* 1/256 of the radius per px */
    for (int j = y0; j < y1; j++)
    {
        int dy = ((j - y) * sy) >> 8;
        if (dy * dy >= 65536) continue;
        /* only the part of the row inside the ellipse */
        int half = (fos_isqrt(65536 - dy * dy) * rx >> 8) + 1;
        int xa = fos_clamp(cx - half, x0, x1), xb = fos_clamp(cx + half + 1, xa, x1);
        int dx8 = (xa - cx) * sx;
        uint8_t *p = &cv->px[j * cv->pitch + xa];
        for (int i = xa; i < xb; i++, p++, dx8 += sx)
        {
            int dx = dx8 >> 8;
            int d2 = (dx * dx + dy * dy) >> 8;
            if (d2 >= 256) continue;
            int k = 256 - ((strength * (((256 - d2) * (256 - d2)) >> 8)) >> 8);
            *p = fos_darken(*p, k, i, j);
        }
    }
}

/* ---------------------------------------------------------------- screen */

void shelf_enter(int arg)
{
#ifdef CONFIG_6D2
    shelf_pending=0;
#endif
    exp_sel = fos_clamp(fos_port_get(FS_EXP), 0, FOS_NEXP - 1);
    exp_prev = exp_sel;
    exp_roll.x = 1; exp_roll.v = 0;
    /* the camera's roll, read now: the copy taken when the film OS opened goes stale as soon as a roll
     * is loaded or rewound anywhere else, and a stale one opens the shelf on the film before the one
     * in the camera, which reads as the previous stock being the selection (the tester's report) */
    fos_port_roll(&ui_roll);
    int film = ui_roll.loaded && ui_roll.shot < ui_roll.exposures ? ui_roll.film : fos_port_get(FS_FILM);
    film = fos_clamp(film, 0, fos_nfilms - 1);
    /* the starred films, if the film is one; else the films loaded last, if any have been; else the
     * film's own shelf */
    nfavs = fos_fav_list(favs);
    target = shelf_list(G_FAV, film);
    if (target < 0) target = shelf_list(G_RECENT, film);
    if (target < 0) target = shelf_list(fos_films[film].group, film);  /* not among those loaded last */
    if (target < 0) target = 0;                                        /* nor on its own shelf: the first */
    for (int g = 0; g < NSHELVES; g++) group_at[g] = 0;
    group_at[group] = target;
    drop.x = 0; drop.v = 0;
    pos.x = target; pos.v = 0;
    /* arriving from elsewhere: the shelf glides in from one film over */
    if (arg == 0) pos.x = target - 0.6f;
    nudge = 0;
    asking = 0;
    sheet.x = 0; sheet.v = 0;
    loading = 0;
    sheet_drawn = 0;
    sm_state = SM_OFF;
    sm_have = 0;
    char path[64];
    sample_path(path, sizeof(path), 0);
    void *f = fos_port_open(path, 0);
    has_samples = f != 0;
    if (f) fos_port_close(f);
    paint_around(target);
    ui_cans_exposures(fos_exposure_choices[exp_sel]);
    bake();
}

void shelf_leave()
{
    if (sm_have) fos_print_free(&sm_print);
    sm_have = 0;
    if (sm_state != SM_OFF) fos_port_palette();
    sm_state = SM_OFF;
}

static int roll_in_progress()
{
    return ui_roll.loaded && ui_roll.shot < ui_roll.exposures;
}

static void start_loading()
{
    loading = 1;
    load_t = 0;
    asking = 0;
    bake();
    fos_port_set(FS_FILM, list[target]);
    fos_port_set(FS_EXP, exp_sel);
    /* to the front of the films loaded last */
    unsigned old = (unsigned) fos_port_get(FS_RECENT), now = (unsigned) list[target] + 1;
    for (int k = 0, n = 1; k < FOS_NRECENT && n < FOS_NRECENT; k++, old >>= 8)
        if ((old & 0xFF) && (old & 0xFF) != (unsigned) list[target] + 1)
            now |= (old & 0xFF) << (8 * n++);
    fos_port_set(FS_RECENT, (int) now);
    fos_port_action(FA_LOAD, list[target], exp_sel);
    fos_port_roll(&ui_roll);
}

/* what the next frame changes: the whole screen while the sheet or the
 * loading animation is up, else the band between status bar and hints */
static void shelf_damage()
{
    if (loading || asking || sheet.x > 0 || sheet_drawn || sm_state != SM_OFF) ui_damage_all();
    else ui_damage(shelf_band_y0(), MOVING_Y1);
}

/* ---------------------------------------------------------------- the sample */

static void sm_load()
{
    char path[64];
    if (sm_have) fos_print_free(&sm_print);
    sm_have = 0;
    sample_path(path, sizeof(path), list[target]);
    sm_have = fos_print_load(path, &sm_print);
    /* made with another set of films: not this one's */
    if (sm_have && sm_print.film != list[target]) { fos_print_free(&sm_print); sm_have = 0; }
    if (!sm_have)
    {
        char msg[96];
        snprintf(msg, sizeof(msg), "shelf: no sample in %s", path);
        fos_port_log(msg);
    }
    sm_dirty = 1;
}

static void sm_palette(int k)
{
    static const uint8_t black[1][3] = { { 0, 0, 0 } };
    if (sm_have) fos_port_photo((const uint8_t (*)[3]) sm_print.pal, FOS_PRINT_COLOURS, k);
    else fos_port_photo(black, 1, k);
}

static void sm_go(int next)
{
    if (sm_state == SM_OUT) return;
    sm_next = next;
    sm_state = SM_OUT;
    sm_t = 0;
}

static void sample_key(int k)
{
    if (sm_state != SM_SHOW) return;
    switch (k)
    {
        case FK_LEFT: case FK_WHEEL_L: case FK_RIGHT: case FK_WHEEL_R:
        {
            /* the next film on this shelf; the shelf follows */
            int to = target + (k == FK_LEFT || k == FK_WHEEL_L ? -1 : 1);
            if (to < 0 || to >= nlist) break;
            target = to;
            group_at[group] = target;
            sm_go(SM_NEXT_LOAD);
            break;
        }
        case FK_INFO:
            sm_info = !sm_info;
            sm_dirty = 1;
            break;
        case FK_SET:
            sm_go(SM_NEXT_ROLL);
            break;
        case FK_MENU: case FK_PLAY: case FK_HOME:
            sm_go(SM_NEXT_BACK);
            break;
    }
}

static int sample_update(int dt)
{
    sm_t += dt;
    switch (sm_state)
    {
        case SM_WAIT:
#ifdef CONFIG_6D2
            sm_load();
            sm_palette(256);
            sm_state = SM_SHOW;
            sm_t = 0;
            ui_damage_all();
            return 1;
#else
            /* once the screen is black in the film OS's colours, the picture */
            if (!sm_black) return 1;
            sm_load();
            sm_palette(0);
            sm_state = SM_IN;
            sm_t = 0;
            return 1;
#endif
        case SM_IN:
            sm_palette(fos_clamp(sm_t * 256 / SM_FADE_MS, 0, 256));
            if (sm_t >= SM_FADE_MS) sm_state = SM_SHOW;
            return 1;
        case SM_OUT:
#ifdef CONFIG_6D2
            /* 连拨看样片时保留上一张，等下张像素和调色板都准备好再一起提交。 */
            if (sm_next == SM_NEXT_LOAD)
            {
                sm_load();
                sm_palette(256);
                sm_state = SM_SHOW;
                sm_t = 0;
                return 1;
            }
#else
            sm_palette(fos_clamp(256 - sm_t * 256 / SM_FADE_MS, 0, 256));
            if (sm_t < SM_FADE_MS) return 1;
            if (sm_next == SM_NEXT_LOAD)
            {
                sm_load();
                sm_state = SM_IN;
                sm_t = 0;
                return 1;
            }
#endif
            sm_state = SM_OFF;
            if (sm_have) fos_print_free(&sm_print);
            sm_have = 0;
#ifndef CONFIG_6D2
            memset(cv->px, fos_ix(FC(RAMP_GRAY, 0)), FOS_W * FOS_H);
            fos_port_present(cv->px, FOS_W, 0, FOS_H);
#endif
            fos_port_palette();
            pos.x = target; pos.v = 0;
            paint_around(target);
            ui_clobbered = 1;
            if (sm_next == SM_NEXT_ROLL)
            {
                if (roll_in_progress()) asking = 1;
                else start_loading();
            }
            shelf_damage();
            return 1;
    }
    return 0;
}

static void sample_draw()
{
    if (sm_state == SM_WAIT)
    {
        memset(cv->px, fos_ix(FC(RAMP_GRAY, 0)), FOS_W * FOS_H);
        ui_clobbered = 0;
        ui_damage_all();
        sm_black = 1;
        return;
    }
    if (sm_state == SM_OUT) return;         /* what is fading out stays as it was */
    if (!sm_dirty && !ui_clobbered) return;
    sm_dirty = 0;
    ui_clobbered = 0;
    const struct fos_film *f = &fos_films[list[target]];
    if (sm_have) memcpy(cv->px, sm_print.px, FOS_W * FOS_H);
    else
    {
        memset(cv->px, PX_BLACK, FOS_W * FOS_H);
        ui_photo_text(&fos_font_md, 360, 244, "此卷暂无样片", 0, 1);
    }
    if (sm_info)
    {
        char b[96];
        int y = FOS_H - SM_INFO_H;
        memset(&cv->px[y * cv->pitch], PX_PANEL, FOS_W * SM_INFO_H);
        memset(&cv->px[y * cv->pitch], PX_LINE, FOS_W);
        int x = 20 + ui_photo_text(&fos_font_xs, 20, y + 28, "样片", 1, 0);
        snprintf(b, sizeof(b), "%s %s " T_DOT " ISO %d " T_DOT " %s", f->brand, f->name, f->box_iso, f->process);
        ui_photo_text(&fos_font_sm, x + 14, y + 28, b, 0, 0);
        ui_photo_text(&fos_font_xs, FOS_W - 20, y + 28, "SET 装卷   PLAY 返回", 0, 2);
    }
    ui_damage_all();
}

/* ---------------------------------------------------------------- keys */

/* TRASH: the film in the middle starred, or its star taken off. Unstarred on the starred shelf, it
 * leaves it, and the next one comes to the middle; the last one gone, the shelf is the film's own */
static void star_key()
{
    int film = list[target], r = fos_fav_toggle(film);
    char b[80];
    nfavs = fos_fav_list(favs);
    if (r < 0)
        snprintf(b, sizeof(b), "收藏已满(%d) 请先取消一个", FOS_NFAV);
    else if (r)
        snprintf(b, sizeof(b), "已收藏%s (%d/%d)", fos_films[film].name, nfavs, FOS_NFAV);
    else
        snprintf(b, sizeof(b), "已取消收藏%s", fos_films[film].name);
    ui_toast(b);
    if (r < 0) return;
    if (group == G_FAV)
    {
        shelf_list(G_FAV, -1);
        if (nlist)
            target = fos_clamp(target, 0, nlist - 1);
        else
        {
            target = shelf_list(fos_films[film].group, film);
            if (target < 0) target = 0;
            drop.x = 1; drop.v = 0;
            drop_dir = 1;
        }
        group_at[group] = target;
        paint_around(target);
    }
    /* the starred shelf's tab comes or goes, and the badge on the canister */
    bake();
    ui_clobbered = 1;
}

void shelf_key(int k)
{
    if (loading) return;
    /* the top dial: the shelves while browsing, the wheel in the sample and the question */
    if ((sm_state != SM_OFF || asking) && (k == FK_DIAL_L || k == FK_DIAL_R))
        k = k == FK_DIAL_L ? FK_WHEEL_L : FK_WHEEL_R;
    if (sm_state != SM_OFF)
    {
        sample_key(k);
        shelf_damage();
        return;
    }
    if (asking)
    {
        if (k == FK_SET) start_loading();
        else if (k == FK_MENU || k == FK_LEFT || k == FK_RIGHT || k == FK_WHEEL_L || k == FK_WHEEL_R)
            asking = 0;
        shelf_damage();
        return;
    }
    switch (k)
    {
        case FK_LEFT: case FK_WHEEL_L:
            if (target > 0) target--; else nudge = -1;
            break;
        case FK_RIGHT: case FK_WHEEL_R:
            if (target < nlist - 1) target++; else nudge = 1;
            break;
        case FK_UP: case FK_DOWN: case FK_DIAL_L: case FK_DIAL_R:
        {
            /* the next shelf (skipping empty ones), at the film last chosen there */
            int dir = k == FK_DOWN || k == FK_DIAL_R ? 1 : -1, from = group, g = group, at = 0;
            group_at[group] = target;
            while (shelf_order[at] != group) at++;
            do
            {
                at = (at + dir + NSHELVES) % NSHELVES;
                g = shelf_order[at];
                shelf_list(g, -1);
            }
            while (!nlist && g != from);
            target = fos_clamp(group_at[g], 0, nlist - 1);
            pos.x = target; pos.v = 0;
            drop.x = 1; drop.v = 0;
            drop_dir = dir;
#ifdef CONFIG_6D2
            /* 同一批连续拨轮都计入选择，只画最终这一组的背景和胶卷。 */
            shelf_pending=1;
#else
            paint_around(target);
            bake();
#endif
            ui_clobbered = 1;
            break;
        }
        case FK_INFO:
            exp_prev = exp_sel;
            exp_sel = (exp_sel + (k == FK_UP ? FOS_NEXP - 1 : 1)) % FOS_NEXP;
            exp_roll.x = 0; exp_roll.v = 0;
            ui_cans_exposures(fos_exposure_choices[exp_sel]);
            break;
        case FK_SET:
            if (roll_in_progress()) asking = 1;
            else start_loading();
            break;
        case FK_MENU:
            if (ui_from() == SCR_HOME) ui_go(SCR_HOME, HOME_FILM, GO_POP);
            else ui_leave();
            break;
        case FK_PLAY:
            if (has_samples)
            {
                /* the canisters settle where they are going first */
                pos.x = target; pos.v = 0;
                sm_state = SM_WAIT;
                sm_t = 0;
                sm_black = 0;
                break;
            }
            ui_go(SCR_HOME, 0, GO_POP);
            break;
        case FK_HOME:
            star_key();
            break;
    }
    shelf_damage();
}

int shelf_update(int dt)
{
#ifdef CONFIG_6D2
    if (shelf_pending)
    {
        shelf_pending=0;
        if (sm_state==SM_OFF) paint_around(target);
        bake();
    }
#endif
    if (sm_state != SM_OFF) return sample_update(dt);
    int moving = 0;
    char clock[16];
    fos_port_clock(clock, sizeof(clock));
    if (strcmp(clock, baked_clock))
    {
        /* a new minute: only the status bar changes */
        stage_bg(0, STATUS_H);
        ui_to_bg(1);
        ui_status_bar("胶卷");
        ui_to_bg(0);
        memcpy(baked_clock, clock, sizeof(baked_clock));
        ui_damage(0, STATUS_H);
        ui_clobbered = 1;
    }
    float goal = target + (nudge ? nudge * 0.18f : 0);
#ifdef CONFIG_6D2
    /* 尾段低于一像素时仍要交付一次精确的停靠帧。 */
    int glide = pos.x != goal || pos.v != 0;
    spring_step(&pos, goal, dt, 3.15f, 0.90f);
    if (absf(pos.x-goal)<0.004f && absf(pos.v)<0.22f) { pos.x=goal; pos.v=0; }
    moving |= glide;
#else
    moving |= spring_step(&pos, goal, dt, 2.1f, 0.86f);
#endif
    if (nudge && absf(pos.x - goal) < 0.05f) nudge = 0;
    moving |= spring_step(&exp_roll, 1, dt, 3.2f, 0.9f);
    moving |= spring_step(&sheet, asking ? 1 : 0, dt, 3.0f, 0.95f);
#ifdef CONFIG_6D2
    int falling = drop.x != 0 || drop.v != 0;
    spring_step(&drop, 0, dt, 3.5f, 0.91f);
    moving |= falling;
#else
    moving |= spring_step(&drop, 0, dt, 2.6f, 0.9f);
#endif
    if (loading)
    {
        load_t += dt;
        moving = 1;
        if (load_t > 1900) ui_leave();
    }
    if (moving)
        shelf_damage();
    return moving;
}

/* ---------------------------------------------------------------- drawing */

/* a five-pointed star, point up, centred on (cx8, cy8), its points r8 out (1/256 px): the pentagon
 * inside and a triangle for each point, each of them convex */
static void draw_star(int cx8, int cy8, int r8, fcol c, int alpha)
{
    int ox[5], oy[5], ix[5], iy[5], ri = r8 * 2 / 5;
    for (int k = 0; k < 5; k++)
    {
        int ao = 49152 + k * 13107, ai = ao + 6554;     /* 0..65535 a turn; 49152 is straight up */
        ox[k] = cx8 + (fos_cos(ao) * r8 >> 12); oy[k] = cy8 + (fos_sin(ao) * r8 >> 12);
        ix[k] = cx8 + (fos_cos(ai) * ri >> 12); iy[k] = cy8 + (fos_sin(ai) * ri >> 12);
    }
    int pent[10];
    for (int k = 0; k < 5; k++) { pent[2 * k] = ix[k]; pent[2 * k + 1] = iy[k]; }
    fos_convex(cv, pent, 5, c, alpha);
    for (int k = 0; k < 5; k++)
    {
        int j = (k + 4) % 5;
        int tri[6] = { ix[j], iy[j], ox[k], oy[k], ix[k], iy[k] };
        fos_convex(cv, tri, 3, c, alpha);
    }
}

static void draw_canisters(float lift_mid, float spread, float fade_sides, int leader_mid)
{
    int t0 = fos_port_ms();
    struct { int i; float d; } order[8];
    int n = 0;
    for (int i = 0; i < nlist && n < 8; i++)
    {
        float d = i - pos.x;
        if (absf(d) > 2.7f) continue;
        order[n].i = i; order[n].d = d; n++;
    }
    /* far ones first */
    for (int a = 0; a < n; a++)
        for (int b = a + 1; b < n; b++)
            if (absf(order[b].d) > absf(order[a].d))
            {
                int ti = order[a].i; float td = order[a].d;
                order[a] = order[b];
                order[b].i = ti; order[b].d = td;
            }

    for (int k = 0; k < n; k++)
    {
        int i = list[order[k].i];
        float d = order[k].d;
        struct fos_can_pose p;
        int mid = absf(d) < 0.5f;
        pose_of(d, &p, mid ? lift_mid : 0, spread);
        if (!mid) p.light = (int) (p.light * (1 - fade_sides));
        if (drop.x > 0.002f)
        {
            /* a new shelf: its canisters drop in from above (or rise from below), the far ones a little later */
            float t = clampf(drop.x * (1 + absf(d) * 0.25f), 0, 1);
#ifdef CONFIG_6D2
            /* 分类换卷时保留主体亮度和位置，只做轻微滑入。 */
            t *= 0.16f;
#endif
            p.floor_y -= (int) (t * DROP_REACH * drop_dir);
            p.light = (int) (p.light * (1 - t));
            p.reflect = (int) (p.reflect * (1 - t));
        }
        if (mid && leader_mid) p.leader = leader_mid;
        if (p.light <= 4) continue;
#ifdef CONFIG_6D2
        if (absf(pos.v)>0.4f || drop.x>0.01f)
        {
            p.fast=1;
            p.reflect=0;
        }
#endif
        struct fos_can *c = ui_can(i);
        int w = fos_can_width(p.scale);
        contact_shadow(p.cx8 >> 8, p.floor_y, w * 6 / 10, 7 * p.scale / 256 + 2, 150 * p.light / 256);
        fos_can_draw(cv, c, &p);

        /* the film that is in the camera wears a tag */
        int cx = p.cx8 >> 8, top = p.floor_y - fos_can_height(p.scale) - 14;
        if (roll_in_progress() && i == ui_roll.film && !loading && top+36 >= TABS_Y+12)
        {
            int a = (int) (p.light * 1.0f);
            const char *t = "机内";
            int tw = fos_text_w(&fos_font_xs, t, 24);
            int tag_x = cx - w/2 - tw/2 - 20;
            fos_rrect(cv, tag_x - tw / 2 - 10, top + 36, tw + 20, 22, 11, FC(RAMP_AMBER, 186 * a / 256), OPAQUE);
            fos_text_c(cv, &fos_font_xs, tag_x, top + 53, t, FC(RAMP_GRAY, 14), OPAQUE, 24);
        }
        /* a starred one a star, beside its top */
        if (is_fav(i) && !loading)
            draw_star(p.cx8 + w * 128 + 8 * p.scale, (top + 36) * 256 + 0 * p.scale, 9 * p.scale, C_ACCENT,
                      p.light >= 250 ? OPAQUE : p.light);
    }
    ui_cans_ms += fos_port_ms() - t0;
}

/* chips under the name: fixed sizes, so only the values change */
#define CHIP_H 26
static const char *chip_labels[3] = { "ISO", "工艺", "张数" };
static const char *chip_widest[3] = { "800", "C-41", "36" };
static int chip_x[3], chip_w[3], chip_vx[3];

static void chips_layout()
{
    int total = 0;
    for (int i = 0; i < 3; i++)
    {
        int lw = fos_text_w(&fos_font_xs, chip_labels[i], 24);
        int vw = fos_text_w(&fos_font_mdb, chip_widest[i], 0);
        chip_w[i] = lw + vw + 32;
        total += chip_w[i] + (i ? 10 : 0);
    }
    int x = 360 - total / 2;
    for (int i = 0; i < 3; i++)
    {
        chip_x[i] = x;
        chip_vx[i] = x + 12 + fos_text_w(&fos_font_xs, chip_labels[i], 24) + 8;
        x += chip_w[i] + 10;
    }
}

static const char *shelf_name(int g)
{
    return g == G_FAV ? "收藏" : g == G_RECENT ? "最近" : fos_group_names[g];
}

static int shelf_shown(int g, int recent)
{
    return g == G_FAV ? nfavs > 0 : g == G_RECENT ? recent : 1;
}

#ifdef CONFIG_6D2
/* 复用实际排版的标签范围，收藏和最近出现时也跟随移动。 */
static int touch_lo[NSHELVES], touch_hi[NSHELVES];
void shelf_touch(int k, int x, int y)
{
    if (loading || asking || (sm_state != SM_OFF && sm_state != SM_SHOW)) return;
    if (k == FK_TWO) { shelf_key(sm_state == SM_SHOW ? FK_PLAY : FK_DIAL_R); return; }
    if (k == FK_HOLD || k == FK_SWIPE_R) { shelf_key(FK_WHEEL_L); return; }
    if (k == FK_SWIPE_L) { shelf_key(FK_WHEEL_R); return; }
    if (k == FK_SWIPE_U || k == FK_SWIPE_D)
    {
        if (sm_state == SM_OFF) shelf_key(k == FK_SWIPE_U ? FK_DIAL_R : FK_DIAL_L);
        return;
    }
    if (k != FK_TAP) return;
    if (!x || !y) { shelf_key(FK_WHEEL_R); return; }
    if (sm_state == SM_OFF && y >= TABS_Y-24 && y <= TABS_Y+17)
    {
        for (int i=0; i<NSHELVES; i++)
            if (x >= touch_lo[i] && x < touch_hi[i])
            {
                for (int n=0; n<NSHELVES && group != shelf_order[i]; n++) shelf_key(FK_DIAL_R);
                return;
            }
        return;
    }
    if (sm_state == SM_OFF && (y < 76 || y > 424)) return;
    if (x < 262) shelf_key(FK_WHEEL_L);
    else if (x >= 458) shelf_key(FK_WHEEL_R);
    else if (has_samples) shelf_key(FK_PLAY);
}
#endif

static void draw_static(int alpha)
{
    /* seven don't fit the row: with the samples, MENU's Back goes (MENU goes back on every screen) */
    struct hint h[] = { { "<>", "胶卷" }, { "^v", "胶卷库" }, { FOS_KEY_INFO, "张数" },
                        { "SET", roll_in_progress() ? (ui_realistic() ? "倒卷并换卷" : "结束并换卷") : "装卷" },
                        { FOS_KEY_TRASH, "收藏" }, { "MENU", "返回" } };
    if (has_samples) h[5] = (struct hint) { "PLAY", "样片" };
    if (alpha >= OPAQUE) ui_hints(h, 6);
    /* the shelves, this one lit; the starred films' and the last loaded only once there are some */
    int tw = -30, recent = fos_port_get(FS_RECENT) != 0;
    for (int k = 0; k < NSHELVES; k++)
        if (shelf_shown(shelf_order[k], recent)) tw += fos_text_w(&fos_font_xs, shelf_name(shelf_order[k]), 64) + 30;
    int tx = 360 - tw / 2;
    for (int k = 0; k < NSHELVES; k++)
    {
        int g = shelf_order[k];
#ifdef CONFIG_6D2
        touch_lo[k] = touch_hi[k] = 0;
#endif
        if (!shelf_shown(g, recent)) continue;
        int w = fos_text_w(&fos_font_xs, shelf_name(g), 64);
        fos_text(cv, &fos_font_xs, tx, TABS_Y, shelf_name(g), g == group ? C_ACCENT : C_TEXT3, alpha, 64);
        if (g == group) fos_rrect(cv, tx + w / 2 - 8, TABS_Y + 6, 16, 3, 1, C_ACCENT, alpha);
#ifdef CONFIG_6D2
        touch_lo[k] = tx - 12;
        touch_hi[k] = tx + w + 12;
#endif
        tx += w + 30;
    }
    for (int i = 0; i < 3; i++)
    {
        int exp = i == 2;
        fos_rrect(cv, chip_x[i], CHIPS_Y, chip_w[i], CHIP_H, CHIP_H / 2, exp ? FC(RAMP_GRAY, 24) : FC(RAMP_GRAY, 17), alpha);
        fos_rrect_line(cv, chip_x[i], CHIPS_Y, chip_w[i], CHIP_H, CHIP_H / 2, 1, exp ? C_ACCENT2 : FC(RAMP_GRAY, 46), alpha);
        fos_text(cv, &fos_font_xs, chip_x[i] + 12, CHIPS_Y + 18, chip_labels[i], C_TEXT3, alpha, 24);
    }
    int n = nlist, x0 = 360 - n * 6;
    for (int i = 0; i < n; i++)
        fos_disc(cv, (x0 + i * 12 + 6) * 256, DOTS_Y * 256, 2 * 256, FC(RAMP_GRAY, 60), alpha);
}

/* the stage and everything that doesn't move, drawn once; while a roll
 * loads, only the stage stays */
static void bake()
{
    stage_bg(0, FOS_H);
    ui_to_bg(1);
    ui_status_bar("胶卷");
    chips_layout();
    if (!loading) draw_static(OPAQUE);
    ui_to_bg(0);
    fos_port_clock(baked_clock, sizeof(baked_clock));
}

static void draw_dot_marker()
{
    /* the current film: a short amber bar sliding with the carousel */
    int x0 = 360 - nlist * 6;
    float px = x0 + clampf(pos.x, 0, nlist - 1) * 12 + 6;
    fos_rrect(cv, (int) px - 7, DOTS_Y - 2, 14, 4, 2, C_ACCENT, OPAQUE);
}

/* The film's name block, kept for fading: per pixel its ink (high
 * nibble) and coverage (low nibble), so a frame of the glide blends the
 * pixels without decoding the glyphs again. */
#define INFO_Y0 (BRAND_Y - 16)
#define INFO_Y1 (DESC_Y + 8)
#define INFO_H  (INFO_Y1 - INFO_Y0)

static void info_build(int film)
{
    const struct fos_film *f = &fos_films[film];
    const struct { const struct fos_font *font; int y; const char *s; int track; } part[3] =
    {
        { &fos_font_xs, BRAND_Y, f->brand, 64 },
        { &fos_font_xl, NAME_Y, f->name, 0 },
        { &fos_font_sm, DESC_Y, zh_desc(f), 0 },
    };
    memset(info_mask, 0, FOS_W * INFO_H);
    info_x0 = FOS_W; info_x1 = 0;
    for (int i = 0; i < 3; i++)
    {
        uint8_t map[16];
        map[0] = 0;
        for (int v = 1; v < 16; v++) map[v] = (i + 1) << 4 | v;
        int w = fos_text_w(part[i].font, part[i].s, part[i].track);
        int x = 360 - w / 2;
        fos_text_map(info_mask, FOS_W, FOS_W, INFO_H, part[i].font, x, part[i].y - INFO_Y0, part[i].s, map, part[i].track);
        if (x - 4 < info_x0) info_x0 = fos_clamp(x - 4, 0, FOS_W);
        if (x + w + 4 > info_x1) info_x1 = fos_clamp(x + w + 4, 0, FOS_W);
    }
    for (int j = 0; j < INFO_H; j++)
    {
        const uint8_t *m = &info_mask[j * FOS_W];
        int a = info_x0, b = info_x1;
        while (a < b && !m[a]) a++;
        while (b > a && !m[b - 1]) b--;
        info_row0[j] = a; info_row1[j] = b;
    }
    info_film = film;
}

/* the block at opacity alpha, moved xo px. Grey ink over the grey stage
 * blends as levels of one ramp, which is cheap; the few pixels of the
 * amber brand take the full blend. */
static void info_fade(int alpha, int xo)
{
    const fcol inks[4] = { 0, C_ACCENT, C_TEXT, C_TEXT2 };
    int ink_lv[4];
    for (int i = 1; i < 4; i++)
        ink_lv[i] = FC_RAMP(inks[i]) == RAMP_GRAY ? LV12(FC_LEVEL(inks[i])) : -1;
    const int mul = fos_ramp_mul[RAMP_GRAY], base = fos_ramp_base[RAMP_GRAY], last = fos_ramp_last[RAMP_GRAY];
    int ka = alpha * 17;                        /* coverage 15 at full opacity -> 255 */
    for (int j = 0; j < INFO_H; j++)
    {
        int y = INFO_Y0 + j;
        if (y < cv->cy0 || y >= cv->cy1) continue;
        int xa = fos_clamp(info_row0[j], cv->cx0 - xo, cv->cx1 - xo), xb = fos_clamp(info_row1[j], xa, cv->cx1 - xo);
        const uint8_t *m = &info_mask[j * FOS_W];
        uint8_t *row = &cv->px[y * cv->pitch + xo];
        uint8_t bay[4];
        for (int k = 0; k < 4; k++)
            bay[k] = fos_bayer[y & 3][(k + xo) & 3];
        for (int x = xa; x < xb; x++)
        {
            int v = m[x];
            if (!v) continue;
            int op = ((v & 15) * ka) >> 8;
            int k = v >> 4, d = row[x];
            if (ink_lv[k] >= 0 && fos_rev_ramp[d] == RAMP_GRAY)
            {
                int lv = fos_rev_lv[d] + (((ink_lv[k] - fos_rev_lv[d]) * op) >> 8);
                int q = (((lv * mul) >> 16) + bay[x & 3]) >> 4;
                row[x] = base + (q > last ? last : q);
            }
            else
                row[x] = fos_mix(d, FC_RAMP(inks[k]), LV12(FC_LEVEL(inks[k])), op);
        }
    }
}

static void draw_info()
{
    int place = (int) (pos.x + 100.5f) - 100;
    place = fos_clamp(place, 0, nlist - 1);
    int ni = list[place];
    float frac = pos.x - place;
#ifdef CONFIG_6D2
    float a = clampf(1 - absf(frac) * 2.2f, 0, 1) * (1 - 0.16f*drop.x);
#else
    float a = clampf(1 - absf(frac) * 2.2f, 0, 1) * (1 - drop.x);
#endif
    a = a * a * (3 - 2 * a);
    int alpha = (int) (a * 256);
    int xo = (int) (-frac * 70);
    const struct fos_film *f = &fos_films[ni];

    if (alpha > 0)
    {
        if (!info_mask) info_mask = fos_port_alloc(FOS_W * INFO_H);
        if (alpha < OPAQUE && info_mask)
        {
            if (info_film != ni) info_build(ni);
            info_fade(alpha, xo);
        }
        else
        {
            fos_text_c(cv, &fos_font_xs, 360 + xo, BRAND_Y, f->brand, C_ACCENT, alpha, 64);
            fos_text_c(cv, &fos_font_xl, 360 + xo, NAME_Y, f->name, C_TEXT, alpha, 0);
            fos_text_c(cv, &fos_font_sm, 360 + xo, DESC_Y, zh_desc(f), C_TEXT2, alpha, 0);
        }
        /* a starred film: a star before its brand */
        if (is_fav(ni))
            draw_star((360 + xo - fos_text_w(&fos_font_xs, f->brand, 64) / 2 - 16) * 256, (BRAND_Y - 5) * 256, 7 * 256,
                      C_ACCENT, alpha);
        char b[16];
        snprintf(b, sizeof(b), "%d", f->box_iso);
        fos_text(cv, &fos_font_mdb, chip_vx[0], CHIPS_Y + 19, b, C_TEXT, alpha, 0);
        fos_text(cv, &fos_font_mdb, chip_vx[1], CHIPS_Y + 19, f->process, C_TEXT, alpha, 0);
    }

    /* exposures: the number rolls up or down when it changes */
    struct fos_canvas save = *cv;
    fos_clip(cv, chip_vx[2] - 4, CHIPS_Y + 3, chip_x[2] + chip_w[2] - 8, CHIPS_Y + CHIP_H - 3);
    char nb[8], ob[8];
    snprintf(nb, sizeof(nb), "%d", fos_exposure_choices[exp_sel]);
    snprintf(ob, sizeof(ob), "%d", fos_exposure_choices[exp_prev]);
    int dy = (int) ((1 - exp_roll.x) * 20);
    fos_text(cv, &fos_font_mdb, chip_vx[2], CHIPS_Y + 19 + dy, nb, C_ACCENT, OPAQUE, 0);
    if (exp_roll.x < 1)
        fos_text(cv, &fos_font_mdb, chip_vx[2], CHIPS_Y + 19 + dy - 20, ob, C_ACCENT, OPAQUE, 0);
    *cv = save;
}

static void draw_sheet()
{
    char t[48], b[96];
    snprintf(t, sizeof(t), ui_realistic() ? "倒回第%03d卷?" : "结束第%03d卷?", ui_roll.number);
    snprintf(b, sizeof(b), "剩%d张未拍 共%d张 换卷后%s剩余张数作废",
             ui_roll.exposures - ui_roll.shot, ui_roll.exposures, fos_films[ui_roll.film].name);
    ui_sheet(sheet.x, t, b, ui_realistic() ? "倒卷并换卷" : "结束并换卷", "继续拍摄");
}

/* SET: the leader is drawn out of the canister across the stage, the
 * other stocks step aside, and the roll number is stamped */
static void draw_loading()
{
    float t = load_t;
    float aside = ease_in_out(clampf(t / 450.0f, 0, 1));
    float lift = 10 * ease_out(clampf(t / 400.0f, 0, 1));
    float pull = ease_in_out(clampf((t - 250) / 850.0f, 0, 1));
    int leader = 256 + (int) (pull * 256 * 7);
    ui_bg_restore(0, 0, FOS_W, FOS_H);
    /* the chips and dots fade away with the other stocks */
    if (aside < 1) draw_static((int) (256 * (1 - aside)));
    draw_canisters(lift, 1 + aside * 0.8f, aside, leader);

    float ta = ease_out(clampf((t - 900) / 450.0f, 0, 1));
    if (ta > 0)
    {
        int a = (int) (ta * 256);
        char b[48];
        snprintf(b, sizeof(b), "第%03d卷", ui_roll.number);
        fos_text_c(cv, &fos_font_xs, 360, BRAND_Y + 8, b, C_ACCENT, a, 64);
        fos_text_c(cv, &fos_font_xl, 360, NAME_Y + 8 - (int) ((1 - ta) * 12), "已装卷", C_TEXT, a, 0);
        snprintf(b, sizeof(b), "%s  " T_DOT "  %d张", fos_films[list[target]].name, fos_exposure_choices[exp_sel]);
        fos_text_c(cv, &fos_font_sm, 360, DESC_Y + 8, b, C_TEXT2, a, 0);
    }
}

void shelf_draw()
{
    if (sm_state != SM_OFF)
    {
        sample_draw();
        return;
    }
    if (loading)
    {
        draw_loading();
        return;
    }
    if (ui_clobbered || sheet.x > 0 || sheet_drawn)
    {
        ui_clobbered = 0;
        ui_damage_all();
        ui_bg_restore(0, 0, FOS_W, FOS_H);
    }
    else
    {
        /* the status bar and the key hints never move here, except while a shelf drops in */
        int y0 = shelf_band_y0();
        ui_bg_restore(0, y0, FOS_W, MOVING_Y1 - y0);
        ui_damage(y0, MOVING_Y1);
    }
    draw_canisters(0, 1, 0, 0);
    draw_dot_marker();
    draw_info();
    draw_sheet();
    sheet_drawn = sheet.x > 0;
}
