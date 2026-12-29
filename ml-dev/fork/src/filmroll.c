/* filmroll: a Canon camera as a film camera (built into this ML fork).
 * Made on the EOS M; 100D, 650D, 700D and others build from the same code.
 *
 * The camera side of the film OS (ml-dev/filmos): rolls, the roll log the
 * PC lab reads, film settings, the viewfinder HUD, and the fos_port_*
 * functions through which the film OS takes the screen and the buttons.
 *
 *  - the film OS is the camera's own interface: the film shelf at start
 *    up, home and its settings pages instead of the Magic Lantern menu.
 *    The ML menu is gone: what used to open it (two-finger tap, long
 *    press on DOWN, modules) opens home.
 *  - an SLR-viewfinder HUD in LiveView: a bar under the picture with the meter's needle,
 *    red LED readout that lights on half-shutter, frame counter, wind
 *  - PLAY opens the prints the camera has developed, never Canon's
 *    playback of undeveloped frames
 *  - a finished roll is developed in the camera (fos_dev.c): its RAWs
 *    become prints in ML/DARKROOM, shown on their own palettes
 *  - manual lenses: the f-stop is dialled in and logged for the lab
 *
 * Loading a roll sets picture style, contrast / saturation / colour tone,
 * white balance and ISO for that stock, and starts a roll log next to the
 * images (DCIM/xxxCANON/ROLL_nnn.TXT) that the PC film lab reads
 * (the desktop darkroom, Darkrooms). Film keys must match films/films.py.
 *
 * Shots are detected by watching the file number, so every frame is
 * logged even in burst mode.
 */

#ifdef MODULE
/* ML/modules/filmos.mo is built for one camera (fork/module/Makefile), so it
 * takes that camera's definitions, as autoexec.bin does */
#include "internals.h"
#include "internals-common.h"
#include "features.h"
#include "consts.h"
#include "gui.h"        /* ahead of dryos.h's gui-common.h, as in autoexec.bin */
#endif
#include <dryos.h>
#include <module.h>
#include <property.h>
#include <menu.h>
#include <config.h>
#include <lens.h>
#include <picstyle.h>
#include <beep.h>
#include <bmp.h>
#include <fio-ml.h>
#include <fileprefix.h>
#include <notify_box.h>
#include <zebra.h>
#include <propvalues.h>
#include <gui-common.h>
#include <tasks.h>
#include <mem.h>
#include <powersave.h>
#include <shoot.h>      /* set_flash_firing */
#ifdef CONFIG_BATTERY_INFO
#include <battery.h>
#endif
extern int is_continuous_af();  /* focus.c: LiveView, the lens on AF and Continuous AF on (#295) */
#ifdef MODULE
/* built as ML/modules/filmos.mo (build_fork.sh --module): the core keeps
 * these three names for its shim (filmhook.c), the module's own go by others */
#define handle_filmroll_keys     fr_handle_keys
#define filmroll_menu_requested  fr_menu_requested
#define filmroll_overlays_active fr_overlays_active
#endif
#include "filmroll.h"
#include "fos.h"
#include "fos_dev.h"
#include "fos_wcopy.h"
#include "fos_gate.h"

#include <stdarg.h>
#ifdef CONFIG_6D2
/* 界面线程只提交单个事件。主任务串行排版和绘制，避免共享可变文本。 */
enum zh_event { Z_LOG=1, Z_RAW, Z_REVIEW, Z_BOTH, Z_JPEG, Z_FONT, Z_ISO };
static volatile unsigned zh_pending;
static void zh_post(unsigned kind, unsigned arg)
{
    zh_pending = (kind << 24) | (arg & 0xffffff);
}

#endif

extern int ml_started;
extern void set_backlight_level(int level);
extern void CancelDateTimer();

/* user settings */
static CONFIG_INT("filmroll.film",      film_sel,         0);
static CONFIG_INT("filmroll.exp",       exp_sel,          0);
static CONFIG_INT("filmroll.hud",       hud_enabled,      1);
static CONFIG_INT("filmroll.focus",     focus_screen,     1);
static CONFIG_INT("filmroll.leds",      leds_on_half,     1);
static CONFIG_INT("filmroll.wind",      wind_mode,        1);   /* 0 off, 1 reminder (2, from before 0.2: locked the shutter; a reminder now) */
static CONFIG_INT("filmroll.playlock",  play_lock,        1);
static CONFIG_INT("filmroll.startup",   startup_picker,   2);   /* 0 off, 1 when no film, 2 always */
static CONFIG_INT("filmroll.bootanim",  boot_anim,        1);
static CONFIG_INT("filmroll.debug",     debug_log,        1);
static CONFIG_INT("filmroll.mode",      film_mode,        0);   /* 0 Basic, 1 Realistic (FS_MODE) */
static CONFIG_INT("filmroll.lens_wide", lens_widest,      6);   /* index into fos_fstops: f/1.8 */
static CONFIG_INT("filmroll.fstop",     manual_fstop,     6);
static CONFIG_INT("filmroll.ap_keys",   aperture_keys,    0);   /* 0 wheel in Av, 1 up/down, 2 menu only */
static CONFIG_INT("filmroll.scr_std",   scr_std,          0);   /* screen colour: 0 Canon, 1 Rec.709 */
static CONFIG_INT("filmroll.scr_sat",   scr_sat,          0);   /* -6..6 */
static CONFIG_INT("filmroll.scr_warm",  scr_warm,         0);
static CONFIG_INT("filmroll.scr_bright", scr_bright,      0);
static CONFIG_INT("filmroll.scr_flip",  scr_flip,         0);   /* 0 Canon's hinge, 1 normal, 2 upside down, 3 mirrored */
static CONFIG_INT("filmroll.expsim",    expsim_set,      -1);   /* LiveView's exposure simulation: 1 on, 0 off, -1 as Canon has it */
static CONFIG_INT("filmroll.hud_style", hud_style,        0);   /* FOS_HUD_*: classic, minimal, rangefinder, clean */
static CONFIG_INT("filmroll.hud_batt",  hud_batt,         1);   /* the battery on the HUD */
static CONFIG_INT("filmroll.size",      print_size,       1);   /* FOS_SIZE_*: the darkroom's prints (S, M, L) */
static CONFIG_INT("filmroll.stamp",     date_stamp,       0);   /* the date in the corner of each print */
static CONFIG_INT("filmroll.recent",    recent_films,     0);   /* the films loaded last (FS_RECENT) */
static CONFIG_INT("filmroll.iso_lock",  iso_lock,         0);   /* the film's ISO held while a roll is in (FS_ISO_LOCK) */
static CONFIG_INT("filmroll.fav",       fav_films,        0);   /* the starred films: the first four (FS_FAV) */
static CONFIG_INT("filmroll.fav_fifth", fav_fifth,        0);   /* and the fifth (FS_FAV2) */
static CONFIG_INT("filmroll.fade",      page_fade,        1);   /* the short fade between screens */
static CONFIG_INT("filmroll.canon_off", canon_hidden,     0);   /* the EOS M: Canon's LiveView graphics kept off the HUD (#67) */
static CONFIG_INT("filmroll.lang",      lang_set,         0);   /* the language: 0 Auto, a FOS_LANG_ + 1 (FS_LANG) */

/* roll state, kept across power cycles */
static CONFIG_INT("filmroll.loaded",    roll_loaded,      0);
static CONFIG_INT("filmroll.roll",      roll_number,      0);
static CONFIG_INT("filmroll.roll_film", roll_film,        0);
static CONFIG_INT("filmroll.roll_exp",  roll_exposures,   36);
static CONFIG_INT("filmroll.shot",      frames_shot,      0);
static CONFIG_INT("filmroll.lastfile",  last_file_number, -1);
static CONFIG_INT("filmroll.logdir",    roll_folder,      0);
static CONFIG_INT("filmroll.needwind",  need_wind,        0);

static char log_path[64];

static volatile int leds_until = 0;     /* keep LEDs lit until this ms clock */
static volatile int hud_dirty = 1;

#define ROLL_FINISHED (roll_loaded && frames_shot >= roll_exposures)
#define ROLL_IN_PROGRESS (roll_loaded && frames_shot < roll_exposures)

static volatile int end_due = 0;        /* the roll was just finished: ms when to ask about it */
static volatile int dev_busy = 0;       /* developing: keep the camera awake */

/* the last frames, for the roll page (also read back from the log) */
static struct { int no; char time[6]; char fstop[6]; } recent[FOS_RECENT];
static int nrecent = 0;
static char loaded_at[20];
static int recent_valid = 0;
static int last_shot_ms = -100000;      /* when poll_frames last saw a new frame */
static volatile int last_key_ms = 0;    /* when a button other than the shutter was last pressed (handle_filmroll_keys) */
static volatile int notify_until = 0;   /* our message box is up until then: the plate leaves it be (plate_overdrawn) */

/* a message box over the plate, for ms: noted, so the plate's check doesn't
 * fight it for the rows it covers (#253) */
static void film_notify_quiet(int ms)
{
    /* ML counts the box down 50 ms a pass, but each pass is msleep(50) plus the
     * FONT_LARGE draw, so it stays up longer than ms (6 s is about 6.3-7.2 s):
     * a fifth more, and the moment ML takes to wipe it */
    int until = get_ms_clock() + ms + ms / 5 + 500;
    notify_until = until ? until : 1;
}

/* ---------------------------------------------------------------- debug log */

/* Each line goes to the card at once: the file opened, written and closed.
 * While Canon is writing a frame to the card, that can wait until the card
 * is free. A line logged between Canon taking its screen back and the plate
 * going back over it (hold_again, vram_moved, overdrawn: each logs before
 * the repaint) would hold the repaint until the frame was written. That fits
 * what a 50D showed (#240): Canon's screen over the plate for about a second
 * after a shot, the plate back when the card light went out, and in the log
 * one such line each time. Not tried on a camera. On the 50D the lines are
 * kept in memory while a frame is being saved, and written once the card is
 * free (dbg_flush_step, from the main loop); the other cameras write at
 * once, as before. */
#ifdef CONFIG_50D
#define DBG_KEEP_WHILE_SAVING 1
#else
#define DBG_KEEP_WHILE_SAVING 0
#endif

static void dbg_write(const char *line)
{
    FILE *f = FIO_CreateFileOrAppend("ML/FILMROLL.LOG");
    if (!f)
        return;
    my_fprintf(f, "%s\n", line);
    FIO_CloseFile(f);
}

#if DBG_KEEP_WHILE_SAVING
#define DBG_KEPT 32                     /* lines, 6 KB from malloc the first time */
#define DBG_LINE 192
static char *dbg_kept;
static volatile int dbg_n = 0, dbg_lost = 0, dbg_first_ms = 0;
static int dbg_light_ms = 0, dbg_light_on = 0, dbg_light_looks = 0;

/* Canon still busy with the last frame: taking it (job_state), just after a
 * new file (Canon may not have started writing yet), or, in the 20 s after
 * one, the card light on now or a moment ago (it blinks while the card is
 * written). Only after a shot: the darkroom reads and writes the card for
 * seconds on end, and its lines go to the card as they come, as before. */
static int canon_saving()
{
    int now = get_ms_clock();
    int light = (MEM(CARD_LED_ADDRESS) & (LEDON ^ LEDOFF)) == (LEDON & (LEDON ^ LEDOFF));
    if (dbg_n)
    {
        dbg_light_looks++;
        if (light) dbg_light_on++;
    }
    if (light) dbg_light_ms = now ? now : 1;
    int since_shot = now - last_shot_ms;
    return lens_info.job_state != 0 || since_shot < 1500
        || (since_shot < 20000 && dbg_light_ms && now - dbg_light_ms < 300);
}

/* 1 if the line was kept for later */
static int dbg_keep(const char *line)
{
    if (!canon_saving())
        return 0;
    if (!dbg_kept)
    {
        static int no_memory = 0;
        if (no_memory) return 0;
        dbg_kept = malloc(DBG_KEPT * DBG_LINE);
        if (!dbg_kept) { no_memory = 1; return 0; }
    }
    uint32_t old = cli();
    if (dbg_n < DBG_KEPT)
    {
        if (!dbg_n)
        {
            dbg_first_ms = get_ms_clock();
            dbg_light_looks = dbg_light_on = 0;
        }
        snprintf(dbg_kept + dbg_n * DBG_LINE, DBG_LINE, "%s", line);
        dbg_n++;
    }
    else dbg_lost++;
    sei(old);
    return 1;
}

/* the lines kept, oldest first, then how long they waited */
static void dbg_flush()
{
    static volatile int flushing = 0;
    uint32_t old = cli();
    int mine = dbg_n && !flushing;
    if (mine) flushing = 1;
    sei(old);
    if (!mine) return;

    int kept = 0, lost = 0, waited = get_ms_clock() - dbg_first_ms, looks = dbg_light_looks, on = dbg_light_on;
    char line[DBG_LINE];
    FILE *f = FIO_CreateFileOrAppend("ML/FILMROLL.LOG");
    for (;;)
    {
        /* one at a time, as another task may keep one more meanwhile */
        old = cli();
        int more = kept < dbg_n;
        if (more) memcpy(line, dbg_kept + kept * DBG_LINE, DBG_LINE);
        else
        {
            dbg_n = 0;
            lost = dbg_lost;
            dbg_lost = 0;
            flushing = 0;
        }
        sei(old);
        if (!more) break;
        kept++;
        if (f) my_fprintf(f, "%s\n", line);
    }
    if (f)
    {
        my_fprintf(f, "%7d  log: the %d line%s above kept for %d ms while Canon saved a frame; card light on in %d of %d looks\n",
                   get_ms_clock(), kept, kept == 1 ? "" : "s", waited, on, looks);
        if (lost) my_fprintf(f, "%7d  log: %d line%s lost, no room to keep them\n", get_ms_clock(), lost, lost == 1 ? "" : "s");
        FIO_CloseFile(f);
    }
}

/* from the main loop: the lines kept, once Canon has finished with the card,
 * or after 20 s whatever it says */
static void dbg_flush_step()
{
    if (dbg_n && (!canon_saving() || get_ms_clock() - dbg_first_ms > 20000))
        dbg_flush();
}
#else
static int canon_saving() { return 0; }
static int dbg_keep(const char *line) { (void) line; return 0; }
static void dbg_flush() {}
static void dbg_flush_step() {}
#endif

/* field-test trace in ML/FILMROLL.LOG; turn off in System once things work */
static void dbg(const char *fmt, ...)
{
    if (!debug_log)
        return;

    char buf[192];
    int n = snprintf(buf, sizeof(buf), "%7d  ", get_ms_clock());
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf + n, sizeof(buf) - n, fmt, ap);
    va_end(ap);

    if (dbg_keep(buf))
        return;
    dbg_flush();                        /* anything kept goes first */
    dbg_write(buf);
}

/* The camera waiting for a picture, the screen the film OS opens from.
 * On the EOS M that is LiveView; a DSLR (100D, 650D, 700D ...) is mostly
 * shot through its optical viewfinder, so there it is also Canon's shooting
 * screen with LiveView off. */
#if defined(CONFIG_EOSM) || defined(CONFIG_EOSM2)
#define FOS_LV_ONLY 1
#else
#define FOS_LV_ONLY 0
#endif
/* Movie mode as the film OS sees it (fos_gate.h). On the 50D the movie switch
 * is a menu setting (Live View function settings -> Movie display): once it is
 * on, is_movie_mode() is true for every LiveView frame, recording or not, so
 * the HUD never drew there (#211); only a recording counts. On the 5D Mark III,
 * 6D and 70D the stills/movie switch counts in LiveView only: a 5D Mark III
 * said movie at start-up with the switch on stills and LiveView off, and the
 * film OS never opened (#219). Canon's settings (expsim_step) still follow
 * is_movie_mode(). */
#if defined(CONFIG_50D)
#define FOS_MOVIE_KIND FOS_MOVIE_MENU
#elif defined(CONFIG_5D3) || defined(CONFIG_6D) || defined(CONFIG_70D)
#define FOS_MOVIE_KIND FOS_MOVIE_SWITCH
#else
#define FOS_MOVIE_KIND FOS_MOVIE_MODE
#endif
static int film_movie_mode()
{
#ifdef CONFIG_50D
    return fos_movie_blocks(FOS_MOVIE_KIND, lv, is_movie_mode(), RECORDING);
#else
    return fos_movie_blocks(FOS_MOVIE_KIND, lv, is_movie_mode(), 0);
#endif
}

static int shooting_screen()
{
    return fos_shooting_screen(FOS_LV_ONLY, lv, display_idle(), film_movie_mode());
}

/* Canon's screen is held while the HUD or the plate is up (hud_step), so
 * Canon can't draw over it: always on a DSLR. On the EOS M Canon's LiveView
 * graphics show around the HUD as they always did, its focus frame among
 * them, unless Advanced > Hide Canon's graphics is on: its exposure scale
 * kept coming through the HUD (#67). */
#define HUD_HOLDS (!FOS_LV_ONLY || canon_hidden)

/* Cameras with a dial on top and another on the back: on the film shelf the
 * top one changes shelves and the back one goes along the films (#17). The
 * others have one, which goes along the films. */
#if defined(CONFIG_50D) || defined(CONFIG_60D) || defined(CONFIG_70D) || defined(CONFIG_5D2) || defined(CONFIG_5D3) || defined(CONFIG_6D) || defined(CONFIG_6D2)
#define FOS_TWO_DIALS 1
#else
#define FOS_TWO_DIALS 0
#endif

/* movie=film OS/Magic Lantern; lvms: Canon's LiveView movie setting that Magic
 * Lantern reads the stills/movie switch from (0 off, 2 movie) */
#define DBG_STATE(what) dbg("%s: ml=%d lv=%d idle=%d movie=%d/%d lvms=%d mode=%d gui=%d", what, \
                            ml_started, lv, display_idle(), film_movie_mode(), is_movie_mode(), lv_movie_select, \
                            shooting_mode, CURRENT_GUI_MODE)

/* ---------------------------------------------------------------- log file */

static void update_log_path()
{
    snprintf(log_path, sizeof(log_path), "%s:/DCIM/%03d%s/ROLL_%03d.TXT",
             get_shooting_card()->drive_letter, roll_folder, get_dcim_dir_suffix(),
             roll_number);
}

static void log_append(const char *text)
{
    /* At start-up, filmroll_init runs before the settings are loaded (it logs
     * "roll 0 loaded 0"), so the path wasn't set, and frames shot after a
     * restart before any film OS page was opened had nowhere to go (#17). */
    if (!log_path[0] && roll_loaded)
        update_log_path();
    FILE *f = FIO_CreateFileOrAppend(log_path);
    if (!f)
    {
        film_notify_quiet(3000);
#ifdef CONFIG_6D2
        zh_post(Z_LOG,0);
#else
        NotifyBox(3000, "filmroll: can't write %s", log_path);
#endif
        return;
    }
    my_fprintf(f, "%s", text);
    FIO_CloseFile(f);
}

static void format_now(char *buf, int size)
{
    struct tm now;
    LoadCalendarFromRTC(&now);
    snprintf(buf, size, "%04d-%02d-%02d %02d:%02d:%02d",
             now.tm_year + 1900, now.tm_mon + 1, now.tm_mday,
             now.tm_hour, now.tm_min, now.tm_sec);
}

static void write_header(const char *note)
{
    char when[32];
    char header[320];
    format_now(when, sizeof(when));
    snprintf(header, sizeof(header),
             "# ML film mode roll log (filmroll module)%s\n"
             "roll = %03d\nfilm = %s\nexposures = %d\nloaded = %s\n\n",
             note, roll_number, fos_films[COERCE(roll_film, 0, fos_nfilms - 1)].key, roll_exposures, when);
    log_append(header);
}

/* the roll page wants the loading time and the last frames: after a power
 * cycle they only exist in the log, so read them back once */
static void read_back_log()
{
    recent_valid = 1;
    nrecent = 0;
    loaded_at[0] = 0;
    int size = 0;
    char *buf = (char *) read_entire_file(log_path, &size);
    if (!buf && log_path[1] == ':')
    {
        char alt[64];
        snprintf(alt, sizeof(alt), "%s", log_path);
        if (alt[0] == 'A') alt[0] = 'B';
        else if (alt[0] == 'B') alt[0] = 'A';
        if (alt[0] != log_path[0])
        {
            buf = (char *) read_entire_file(alt, &size);
            if (buf)
            {
                snprintf(log_path, sizeof(log_path), "%s", alt);
            }
        }
    }
    if (!buf)
        return;
    for (char *line = buf; line && *line; )
    {
        char *next = strchr(line, '\n');
        if (next) *next++ = 0;
        if (!strncmp(line, "loaded = ", 9))
            fos_copy(loaded_at, sizeof(loaded_at), line + 9, 16);
        else if (line[0] >= '0' && line[0] <= '9')
        {
            /* "12  IMG_0012.CR2  2026-08-08 09:15:15  f/2.8" */
            char *tok[5];
            int n = 0;
            for (char *p = line; *p && n < 5; )
            {
                while (*p == ' ') p++;
                if (!*p) break;
                tok[n++] = p;
                while (*p && *p != ' ') p++;
                if (*p) *p++ = 0;
            }
            if (n >= 4)
            {
                /* newest first, keep FOS_RECENT */
                for (int i = MIN(nrecent, FOS_RECENT - 1); i > 0; i--)
                    recent[i] = recent[i - 1];
                recent[0].no = atoi(tok[0]);
                fos_copy(recent[0].time, sizeof(recent[0].time), tok[3], 5);
                snprintf(recent[0].fstop, sizeof(recent[0].fstop), "%s",
                         n >= 5 && !strncmp(tok[4], "f/", 2) ? tok[4] + 2 : "?");
                nrecent = MIN(nrecent + 1, FOS_RECENT);
            }
        }
        line = next;
    }
    fio_free(buf);
}

/* ---------------------------------------------------------------- camera settings */

static int iso_to_raw(int iso)
{
    int raw = 72;                       /* ISO 100 */
    for (int i = 100; i < iso; i *= 2)
        raw += 8;                       /* one stop */
    return raw;
}

static void apply_film(int index)
{
    const struct fos_film *f = &fos_films[COERCE(index, 0, fos_nfilms - 1)];

#ifndef CONFIG_PROP_REQUEST_CHANGE
    /* Magic Lantern can't change Canon's settings on this camera (the 1300D: off in its features.h),
     * so the roll keeps the camera's ISO, white balance and picture style: the look comes when the
     * roll is developed. Asking anyway would only wait a second for an answer that never comes. */
    (void)f;
    return;
#endif

    int ps = f->picstyle;
    prop_request_change_wait(PROP_PICTURE_STYLE, &ps, 4, 1000);
    msleep(100);

    /* these change the current picture style, so it must be selected first */
#ifdef CONFIG_6D2
    picstyle_set_current_contrast(f->contrast);
#else
    lens_set_contrast(f->contrast);
#endif
    msleep(50);
#ifdef CONFIG_6D2
    picstyle_set_current_sharpness(f->sharpness);
#else
    lens_set_sharpness(f->sharpness);
#endif
    msleep(50);
    if (f->picstyle != PS_MONO)
    {
#ifdef CONFIG_6D2
        picstyle_set_current_saturation(f->saturation);
#else
        lens_set_saturation(f->saturation);
#endif
        msleep(50);
#ifdef CONFIG_6D2
        picstyle_set_current_color_tone(f->color_tone);
#else
        lens_set_color_tone(f->color_tone);
#endif
        msleep(50);
    }

    lens_set_kelvin(f->kelvin);
    lens_set_wbs_gm(f->wbs_gm);
    lens_set_wbs_ba(f->wbs_ba);
    lens_set_rawiso(iso_to_raw(f->iso));
}

/* Exposure simulation (Viewfinder > Exposure simulation, #66). On, LiveView
 * shows the exposure the frame will get: at a slow film's ISO (loading a roll
 * sets it) and with a manual lens stopped down, too dark to focus. Off, Canon
 * shows LiveView at a brightness you can focus by, whatever the exposure. It
 * is Canon's own setting (PROP_LIVE_VIEW_VIEWTYPE), which Magic Lantern's
 * ExpSim item sets; that menu is gone (see the top), so it is here. Until it
 * is set here Canon's is left as it is; once it is, it goes back in when it
 * changes, when LiveView starts and after a roll is loaded. The HUD's meter
 * is Canon's reading of the exposure (get_ae_value), not of the picture on
 * the screen; that Canon keeps metering with it off wants checking on a
 * camera (the log has the reading each time it is set). Magic Lantern can't
 * set it on the 600D, 1100D and 1300D (no CONFIG_EXPSIM): there the item isn't shown. */
static volatile int expsim_due = 0;     /* set it at the next chance */

static int expsim_get()
{
#ifdef CONFIG_EXPSIM
    return expsim_set >= 0 ? expsim_set : get_expsim() != 0;
#else
    return -1;
#endif
}

/* ---- flash
 * Canon's Flash firing, from its Flash control menu: whether a flash that is raised or on the hot
 * shoe fires. Magic Lantern reads it (strobo_firing: 0 it fires, 1 it doesn't, 2 the camera decides,
 * in its automatic modes) and sets it with set_flash_firing, as its own Flash / No flash and its
 * Lua API do. It is asked for only when the Flash item is turned in Settings, never by itself, and
 * Canon keeps it: M-Film has no copy. Whether a flash is raised or charged Magic Lantern doesn't
 * know, so the viewfinder says nothing of it. Not tried on a camera yet (the EOS M has no flash of
 * its own). No CONFIG_PROP_REQUEST_CHANGE (the 1300D): the item isn't shown. */
static volatile int flash_due = -1;     /* what to ask for at the next chance: 1 fires, 0 doesn't, -1 nothing */

static int flash_get()
{
#ifdef CONFIG_PROP_REQUEST_CHANGE
    return flash_due >= 0 ? flash_due : strobo_firing != 1;
#else
    return -1;
#endif
}

/* called from the main loop: between pictures, and not on a half-press, as the exposure simulation is */
static void flash_step()
{
#ifdef CONFIG_PROP_REQUEST_CHANGE
    int want = flash_due;
    if (want < 0 || get_halfshutter_pressed() || !job_state_ready_to_take_pic()) return;
    flash_due = -1;
    if ((strobo_firing != 1) == want) return;
    if (strobo_firing == 2)
    {
        dbg("flash: the camera decides in this mode, left as it is");
        return;
    }
    dbg("flash: firing %s asked, Canon's was %d", want ? "on" : "off", strobo_firing);
    set_flash_firing(want ? 0 : 1);
#endif
}

/* called from the main loop */
static void expsim_step()
{
#ifdef CONFIG_EXPSIM
    static int was_lv = 0, tries = 0, wait_until = 0;
    int now = get_ms_clock();
    if (lv && !was_lv)
    {
        expsim_due = 1;
        wait_until = now + 1000;        /* LiveView started: once it has settled */
    }
    was_lv = lv;
    if (!expsim_due) return;
    if (expsim_set < 0)
    {
        expsim_due = 0;
        return;
    }
    /* photo LiveView only (the 5D Mark II's movie display is its own), between pictures,
     * and not on a half-press: not while Canon focuses and meters (a roll just loaded,
     * the first thing done is often to half-press) */
    if (!lv || is_movie_mode() || get_halfshutter_pressed() || !job_state_ready_to_take_pic() || now - wait_until < 0)
        return;
    int want = expsim_set ? 1 : 0;
    if (get_expsim() != want && tries < 5)
    {
        tries++;
        set_expsim(want);
#ifdef CONFIG_6D2
        dbg("expsim: %s, Canon's now %d (try %d)", want ? "on" : "off", get_expsim(), tries);
#else
        dbg("expsim: %s, Canon's now %d (try %d), meter %d", want ? "on" : "off", get_expsim(), tries, get_ae_value());
#endif
        if (get_expsim() != want)
        {
            wait_until = get_ms_clock() + 1000;
            return;
        }
    }
    expsim_due = 0;
    tries = 0;
#endif
}

/* each frame is saved with a full-size RAW (RAW, or RAW+JPEG), so the
 * darkroom can develop it; a JPEG, mRAW or sRAW alone it can't */
static int saves_raw()
{
    return (pic_quality & 0x60000) && !(pic_quality & 0xF);     /* raw bits, raw size 0 */
}

/* Film is shot blind: the darkroom develops the RAWs, and there is no
 * image review to peek at. ML doesn't change these Canon settings itself
 * (writing the picture quality property can upset Canon's firmware), so
 * it asks for them. RAW+JPEG is fine: the darkroom uses the RAW. */
static void film_capture_check()
{
    if (!roll_loaded) return;
    int raw = saves_raw();
    int review_off = image_review_time == 0;
    if (raw && review_off) return;
    dbg("capture: quality %x, review %d", pic_quality, image_review_time);
    film_notify_quiet(6000);
#ifdef CONFIG_6D2
    zh_post(raw ? Z_REVIEW : review_off ? Z_RAW : Z_BOTH,0);
#else
    NotifyBox(6000, "Film: in Canon's menu set %s%s%s", raw ? "" : "Image quality RAW",
              !raw && !review_off ? " and " : "", review_off ? "" : "Image review Off");
#endif
}

/* ---------------------------------------------------------------- aperture */

/* manual (adapted) lenses report no aperture; the user dials it in instead */
static int lens_is_manual()
{
    return !lens_info.raw_aperture;
}

/* index into fos_fstops for the aperture in use */
static int current_fstop()
{
    if (lens_is_manual())
        return COERCE(manual_fstop, lens_widest, fos_nfstops - 1);

    int f100 = lens_info.aperture * 10;         /* lens_info.aperture is f x10 */
    int best = 0;
    for (int i = 1; i < fos_nfstops; i++)
        if (ABS(fos_fstops[i] - f100) < ABS(fos_fstops[best] - f100))
            best = i;
    return best;
}

static void step_manual_fstop(int dir)
{
    manual_fstop = COERCE(current_fstop() + dir, lens_widest, fos_nfstops - 1);
}

/* ---------------------------------------------------------------- rolls */

/* start a roll: state and log now, camera settings once the film OS has
 * let go of the screen (apply_film blocks for a while) */
static void load_roll(int film, int exposures)
{
    roll_film = COERCE(film, 0, fos_nfilms - 1);
    roll_exposures = exposures;
    roll_folder = get_shooting_card()->folder_number;

    /* next roll number whose log doesn't exist yet, so a reset counter
     * (new settings file, card from another camera) never mixes two rolls */
    for (int tries = 0; tries < 999; tries++)
    {
        roll_number = roll_number % 999 + 1;
        update_log_path();
        if (!is_file(log_path))
        {
            if (log_path[1] == ':')
            {
                char alt[64];
                snprintf(alt, sizeof(alt), "%s", log_path);
                if (alt[0] == 'A') alt[0] = 'B';
                else if (alt[0] == 'B') alt[0] = 'A';
                if (is_file(alt))
                    continue;
            }
            break;
        }
    }
    frames_shot = 0;
    need_wind = 0;
    last_file_number = get_shooting_card()->file_number;
    roll_loaded = 1;
    update_log_path();
    write_header("");

    char when[32];
    format_now(when, sizeof(when));
    fos_copy(loaded_at, sizeof(loaded_at), when, 16);
    nrecent = 0;
    recent_valid = 1;

    hud_dirty = 1;
    dbg("roll %03d loaded: %s, %d exp", roll_number, fos_films[COERCE(roll_film, 0, fos_nfilms - 1)].key, roll_exposures);
}

static void rewind_roll()
{
    if (!roll_loaded) return;
    char when[32], line[80];
    format_now(when, sizeof(when));
    snprintf(line, sizeof(line), "\n# rewound %s after %d of %d frames\n", when, frames_shot, roll_exposures);
    log_append(line);
    roll_loaded = 0;
    need_wind = 0;
    hud_dirty = 1;
    dbg("roll %03d rewound at %d/%d", roll_number, frames_shot, roll_exposures);
}

static void record_frame(int file_number)
{
    if (frames_shot >= roll_exposures)
    {
        beep();
        return;
    }

    frames_shot++;

    char when[32];
    char aperture[8];
    char line[112];
    format_now(when, sizeof(when));
    fos_format_fstop(aperture, sizeof(aperture), current_fstop());
    snprintf(line, sizeof(line), "%d  %s%04d.CR2  %s  f/%s\n",
             frames_shot, get_file_prefix(), file_number, when, aperture);
    log_append(line);

    /* the warning at loading is easy to miss, and then a whole roll can't
     * be developed: say it with each frame */
    if (!saves_raw())
    {
        dbg("frame %d: quality %x, no RAW", frames_shot, pic_quality);
        beep();
        film_notify_quiet(5000);
#ifdef CONFIG_6D2
        zh_post(Z_JPEG,frames_shot);
#else
        NotifyBox(5000, "Frame %d is a JPEG: the darkroom can't develop it. Set Image quality RAW", frames_shot);
#endif
    }

    for (int i = MIN(nrecent, FOS_RECENT - 1); i > 0; i--)
        recent[i] = recent[i - 1];
    recent[0].no = frames_shot;
    fos_copy(recent[0].time, sizeof(recent[0].time), when + 11, 5);
    snprintf(recent[0].fstop, sizeof(recent[0].fstop), "%s", aperture);
    nrecent = MIN(nrecent + 1, FOS_RECENT);

    leds_until = get_ms_clock() + 2500;
    hud_dirty = 1;

    if (frames_shot == roll_exposures)
    {
        need_wind = 0;
        beep_times(2);
        end_due = get_ms_clock() + 1500;        /* then ask: develop it now? */
        return;
    }

    if (wind_mode)
        need_wind = 1;
}

/* log every new file number since the last poll */
static void poll_frames()
{
    if (!roll_loaded)
        return;

    int now = get_shooting_card()->file_number;
    if (now == last_file_number)
        return;

    int prev = last_file_number;
    last_file_number = now;

    int count = now - prev;
    if (count < 0)
        count += 9999;                  /* IMG_9999 -> IMG_0001 */
    if (prev < 0 || count > 50)
        return;                         /* card swap or counter reset: just resync */

    /* Canon started a new folder; start a log there too so each folder
     * develops on its own (frame numbers keep counting). It does that when
     * the file number goes past 9999, so the files up to IMG_9999 of this
     * batch are still in the old folder, and go in its log (#17). */
    int folder = get_shooting_card()->folder_number;
    int first_new = folder == roll_folder ? count + 1   /* none */
                  : now < prev ? 9999 - prev + 1        /* the first after IMG_9999 */
                  : 1;

    last_shot_ms = get_ms_clock();
    dbg("frames: file %d -> %d, logging %d", prev, now, count);
    for (int i = 1; i <= count; i++)
    {
        if (i == first_new)
        {
            roll_folder = folder;
            update_log_path();
            write_header(" - continued from the previous DCIM folder");
        }
        record_frame((prev + i - 1) % 9999 + 1);
    }
}

/* ---------------------------------------------------------------- the film OS host */

static volatile int ui_running = 0;     /* the film OS owns the screen and the buttons */
static volatile int ui_abort = 0;
static volatile int canon_handover = 0; /* the film OS closed with Canon's screen still held, for the HUD or the plate (hud_step) */
/* the bitmap buffer on the screen as we last drew in it (vram_moved); 0 once
 * Canon has its screen back, when its own flips are none of ours */
static const uint8_t *vram_shown = 0;
static int ui_after = 0;                /* what to do once it has let go */
static const char *ui_left_for = 0;     /* why fos_port_abort had it leave, for the log; 0 if it left by itself */
static int ui_last_mode_poke = 0;
static int ui_last_palette = 0;

enum { AFTER_APPLY = 1, AFTER_CANON_MENU = 2 };

/* buttons, from the GUI task to the film OS task */
#define KEYQ 32
static volatile int keyq[KEYQ];
static volatile int keyq_in = 0, keyq_out = 0;

static void keyq_push(int k)
{
    int next = (keyq_in + 1) % KEYQ;
    if (next != keyq_out)
    {
        keyq[keyq_in] = k;
        keyq_in = next;
    }
}

#ifdef CONFIG_6D2
/* 仅解读按键事件自身的数据，不解引用 obj，不访问其他机型的触控地址。
 * 触摸在 GUI 线程收集，动作只在界面线程中生效。 */
static struct { unsigned int at, xy, last; int active, moved; } ft;
static unsigned int touch_counts[6];
static void touch_reset(void)
{
    ft.active = 0;
    for (int i=0; i<6; i++) touch_counts[i]=0;
}
static unsigned int touch_xy(unsigned int arg)
{
    unsigned x = arg & 65535u, y = arg >> 16;
    return (x && x < FOS_W && y && y < FOS_H) ? arg : 0;
}
static int film_touch(int code, unsigned int arg, unsigned int now)
{
    unsigned xy = touch_xy(arg);
    switch (code)
    {
        case BGMT_TOUCH_1_FINGER:
            touch_counts[0]++;
            ft.at = now;
            ft.active = 1;
            ft.moved = 0;
            ft.xy = ft.last = xy;
            if (xy) touch_counts[4]++;
            return 1;
        case BGMT_TOUCH_MOVE:
            touch_counts[1]++;
            if (ft.active) { ft.moved = 1; if (xy) ft.last = xy; }
            return 1;
        case BGMT_TOUCH_2_FINGER:
            ft.active = 0;
            touch_counts[5]++;
            keyq_push(FK_TWO);
            return 1;
        case BGMT_TOUCH_PINCH_START:
        case BGMT_UNTOUCH_2_FINGER:
            ft.active = 0;
            return 1;
        case 0x6a: /* 6D2 gui.h 另列的松手候选，只接受成对的触摸 */
        case BGMT_UNTOUCH_1_FINGER:
        {
            touch_counts[code==0x6a ? 2 : 3]++;
            if (!ft.active) return 1;
            ft.active = 0;
            unsigned int elapsed = now - ft.at;
            if (elapsed > 2000) return 1;
            if (ft.xy && ft.moved && ft.last != ft.xy)
            {
                int dx = (int)(ft.last & 65535) - (int)(ft.xy & 65535);
                int dy = (int)(ft.last >> 16) - (int)(ft.xy >> 16);
                int ax = ABS(dx), ay = ABS(dy);
                if (ax >= 55 && ax > ay * 2) keyq_push(dx < 0 ? FK_SWIPE_L : FK_SWIPE_R);
                else if (ay >= 55 && ay > ax * 2) keyq_push(dy < 0 ? FK_SWIPE_U : FK_SWIPE_D);
                if (ax > 14 || ay > 14) return 1;
            }
            if (elapsed >= 500) keyq_push(FK_HOLD);
            else if (ft.xy) keyq_push(FK_TAP | ((ft.xy & 65535) << 9) | ((ft.xy >> 16) << 19));
            else keyq_push(FK_TAP);
            return 1;
        }
        default: return 0;
    }
}
#endif

/* Our palette is fos_pal (RGB); the bitmap overlay wants Y, Cb, Cr and
 * an opacity code, which we copy from Canon's own white. One entry is
 * remembered so we notice when other code puts Canon's palette back. */
#define PALETTE_PROBE 200
#ifndef CONFIG_6D2
static uint32_t palette_probe = 0;
#endif

/* a photograph on the screen: its colours in 1..photo_n, at photo_k/256 */
static int photo_mode = 0, photo_n = 0, photo_k = 256;
static uint8_t photo_pal[FOS_PRINT_COLOURS][3];

#ifdef CONFIG_6D2
extern void film6d2_publish(const uint32_t *);
extern uint32_t ml_refresh_display_needed;
#include "film6d2_palette.h"
#else
static void palette_ours()
{
    if (!DISPLAY_IS_ON) return;
    /* Canon's white tells the opacity and where white sits in luma
     * (its own conversion puts it at 235, not 255) */
    uint32_t white = LCD_Palette[3 * COLOR_WHITE + 2];
    uint32_t opaque = white & 0xFF000000;
    if ((opaque >> 24) < 2) opaque = 0x03000000;
    int white_y = (white >> 16) & 0xFF;
    if (white_y < 180) white_y = 235;
    for (int i = 1; i < 255; i++)
    {
        uint32_t entry;
        if (!photo_mode)
            entry = opaque | fos_screen_yuv(i, white_y, scr_std, scr_sat, scr_warm, scr_bright);
        else
        {
            const uint8_t *c = i <= photo_n ? photo_pal[i - 1] :
                               i >= FOS_FIXED_BASE && i < FOS_FIXED_BASE + FOS_FIXED_N ? fos_fixed_rgb[i - FOS_FIXED_BASE] : 0;
            uint32_t rgb = c ? (uint32_t) (c[0] * photo_k >> 8) << 16 | (uint32_t) (c[1] * photo_k >> 8) << 8 | (uint32_t) (c[2] * photo_k >> 8) : 0;
            entry = opaque | fos_screen_yuv_rgb(rgb, white_y, scr_std, scr_sat, scr_warm, scr_bright);
        }
        if (i == PALETTE_PROBE) palette_probe = entry;
        EngDrvOut(LCD_Palette[3 * i], entry);
        EngDrvOut(LCD_Palette[3 * i + 0x300], entry);
    }
}

static void palette_canon()
{
    for (int i = 1; i < 255; i++)
    {
        EngDrvOut(LCD_Palette[3 * i], LCD_Palette[3 * i + 2]);
        EngDrvOut(LCD_Palette[3 * i + 0x300], LCD_Palette[3 * i + 2]);
    }
}

#endif
/* Canon letting go of the hold on its screen (WINSYS_BMP_DIRTY_BIT_NEG):
 * taken again, so it doesn't draw over ours (#64). Unless it keeps
 * happening: on the 100D (#73) 0.1.6 took it again and again, Canon kept
 * flipping its buffers in answer, and the film OS did nothing but redraw,
 * with Canon still getting the buttons. After a few times in a row the hold
 * is left alone until the camera is restarted, and the camera works as it
 * did on 0.1.5, where the hold was taken once. 1 if it was taken again. */
static int hold_given_up = 0;

static int hold_again(const char *who)
{
    static int times = 0, lost = 0, since = 0;
    if (hold_given_up) return 0;
    int now = get_ms_clock();
    if (!since || now - since > 3000) { since = now ? now : 1; lost = 0; }
    if (++lost > 4)
    {
        hold_given_up = 1;
        dbg("%s: Canon took its screen back %d times in 3 s: this camera doesn't keep the hold, "
            "not taking it again until a restart (#73)", who, lost);
        return 0;
    }
    canon_gui_disable_front_buffer();
    /* every time while a frame is being saved on the 50D, where those lines wait in memory (#240) */
    if (times++ % 50 == 0 || (DBG_KEEP_WHILE_SAVING && canon_saving()))
        dbg("%s: Canon took its screen back, held again (seen %d time%s so far)", who, times, times == 1 ? "" : "s");
    return 1;
}

/* Take the display from Canon's GUI the same way the ML menu does:
 * switch Canon to the ML menu GUI mode (LiveView stops drawing its
 * overlays and stops handling keys), wait for it to land, stop Canon from
 * flipping its own bitmap buffer, then turn the bitmap layer back on for
 * us. In that order: ML's menu does the same (piggyback_canon_menu), and
 * 0.1.6, which held the buffer from before the switch so Canon's own menu
 * wouldn't show for a moment outside LiveView (#19), left the 100D with the
 * hold never sticking and the buttons going to Canon (#73). The wait ends
 * as soon as Canon reports the mode, rather than after a fixed 200 ms, so
 * Canon's menu shows for less of a moment than on 0.1.5. On a DSLR shot
 * through its viewfinder the display may be off, and may come on only after
 * Canon reports the mode; the film OS leaves when it finds it off
 * (fos_port_abort). So where it is still off after that wait, it is waited
 * for too, as ML does after asking for Canon's menu (enter_menu_mode): before
 * the hold, so Canon has put its own screen up, and for 1 s at most. */
static void film_ui_open()
{
    NotifyBoxHide();
    if (lv) bmp_off();
    int on_before = DISPLAY_IS_ON, waited = 0;
    SetGUIRequestMode(GUIMODE_ML_MENU);
    int t0 = get_ms_clock(), landed = 0;
    for (int i = 0; i < 30; i++)
    {
        msleep(10);
        if (CURRENT_GUI_MODE == GUIMODE_ML_MENU) { landed = 1; break; }
    }
    msleep(landed ? 50 : 0);                    /* and a moment for its screen to settle */
    if (!DISPLAY_IS_ON)
    {
        int t1 = get_ms_clock();                /* by the clock: a sleep may take longer than asked */
        while (!DISPLAY_IS_ON && get_ms_clock() - t1 < 1000 &&
               !ui_abort && !ml_shutdown_requested && !get_halfshutter_pressed())
            msleep(10);
        waited = get_ms_clock() - t1;
        msleep(DISPLAY_IS_ON ? 50 : 0);
    }
    int on = DISPLAY_IS_ON;
    canon_gui_disable_front_buffer();
    CancelDateTimer();
#ifdef CONFIG_6D2
    /* 第一张菜单会完整覆盖 LCD。先清彩色层会把原厂页面露出来。 */
    if (lv) clrscr();
#else
    clrscr();
#endif
    bmp_on();
    ui_last_mode_poke = get_ms_clock();
    dbg("film os: open; Canon GUI mode %d (asked %d) after %d ms, hold %s; display %s before, %s at the hold (waited %d ms)",
        CURRENT_GUI_MODE, GUIMODE_ML_MENU, ui_last_mode_poke - t0, hold_given_up ? "given up" : "taken",
        on_before ? "on" : "off", on ? "on" : "off", waited);
}

static void film_ui_close()
{
    /* a page left at once (the shutter button, a Canon dialog) is still on
     * the screen: off it before Canon's palette comes back, or it shows in
     * Canon's colours while the GUI mode changes (#19). In LiveView bmp_off
     * hides it. */
    if (!lv) clrscr();
    palette_canon();
    if (lv) bmp_off();
    SetGUIRequestMode(0);
    msleep(100);
    /* back to the HUD or the plate: Canon's screen stays held, so it doesn't
     * show between ours (#19, #64). hud_step gives it back if ours doesn't
     * come; Canon's menu (AFTER_CANON_MENU) gets it now. */
    canon_handover = 0;
    if (HUD_HOLDS && hud_enabled && roll_loaded && DISPLAY_IS_ON && !film_movie_mode() && !(ui_after & AFTER_CANON_MENU))
    {
        canon_gui_disable_front_buffer();
        clrscr();
        canon_handover = 1;
        if (lv) bmp_on();
        return;
    }
    vram_shown = 0;
    canon_gui_enable_front_buffer(0);
    clrscr();
    redraw();
    if (lv) bmp_on();
}

static void screen_dim(int on);

/* frame times are kept while the film OS runs and logged when it closes:
 * writing the card in the middle of an animation would stall it */
static struct fos_stat stat_all;
#ifdef CONFIG_6D2
/* 仅 UI 任务持有。主画布分配完毕后再尝试申请，失败沿用原路径。 */
static uint32_t *lcd_frame;
static unsigned lcd_alloc_tried, lcd_staged, lcd_waits, lcd_misses;
#endif

static void ui_task(int open)
{
    keyq_in = keyq_out = 0;
#ifdef CONFIG_6D2
    film_retry = film_palette_dirty = 0;
    lcd_alloc_tried=lcd_staged=lcd_waits=lcd_misses=0;
    touch_reset();
#endif
    ui_abort = 0;
    ui_after = 0;
    ui_left_for = 0;
    film_ui_open();
    DBG_STATE("film os: open");
    memset(&stat_all, 0, sizeof(stat_all));

    int t0 = get_ms_clock();
    fos_ui_run(open);
    int ran = get_ms_clock() - t0, on = DISPLAY_IS_ON, gui = CURRENT_GUI_MODE;
    const char *why = ui_left_for ? ui_left_for : "by itself";

#ifdef CONFIG_6D2
    film_retry = film_palette_dirty = 0;
    uint32_t *released=lcd_frame;
    lcd_frame=0;
    fos_port_free(released);
#endif
    film_ui_close();
    ui_running = 0;
#ifdef CONFIG_6D2
    /* 退出后才写现有调试日志，只保留计数，不保存触摸坐标。 */
    if (touch_counts[0] || touch_counts[5])
        dbg("touch44 down=%d move=%d up6a=%d up6f=%d xy=%d two=%d",
            touch_counts[0],touch_counts[1],touch_counts[2],touch_counts[3],touch_counts[4],touch_counts[5]);
#endif
    hud_dirty = 1;
#ifdef CONFIG_6D2
    dbg("lcd44 staged=%d waits=%d fast=%d fallback=%d plate=%d", (int)lcd_staged, (int)lcd_waits,
        (int)fast_frames, (int)slow_frames, (int)plate_repairs);
#endif
    dbg("film os: left after %d ms: %s; display %s, Canon GUI mode %d", ran, why, on ? "on" : "off", gui);
    DBG_STATE("film os: closed");
    if (stat_all.frames)
    {
        struct fos_stat *s = &stat_all;
        /* the labels painted in the frames are their time too: a frame that read the card for one
         * is the one that stutters, so it is in the total, the rate and the worst. coarse: the
         * frames whose canisters were drawn coarse (the line fits dbg's 192 with five-figure counts) */
        int n = s->frames, total = s->draw_ms + s->paint_ms + s->present_ms + s->rest_ms;
        dbg("film os: %d frames in %d ms = %d/s; per frame %d ms draw (%d canisters) + %d label paint + %d present + %d rest, worst %d, open %d ms, quality %d, %d coarse",
            n, total, total ? n * 1000 / total : 0, s->draw_ms / n, s->cans_ms / n, s->paint_ms / n, s->present_ms / n,
            s->rest_ms / n, s->worst_ms, s->open_ms, fos_can_quality, s->coarse);
    }
    /* every label painted, the ones painted while the shelf rested too: what one costs on this camera */
    if (stat_all.labels)
        dbg("film os: %d labels painted in %d ms (%d ms of it in the frames)",
            stat_all.labels, stat_all.labels_ms, stat_all.paint_ms);

    if (ui_after & AFTER_APPLY)
    {
        apply_film(roll_film);
        expsim_due = 1;
        beep();
        film_capture_check();
    }
    if (dev_busy)
    {
        /* left in the middle of developing */
        dev_busy = 0;
        powersave_permit();
    }
    screen_dim(0);
    if (ui_after & AFTER_CANON_MENU)
        fake_simple_button(BGMT_MENU);
}

static void open_ui(int screen)
{
    if (ui_running)
        return;
    if (!fos_fonts_ready())
    {
#ifdef CONFIG_6D2
        zh_post(Z_FONT,0);
#else
        NotifyBox(5000, "Film OS: ML/DATA/" FOS_FONT_FILE " is missing");
#endif
        return;
    }
    ui_running = 1;
    /* the same priority as ML's own menu redraw: Canon's tasks still come
     * first, and the film OS rests between frames */
    task_create("film_os", 0x1a, 0x4000, ui_task, (void *) screen);
}

/* ---- what the film OS asks of the camera (see fos.h) */

int fos_port_ms()
{
    return get_ms_clock();
}

static void ui_overdrawn_check(int at_once);

/* A frame that is late already is not held back by a rest every time. The film OS asks for the least
 * there is then (1 ms), and the least msleep has is one of the camera's 10 ms ticks: on a moving shelf
 * that was 11 ms of every 74 (an EOS M's log: 48 drawing, 12 on the screen, 11 resting, 13 frames a
 * second). The tasks below ours wait for us to rest, so they still get their tick every REST_EVERY
 * ms; the ones above take the processor when they want it, rest or no rest. While a roll develops
 * every rest is kept: that goes on for minutes, and nothing is on the screen to stutter. */
#define REST_EVERY 200
static int rest_due(int ms, int now)
{
    static int rested_at = 0;
    if (ms <= 1 && !dev_busy && now - rested_at < REST_EVERY) return 0;
    rested_at = now;
    return 1;
}

void fos_port_sleep(int ms)
{
#ifdef CONFIG_6D2
    /* 刷新忙时合并多次改动，连最后一次停下来的画面也要补发。
     * 由 UI 循环取当前画布，不跨帧保留调用者指针，不阻塞快门。 */
    if (ui_running && !film_busy() && DISPLAY_IS_ON && !ui_abort && !ml_shutdown_requested)
    {
        if (film_retry) fos_ui_overdrawn(0, FOS_H);
        else if (film_palette_dirty) film_publish_palette();
    }
#endif
    if (rest_due(ms, get_ms_clock())) msleep(ms);
    int now = get_ms_clock();

    /* the Canon dialog under us times out unless poked (CONFIG_MENU_TIMEOUT_FIX) */
    if (lv && now - ui_last_mode_poke > 2000)
    {
        SetGUIRequestMode(GUIMODE_ML_MENU);
        ui_last_mode_poke = now;
    }
    /* other code (ML's powersave, clear overlays) may put Canon's palette
     * back: check one entry every frame, rewrite all of them now and then */
    static int last_wake = 0;
    if (dev_busy && now - last_wake > 5000)
    {
        idle_wakeup_reset_counters(-10);
        last_wake = now;
    }
#ifndef CONFIG_6D2
    uint32_t probe = shamem_read(LCD_Palette[3 * PALETTE_PROBE]);
    if ((probe && probe != palette_probe) || now - ui_last_palette > 1000)
    {
        palette_ours();
        ui_last_palette = now;
    }
#endif
    /* Canon can let go of the hold on its screen by itself (a dialog of its
     * own changing under us): take it again, and look for what it drew now;
     * not on a camera that never keeps it (#73, hold_again) */
    int let_go = !canon_gui_front_buffer_disabled() && hold_again("film os");
    ui_overdrawn_check(let_go);
}

int fos_port_key()
{
    if (keyq_out == keyq_in)
        return FK_NONE;
    int k = keyq[keyq_out];
    keyq_out = (keyq_out + 1) % KEYQ;
    return k;
}

int fos_port_abort()
{
    ui_left_for = ui_abort ? "shutter or REC button" : ml_shutdown_requested ? "power off" :
                  get_halfshutter_pressed() ? "half-press" : !DISPLAY_IS_ON ? "display off" : 0;
    if (ui_left_for)
        return 1;
    /* a Canon dialog took over (low battery, card door...): give the mode
     * request time to land, then let go if Canon keeps something else up */
    static int mismatch_since = 0;
    int now = get_ms_clock();
    if (CURRENT_GUI_MODE == GUIMODE_ML_MENU)
        mismatch_since = 0;
    else if (!mismatch_since)
        mismatch_since = now;
    else if (now - mismatch_since > 1500)
    {
        dbg("film os: Canon GUI mode %d, leaving", CURRENT_GUI_MODE);
        mismatch_since = 0;
        ui_left_for = "Canon's GUI mode";
        return 1;
    }
    return 0;
}

/* Canon drawing over our screen. On some DSLRs Canon keeps drawing its own
 * screen straight onto the one we show, with its buffer held or not: over
 * the top plate on the 50D, 500D, 550D, 600D and 6D (#43 #44 #64 #17), over
 * the film OS on the 60D (its exposure scale, #25 #49), the 550D (its
 * battery icon, #50) and the 600D (#64). Each row we put on the screen
 * leaves a sum of what it holds (the film OS's rows as they're presented,
 * the plate's as they're copied: the two never show at once, so they share
 * it). Every 50 ms half the rows are read back; once a row no longer
 * matches, all of them are, and the rows Canon drew on are put back at
 * once, from what we drew (the film OS's canvas, the plate's rows). If it
 * never matches for 2 s (Canon drawing all the time, or a camera that
 * doesn't read back what we wrote), the check rests for 5 s, then 10, up to
 * a minute, so it can't keep painting without end. The log counts how many
 * times it found Canon's drawing and says on which rows, every 50th time. */
static uint16_t shown_sum[FOS_H];        /* 16 bits a row: 1 KB less at boot, and a 1 in 65,536 miss */

static uint16_t row_sum(const uint8_t *row)
{
    const uint32_t *w = (const uint32_t *) row, *end = w + FOS_W / 4;
    uint32_t a = 0, b = 0;
    /* every other 4 pixels, four of them a turn: the same sum as one a turn, and a third fewer
     * instructions (the loop's own count and branch were as much as its work), on every row put on
     * the screen and on half the rows every 50 ms */
    for (; w + 8 <= end; w += 8)
    {
        a += w[0]; b += a;
        a += w[2]; b += a;
        a += w[4]; b += a;
        a += w[6]; b += a;
    }
    for (; w < end; w += 2) { a += w[0]; b += a; }
    uint32_t h = a ^ (b << 1);
    return (uint16_t) (h ^ (h >> 16));
}

struct overdraw_check { const char *what; int half, in_a_row, rest, resting_until, times; };

/* 1 if the buffer on the screen isn't the one we last drew in: Canon put
 * its other one in front (its screen, not ours, until we draw it there).
 * Logged, so a tester's log tells that apart from Canon drawing over ours;
 * not after Canon had its screen back (vram_shown 0), when flipping its
 * buffers is its own business. */
static int vram_moved(const uint8_t *vram)
{
    static int times = 0;
    if (vram == vram_shown) return 0;
    if (vram_shown && (times++ % 50 == 0 || (DBG_KEEP_WHILE_SAVING && canon_saving())))
        dbg("screen: Canon put its other buffer on the screen, %x -> %x (seen %d time%s so far)",
            (uint32_t) (uintptr_t) vram_shown, (uint32_t) (uintptr_t) vram, times, times == 1 ? "" : "s");
    vram_shown = vram;
    return 1;
}

/* how many rows of vram Canon has drawn over since their sums were taken:
 * the first and the last in *y0, *y1, each marked in stale (a bit a row)
 * if it is given */
static int overdrawn(struct overdraw_check *o, const uint8_t *vram, uint8_t *stale, int *y0, int *y1)
{
    int now = get_ms_clock();
    if (o->resting_until && now - o->resting_until < 0) return 0;
    o->resting_until = 0;
    o->half ^= 1;
    int y = o->half;
    for (; y < FOS_H; y += 2)
        if (row_sum(vram + y * BMPPITCH) != shown_sum[y])
            break;
    int n = 0;
    if (y < FOS_H)
        for (y = 0; y < FOS_H; y++)
            if (row_sum(vram + y * BMPPITCH) != shown_sum[y])
            {
                if (!n++) *y0 = y;
                *y1 = y;
                if (stale) stale[y >> 3] |= 1 << (y & 7);
            }
    if (!n)
    {
        o->in_a_row = 0;
        o->rest = 0;
        return 0;
    }
    if (++o->in_a_row > 40)
    {
        o->in_a_row = 0;
        o->rest = o->rest ? MIN(o->rest * 2, 60000) : 5000;
        o->resting_until = (now + o->rest) ? now + o->rest : 1;
        dbg("%s: drawn over for 2 s on end (rows %d-%d), not checking for %d s", o->what, *y0, *y1, o->rest / 1000);
        return 0;
    }
    if (o->times++ % 50 == 0 || (DBG_KEEP_WHILE_SAVING && canon_saving()))
        dbg("%s: Canon drew over rows %d-%d (%d of them), put back; seen %d time%s so far, logged every 50th",
            o->what, *y0, *y1, n, o->times, o->times == 1 ? "" : "s");
    return n;
}

/* 6D2 屏幕是 32 位图层。界面和行校验必须使用同一块 8 位索引画布，
 * 由魔灯的刷新任务负责颜色转换。bmp_vram() 已包含可视区偏移。 */
static inline uint8_t *film_canvas(void)
{
#ifdef CONFIG_6D2
    _Static_assert(FOS_W == 720 && FOS_H == 480 && BMPPITCH == 960, "6D2 LCD");
    uint8_t *p = bmp_vram();
    /* 核心把偏移量加到画布基址上，分配失败时也可能返回偏移量本身。 */
    return (uintptr_t)p > BMP_HDMI_OFFSET ? p : NULL;
#else
    return bmp_vram_real();
#endif
}

static inline void film_request_refresh(void)
{
#ifdef CONFIG_6D2
    __asm__ volatile(".arch armv7-a\n dmb ish\n .arch armv5te" ::: "memory");
    __atomic_store_n(&ml_refresh_display_needed, 1, __ATOMIC_RELAXED);
#endif
}

/* 6D2 禁用斑马纹时，普通刷新跳过透明像素。仅在撤下拍摄信息时
 * 调用魔灯自身的图层清除接口，再由索引画布还原保留的内容。 */
static void film_hud_removed(void)
{
#ifdef CONFIG_6D2
    if (DISPLAY_IS_ON) rgba_buffer_clear();
    film_request_refresh();
#endif
}

#ifdef CONFIG_6D2
/* 6D2 与佳能共用同一张 RGBA 图层。只走已有魔灯接口，屏幕几何不符、
 * 忙或未就绪时回到核心。仅在任务上下文调用，绝不在按键回调中合成。 */
extern int XimrExe(void *);
extern struct semaphore *winsys_sem;
static inline uint32_t *film_rgb(void)
{
    struct MARV *m = rgb_vram_info;
    if (!m || m->width != BMPPITCH || m->height != 540 || !m->bitmap_data ||
        ((uintptr_t)m->bitmap_data & 3)) return 0;
    return (uint32_t *)m->bitmap_data + BMP_HDMI_OFFSET;
}
static void film_rgb_ready(void)
{
    if (!rgb_ready)
    {
        for (int i=0; i<256; i++) rgb_cache[i] = indexed2rgb(i);
        rgb_ready = 1;
    }
}
static int plate_allowed(void)
{
    return !ui_running && !lv && !ml_shutdown_requested && DISPLAY_IS_ON &&
           !get_halfshutter_pressed() && !film_movie_mode() && display_idle();
}
static int __attribute__((noinline)) lcd_send(int plate)
{
    uint8_t *v = film_canvas();
    struct semaphore *sem = winsys_sem;
    if (!v || !sem || !film_rgb() || !DISPLAY_IS_ON || ml_shutdown_requested ||
        film_busy() || (plate ? !plate_allowed() : !ui_running || ui_abort)) return 0;
    film_rgb_ready();
    int fill = zebra_should_run();
    /* 在锁外准备完整的不透明菜单帧。不要在持锁期间转换 34 万个像素。
     * UI 任务独占暂存区。取景器、实时取景和照片保留各自的透明处理。 */
    uint32_t *frame=plate ? 0 : lcd_frame;
    if (frame)
    {
        uint32_t coverage=0xffffffffu;
        for (int y=0; y<FOS_H; y++)
        {
            const uint8_t *row=v+y*BMPPITCH;
            uint32_t *out=frame+y*FOS_W;
            for (int x=0; x<FOS_W; x++)
            {
                uint32_t c=rgb_cache[row[x]];
                coverage &= c;
                out[x]=c;
            }
        }
        if (!fill && !(coverage & 0xff000000u)) frame=0;
    }
    if (take_semaphore_now(sem))
    {
        /* 避免刚撞上佳能绘制就立即启动另一条逐行刷新路径。
         * 两次短暂冲突只补最新帧，长期不可用时仍可退回核心。 */
        if (!plate && frame)
        {
            lcd_waits++;
            if (++lcd_misses <= 2) return -1;
        }
        return 0;
    }
    uint32_t *dst = film_rgb();
    if (!dst || film_busy() || !DISPLAY_IS_ON || ml_shutdown_requested ||
        (plate ? ui_running || lv : !ui_running || ui_abort))
    {
        give_semaphore(sem);
        return 0;
    }
    if (frame)
    {
        for (int y=0; y<FOS_H; y++)
            memcpy(dst+y*BMPPITCH, frame+y*FOS_W, FOS_W*sizeof(*frame));
        lcd_staged++;
    }
    else for (int y=0; y<FOS_H; y++)
    {
        const uint8_t *row=v+y*BMPPITCH;
        uint32_t *out=dst+y*BMPPITCH;
        for (int x=0; x<FOS_W; x++)
        {
            uint32_t c=rgb_cache[row[x]];
            if (c || fill) out[x]=c;
        }
    }
    __asm__ volatile(".arch armv7-a\n dmb ish\n .arch armv5te" ::: "memory");
    XimrExe((void *)XIMR_CONTEXT);
    give_semaphore(sem);
    fast_frames++;
    return 1;
}
static void lcd_present(int plate)
{
    int sent=lcd_send(plate);
    if (sent<0) { film_retry=1; return; }
    if (!plate) lcd_misses=0;
    if (sent) return;
    if (ml_shutdown_requested || !DISPLAY_IS_ON || (plate ? !plate_allowed() : ui_abort)) return;
    slow_frames++;
    film_request_refresh();
}
/* 检测原厂参数栏是否重画，仅读取采样点，不反复重算整页。
 * 按键处理器不拦截曝光拨轮，菜单、回放和半按立即让出。 */
static int __attribute__((noinline)) lcd_repair(void)
{
    if (!plate_allowed() || film_busy()) return 0;
    static unsigned repaired_at;
    unsigned tick = get_ms_clock();
    if (repaired_at && tick-repaired_at<160 && (!wheel_ms || tick-wheel_ms>=480)) return 0;
    uint8_t *src = film_canvas();
    volatile uint32_t *rgb = film_rgb();
    if (!src) return 0;
    if (!rgb)
    {
        /* 机身不报告常规图层尺寸时只通过原刷新任务恢复。 */
        static unsigned last, stamp;
        unsigned now=get_ms_clock();
        if (wheel_ms && now-wheel_ms<450 && (stamp!=wheel_ms || now-last>=100))
        {
            stamp=wheel_ms; last=now;
            film_request_refresh();
            return 1;
        }
        return 0;
    }
    film_rgb_ready();
    int bad = 0;
    for (int y=12; y<FOS_H; y+=32)
        for (int x=12; x<FOS_W; x+=44)
        {
            int i=y*BMPPITCH+x;
            uint32_t c=rgb_cache[src[i]];
            if (c && c!=rgb[i] && ++bad>=3)
            {
                if (!plate_allowed() || film_busy()) return 0;
                lcd_present(1);
                repaired_at=tick;
                plate_repairs++;
                return 1;
            }
        }
    return 0;
}
#endif

static void ui_overdrawn_check(int at_once)
{
    static struct overdraw_check check = { .what = "film os" };
    static int last = 0;
    int now = get_ms_clock();
    if (now - last < 50 && !at_once) return;
    last = now;
    uint8_t *vram = film_canvas();
    if (!vram || !DISPLAY_IS_ON) return;
    int y0, y1;
    if (vram_moved(vram))
    {
        /* all of ours into the buffer now in front; not again within 300 ms,
         * so a camera flipping its buffers every frame (the 100D on 0.1.6,
         * #73) leaves the film OS time for its buttons */
        static int moved_at = 0;
        if (now - moved_at > 300)
        {
            moved_at = now ? now : 1;
            fos_ui_overdrawn(0, FOS_H);
        }
    }
    else if (overdrawn(&check, vram, 0, &y0, &y1))
        fos_ui_overdrawn(y0, y1 + 1);
}

void fos_port_present(const uint8_t *rows, int pitch, int y0, int y1)
{
    uint8_t *vram = film_canvas();
    if (!vram || !DISPLAY_IS_ON)
        return;
    y0 = COERCE(y0, 0, FOS_H);
    y1 = COERCE(y1, y0, FOS_H);
#ifdef CONFIG_6D2
    if (y0 == y1) return;
    if (ui_running)
    {
        if (film_busy() || (film_retry && (y0 != 0 || y1 != FOS_H)))
        {
            film_retry = 1;
            return;
        }
        film_retry = 0;
    }
#endif
    for (int y = y0; y < y1; y++)
    {
        memcpy(vram + y * BMPPITCH, rows + (y - y0) * pitch, FOS_W);
        shown_sum[y] = row_sum(vram + y * BMPPITCH);
    }
#ifdef CONFIG_6D2
    if (ui_running && film_palette_dirty)
    {
        film_publish_palette();
        return;
    }
#endif
#ifdef CONFIG_6D2
    if (ui_running && !photo_mode && !lv)
    {
        if (!lcd_alloc_tried && film_rgb() && winsys_sem && !ui_abort && !ml_shutdown_requested)
        {
            lcd_alloc_tried=1;
            lcd_frame=fos_port_alloc(FOS_W*FOS_H*sizeof(*lcd_frame));
        }
        lcd_present(0);
        return;
    }
#endif
    film_request_refresh();
}

void fos_port_palette()
{
#ifndef CONFIG_6D2
    /* once: Canon's own entries, to check the colour conversion against */
    static int logged = 0;
    if (!logged && debug_log)
    {
        logged = 1;
        dbg("canon palette 1-7: %08x %08x %08x %08x %08x %08x %08x",
            LCD_Palette[3 * 1 + 2], LCD_Palette[3 * 2 + 2], LCD_Palette[3 * 3 + 2], LCD_Palette[3 * 4 + 2],
            LCD_Palette[3 * 5 + 2], LCD_Palette[3 * 6 + 2], LCD_Palette[3 * 7 + 2]);
        dbg("canon palette 8-15: %08x %08x %08x %08x %08x %08x %08x %08x",
            LCD_Palette[3 * 8 + 2], LCD_Palette[3 * 9 + 2], LCD_Palette[3 * 10 + 2], LCD_Palette[3 * 11 + 2],
            LCD_Palette[3 * 12 + 2], LCD_Palette[3 * 13 + 2], LCD_Palette[3 * 14 + 2], LCD_Palette[3 * 15 + 2]);
    }
#endif
    photo_mode = 0;
    palette_ours();
    ui_last_palette = get_ms_clock();
}

void fos_port_photo(const uint8_t (*pal)[3], int n, int k)
{
    photo_n = COERCE(n, 0, FOS_PRINT_COLOURS);
    memcpy(photo_pal, pal, photo_n * 3);
    photo_k = COERCE(k, 0, 256);
    photo_mode = 1;
    palette_ours();
    ui_last_palette = get_ms_clock();
}

void fos_port_log(const char *msg)
{
    dbg("%s", msg);
}

int fos_port_dev_cap()
{
    return 0;
}

/* ---- the card */

const char *fos_port_card()
{
    static char root[8];
    snprintf(root, sizeof(root), "%s:/", get_shooting_card()->drive_letter);
    return root;
}

/* how long the card takes, so a log tells the card's part of a develop from the CPU's: the reads, the
 * seeks and the writes since the last line, said when a file closes once the reads have come to a
 * megabyte (a RAW file) or the writes to a quarter of one (a print's JPEG).  The read's time is in
 * two parts, the card's own and the copy out of the buffer Canon's DMA fills. */
static int read_bytes, read_calls, seek_calls, write_bytes, write_calls;
static uint64_t read_us, copy_us, seek_us, write_us;

void *fos_port_open(const char *path, int write)
{
    /* the path names its card; fos_lab looks on the other one itself */
    if (!path || !*path) return 0;
    return write ? FIO_CreateFile(path) : FIO_OpenFile(path, O_RDONLY | O_SYNC);
}

/* Canon reads files by DMA: into memory the CPU caches, it goes through
 * an uncached buffer. Taken at start (card_buffer), while there is memory
 * for it: on a 5D Mark II, asked for only when the darkroom first read a
 * roll's log, it wasn't there, and every read came back empty (#10). */
#ifdef FEATURE_FILMOS_CORE
#define BOUNCE (256 * 1024)     /* a RAW chunk (192 KB, fos_dev.c) in one read; a quarter of it if there is no room */
#else
#define BOUNCE (64 * 1024)
#endif
static uint8_t *bounce = 0;
static int bounce_size = 0;

static int card_buffer()
{
    for (int size = BOUNCE; !bounce && size >= 4096; size /= 4)
    {
        bounce = fio_malloc(size);
        if (bounce) bounce_size = size;
        else dbg("read: no %d-byte buffer for card reads", size);
    }
    return bounce != 0;
}

static int card_read(void *f, void *buf, int size);

int fos_port_read(void *f, void *buf, int size)
{
    int got = card_read(f, buf, size);
    if (got > 0) read_bytes += got;
    read_calls++;
    return got;
}

static int card_read(void *f, void *buf, int size)
{
    if (buf != CACHEABLE(buf))
    {
        uint64_t t0 = get_us_clock();
        int got = FIO_ReadFile(f, buf, size);
        read_us += get_us_clock() - t0;
        return got;
    }
    if (!card_buffer()) return -1;
    int done = 0;
    while (done < size)
    {
        int n = MIN(size - done, bounce_size);
        uint64_t t0 = get_us_clock();
        int got = FIO_ReadFile(f, UNCACHEABLE(bounce), n);
        uint64_t t1 = get_us_clock();
        read_us += t1 - t0;
        if (got <= 0) break;
        /* in words whatever buf's alignment: memcpy would read the uncached buffer a byte at a time */
        fos_wcopy((uint8_t *) buf + done, UNCACHEABLE(bounce), got);
        copy_us += get_us_clock() - t1;
        done += got;
        if (got < n) break;
    }
    return done;
}

int fos_port_write(void *f, const void *buf, int size)
{
    uint64_t t0 = get_us_clock();
    int put = FIO_WriteFile(f, buf, size);
    write_us += get_us_clock() - t0;
    if (put > 0) write_bytes += put;
    write_calls++;
    return put;
}

int fos_port_seek(void *f, int offset)
{
    uint64_t t0 = get_us_clock();
    int at = FIO_SeekSkipFile(f, offset, SEEK_SET);
    seek_us += get_us_clock() - t0;
    seek_calls++;
    return at == offset ? 0 : -1;
}

void fos_port_close(void *f)
{
    if (f) FIO_CloseFile(f);
    if (read_bytes >= 1024 * 1024)
    {
        int ms = (int) (read_us / 1000), all = (int) ((read_us + copy_us + seek_us) / 1000);
        dbg("card: %d KB read in %d ms: card %d ms in %d reads (%d KB/s), copy %d ms, %d seeks %d ms",
            read_bytes / 1024, all, ms, read_calls, ms > 0 ? (int) ((int64_t) read_bytes / ms * 1000 / 1024) : 0,
            (int) (copy_us / 1000), seek_calls, (int) (seek_us / 1000));
        read_bytes = read_calls = seek_calls = 0;
        read_us = copy_us = seek_us = 0;
    }
    if (write_bytes >= 256 * 1024)
    {
        int ms = (int) (write_us / 1000);
        dbg("card: %d KB written in %d ms, %d writes (%d KB/s)", write_bytes / 1024, ms, write_calls,
            ms > 0 ? (int) ((int64_t) write_bytes / ms * 1000 / 1024) : 0);
        write_bytes = write_calls = 0;
        write_us = 0;
    }
}

/* FOS_TRY_LJDEC: off in every build.  The first camera test of this (EOS M 2.0.2, 2026-12-19) stopped
 * the darkroom at the first frame: the log ends at the frame's "dev: ... raw" line with none of the
 * lines below, the film OS no longer answered its keys, and the camera had to be switched off.  So one
 * of the steps before the first line never came back; each now says so before it starts, for a build
 * made on purpose to find which.  No build registers it until that is known and put right. */
#if defined(FEATURE_FILMOS_CORE) && defined(FOS_TRY_LJDEC)
/* Canon's own lossless JPEG decoder, a test of M-Film Core on the EOS M 2.0.2: the engine that wrote
 * the CR2 can read it back, which ML's mlv_play and pic_view already do for lossless MLV and DNG
 * frames (modules/silent/lossless.c, the addresses there).  The darkroom asks for it on the first two
 * frames it develops after the camera starts, at 14 and then 16 bits, and compares what it wrote with
 * its own decode as that goes along; the print is still made from its own decode.  Nothing here waits
 * forever: a decode that has not finished in 10 s is left alone, its memory with it, and not asked for
 * again until the camera restarts. */
#include <exmem.h>
#include <raw.h>

struct ljdec_args
{
    void *address;
    int depth_type;
    int is_not_16bpp;
    int x_2;
    int x_1;
    int x_mul;
    int y_2;
    int ysize_raw;
    int y_mul;
};

static void (*ljdec_setup)(struct ljdec_args *args, void (*read_cbr)(int *), void (*done_cbr)(int *), int *ctx, int *a5);
static void (*ljdec_start)(struct memSuite *src);
static void (*ljdec_cleanup)(void);
static struct semaphore *ljdec_sem;
static int ljdec_off;                       /* no decoder, or one that did not finish */
static struct memSuite *ljdec_dst;
static const uint8_t *ljdec_out;
static int ljdec_bpp;

static void ljdec_done(int *ctx) { (void) ctx; give_semaphore(ljdec_sem); }
static void ljdec_read(int *ctx) { (void) ctx; }

/* a suite of one block of size bytes: shoot memory, or one of the RAW buffers if that is too broken up */
static struct memSuite *ljdec_block(int size, int *srm)
{
    *srm = 0;
    struct memSuite *m = shoot_malloc_suite_contig(size);
    if (m) return m;
    m = srm_malloc_suite(1);
    if (m && (int) GetSizeOfMemoryChunk(GetFirstChunkFromSuite(m)) >= size) { *srm = 1; return m; }
    if (m) srm_free_suite(m);
    return 0;
}

static int ljdec_dst_srm;

static int ljdec_decode(const char *path, int off, int len, int w, int h, int bpp, int *read_ms_out, int *dec_ms)
{
    if (ljdec_off || ljdec_dst || len <= 0 || w <= 0 || h <= 0 || (w & 7)) return -1;
    if (!ljdec_setup)
    {
        if (!is_camera("EOSM", "2.0.2")) { ljdec_off = 1; return -1; }
        ljdec_setup   = (void *) 0xFF42DBD0;
        ljdec_start   = (void *) 0xFF42DC98;
        ljdec_cleanup = (void *) 0xFF42DDFC;
        ljdec_sem = create_named_semaphore("fos_ljdec", SEM_CREATE_LOCKED);
        if (!ljdec_sem) { ljdec_off = 1; return -1; }
    }
    int out_size = bpp == 16 ? w * h * 2 : w * h * 14 / 8;
    int src_srm = 0;
    int t0 = get_ms_clock();
    dbg("ljpeg: asking for a %d KB block for the RAW strip", len / 1024);
    struct memSuite *src = ljdec_block(len, &src_srm);
    if (!src) { dbg("ljpeg: no %d KB block for the RAW strip", len / 1024); return -1; }
    dbg("ljpeg: got it (%s); asking for a %d KB block for the decoded frame", src_srm ? "a RAW buffer" : "shoot memory", out_size / 1024);
    struct memSuite *dst = ljdec_block(out_size, &ljdec_dst_srm);
    if (!dst)
    {
        dbg("ljpeg: no %d KB block for the decoded frame", out_size / 1024);
        if (src_srm) srm_free_suite(src); else shoot_free_suite(src);
        return -1;
    }
    void *in = GetMemoryAddressOfMemoryChunk(GetFirstChunkFromSuite(src));
    void *out = GetMemoryAddressOfMemoryChunk(GetFirstChunkFromSuite(dst));
    int got = -1;
    dbg("ljpeg: got it (%s); reading the strip to %x, the frame goes to %x", ljdec_dst_srm ? "a RAW buffer" : "shoot memory", in, out);
    FILE *f = FIO_OpenFile(path, O_RDONLY | O_SYNC);
    if (f)
    {
        if (FIO_SeekSkipFile(f, off, SEEK_SET) == off) got = FIO_ReadFile(f, in, len);
        FIO_CloseFile(f);
    }
    int t1 = get_ms_clock();
    if (got != len)
    {
        dbg("ljpeg: read %d of %d bytes", got, len);
        if (src_srm) srm_free_suite(src); else shoot_free_suite(src);
        if (ljdec_dst_srm) srm_free_suite(dst); else shoot_free_suite(dst);
        return -1;
    }
    struct ljdec_args a;
    memset(&a, 0, sizeof(a));
    a.address = out;
    a.depth_type = 4;
    a.is_not_16bpp = bpp == 16 ? 0 : 1;
    a.x_1 = w;
    a.ysize_raw = h;
    int ctx = 0;
    dbg("ljpeg: read; setting Canon's decoder up");
    ljdec_setup(&a, ljdec_read, ljdec_done, &ctx, &ctx);
    dbg("ljpeg: set up; starting it");
    ljdec_start(src);
    dbg("ljpeg: started; waiting for it");
    if (take_semaphore(ljdec_sem, 10000) != 0)
    {
        /* still running, or never started: its memory may still be written, so it is not given back */
        ljdec_off = 1;
        dbg("ljpeg: Canon's decoder did not finish in 10 s (%d bits); not asked again", bpp);
        return -1;
    }
    ljdec_cleanup();
    if (src_srm) srm_free_suite(src); else shoot_free_suite(src);
    int t2 = get_ms_clock();
    dbg("ljpeg: %d KB strip read in %d ms, Canon's decoder %d ms, %d x %d at %d bits", len / 1024, t1 - t0, t2 - t1, w, h, bpp);
    ljdec_dst = dst;
    ljdec_out = out;
    ljdec_bpp = bpp;
    *read_ms_out = t1 - t0;
    *dec_ms = t2 - t1;
    return 0;
}

/* sample i of what the decoder wrote, in memory order: 16 bits, or Canon's 14 packed 8 to 14 bytes */
static int ljdec_px(int i)
{
    if (!ljdec_out || i < 0) return -1;
    if (ljdec_bpp == 16) return ((const uint16_t *) ljdec_out)[i];
    const struct raw_pixblock *p = (const struct raw_pixblock *) (ljdec_out + (i >> 3) * 14);
    switch (i & 7)
    {
        case 0: return p->a;
        case 1: return p->b_lo | (p->b_hi << 12);
        case 2: return p->c_lo | (p->c_hi << 10);
        case 3: return p->d_lo | (p->d_hi << 8);
        case 4: return p->e_lo | (p->e_hi << 6);
        case 5: return p->f_lo | (p->f_hi << 4);
        case 6: return p->g_lo | (p->g_hi << 2);
        default: return p->h;
    }
}

static void ljdec_release(void)
{
    if (ljdec_dst)
    {
        if (ljdec_dst_srm) srm_free_suite(ljdec_dst); else shoot_free_suite(ljdec_dst);
    }
    ljdec_dst = 0;
    ljdec_out = 0;
}

static const struct fos_hwdec ljdec = { ljdec_decode, ljdec_px, ljdec_release };
#endif

/* A DCIM folder holds up to 9999 frames; a folder whose entries go round in
 * a circle (a card damaged by a power cut) would keep the film OS listing it
 * for ever, so it stops well past that (#266) */
#define LIST_MAX 20000
static int listed_size;

int fos_port_list(const char *dir, int (*fn)(void *ctx, const char *name, int is_dir), void *ctx)
{
    char path[FIO_MAX_PATH_LENGTH];
    int len = snprintf(path, sizeof(path), "%s", dir);
    if (len > 0 && len < (int) sizeof(path) - 1 && path[len - 1] != '/') strcat(path, "/");
    struct fio_file file;
    struct fio_dirent *d = FIO_FindFirstEx(path, &file);
    if (IS_ERROR(d)) return -1;
    int n = 0, seen = 0;
    do
    {
        if (++seen > LIST_MAX)
        {
            dbg("list: %s has more than %d entries, stopped there", dir, LIST_MAX);
            break;
        }
        if (file.name[0] == '.') continue;
        n++;
        listed_size = (file.mode & ATTR_DIRECTORY) ? 0 : (int) file.size;
        if (!fn(ctx, file.name, (file.mode & ATTR_DIRECTORY) != 0)) break;
    }
    while (FIO_FindNextEx(d, &file) == 0);
    FIO_FindClose(d);
    return n;
}

int fos_port_listed_size()
{
    return listed_size;
}

int fos_port_size(const char *path)
{
    uint32_t size = 0;
    if (!path || !*path || FIO_GetFileSize(path, &size) != 0) return -1;
    return (int) size;
}

int fos_port_mkdir(const char *path)
{
    if (!path || !*path) return -1;
    if (is_dir(path)) return 0;

    char sub[FIO_MAX_PATH_LENGTH];
    int len = snprintf(sub, sizeof(sub), "%s", path);
    if (len <= 0 || len >= (int) sizeof(sub)) return -1;

    /* Strip trailing slashes */
    while (len > 0 && (sub[len - 1] == '/' || sub[len - 1] == '\\'))
    {
        sub[--len] = 0;
    }

    /* Create parent directories recursively */
    for (char *p = sub + 1; *p; p++)
    {
        if (*p == '/' || *p == '\\')
        {
            char c = *p;
            *p = 0;
            if (p - sub > 2 || (p - sub == 2 && sub[1] != ':'))
            {
                if (!is_dir(sub))
                {
                    FIO_CreateDirectory(sub);
                }
            }
            *p = c;
        }
    }
    FIO_CreateDirectory(sub);
    return is_dir(sub) ? 0 : -1;
}

/* Canon's FIO_RemoveFile, for a file or an empty folder. Whether it takes a
 * folder on every camera isn't known, so what counts is that the path is
 * gone afterwards, as a folder and as a file. */
int fos_port_remove(const char *path)
{
    FIO_RemoveFile(path);
    if (is_dir(path)) return -1;
    FILE *f = FIO_OpenFile(path, O_RDONLY | O_SYNC);
    if (f) FIO_CloseFile(f);
    return f ? -1 : 0;
}

void *fos_port_alloc(int size)
{
    void *p = tmp_malloc(size);
#ifdef CONFIG_6D2
    /* 资源紧张时优先让出额外缓冲，给样片和暗房使用。 */
    if (!p && lcd_frame && ui_running && lcd_alloc_tried)
    {
        uint32_t *released=lcd_frame;
        lcd_frame=0;
        free(released);
        p=tmp_malloc(size);
    }
#endif
    if (!p) dbg("alloc: %d bytes failed", size);
    return p;
}

void fos_port_free(void *p)
{
    if (p) free(p);
}

/* memory that stays, for the chosen language's file: cached, as the fonts' is */
void *fos_port_keep(int size)
{
    void *p = malloc(size);
    if (!p) dbg("keep: %d bytes failed", size);
    return p;
}

void fos_port_unkeep(void *p)
{
    if (p) free(p);
}

void fos_port_roll(struct fos_roll *r)
{
    if (roll_loaded && !recent_valid)
    {
        update_log_path();
        read_back_log();
    }
    memset(r, 0, sizeof(*r));
    r->loaded = roll_loaded;
    r->number = roll_number;
    r->film = COERCE(roll_film, 0, fos_nfilms - 1);
    r->exposures = roll_exposures;
    r->shot = frames_shot;
    r->need_wind = need_wind;
    snprintf(r->loaded_at, sizeof(r->loaded_at), "%s", loaded_at);
    r->nrecent = nrecent;
    for (int i = 0; i < nrecent && i < FOS_RECENT; i++)
    {
        r->recent[i].no = recent[i].no;
        memcpy(r->recent[i].time, recent[i].time, sizeof(r->recent[i].time));
        memcpy(r->recent[i].fstop, recent[i].fstop, sizeof(r->recent[i].fstop));
    }
}

/* Screen orientation on the swivel screens (60D, 600D, 650D, 700D, 70D, #49).
 * Canon turns the whole screen, its own and ours, by the hinge's switch. A
 * broken switch leaves it the wrong way round, and Canon's menu has nothing
 * to set it by hand; ML's Display menu does it once, until the switch says
 * otherwise. With an orientation set here, Canon's NormalDisplay /
 * ReverseDisplay / MirrorDisplay put it back whenever the camera changes it
 * (Canon's 0 normal, 1 reverse, 2 mirror, as in ML's display_orientation_toggle).
 * Back on Auto, the screen goes back to the way Canon last turned it. */
#if defined(CONFIG_VARIANGLE_DISPLAY) && defined(DISPLAY_ORIENTATION)
#define CAN_FLIP 1
extern void NormalDisplay();
extern void ReverseDisplay();
extern void MirrorDisplay();

static void flip_to(int o)
{
    if (o == 0) NormalDisplay();
    else if (o == 1) ReverseDisplay();
    else MirrorDisplay();
}

static void flip_step(int now_please)
{
    static int canon_had = -1, we_set = -1, last = 0, times = 0;
    if (!DISPLAY_IS_ON) return;
    int o = DISPLAY_ORIENTATION;
    if (o < 0 || o > 2) return;
    if (!scr_flip)
    {
        /* back to Auto: the way Canon last turned it */
        if (canon_had >= 0 && o != canon_had) flip_to(canon_had);
        canon_had = we_set = -1;
        return;
    }
    int want = COERCE(scr_flip - 1, 0, 2);
    if (o == want) return;
    int now = get_ms_clock();
    if (!now_please && last && now - last < 300) return;   /* give Canon's change time to land */
    last = now ? now : 1;
    /* not the way we last set it: Canon turned it, and that is the hinge's
     * latest word (the first time, its word from before). Auto goes back to that */
    if (o != we_set) canon_had = o;
    if (times++ < 20) dbg("screen: orientation %d (Canon's %d), set %d", o, canon_had, want);
    we_set = want;
    flip_to(want);
}
#else
#define CAN_FLIP 0
static void flip_step(int now_please) { (void) now_please; }
#endif

static int *setting_var(int s)
{
    switch (s)
    {
        case FS_HUD:        return &hud_enabled;
        case FS_LEDS:       return &leds_on_half;
        case FS_FOCUS:      return &focus_screen;
        case FS_WIND:       return &wind_mode;
        case FS_APKEYS:     return &aperture_keys;
        case FS_LENS_WIDE:  return &lens_widest;
        case FS_FSTOP:      return &manual_fstop;
        case FS_STARTUP:    return &startup_picker;
        case FS_PLAYLOCK:   return &play_lock;
        case FS_BOOTANIM:   return &boot_anim;
        case FS_DEBUG:      return &debug_log;
        case FS_MODE:       return &film_mode;
        case FS_FILM:       return &film_sel;
        case FS_EXP:        return &exp_sel;
        case FS_SCR_STD:    return &scr_std;
        case FS_SCR_SAT:    return &scr_sat;
        case FS_SCR_WARM:   return &scr_warm;
        case FS_SCR_BRIGHT: return &scr_bright;
        case FS_SCR_FLIP:   return &scr_flip;
        case FS_EXPSIM:     return &expsim_set;
        case FS_HUD_STYLE:  return &hud_style;
        case FS_HUD_BATT:   return &hud_batt;
        case FS_SIZE:       return &print_size;
        case FS_STAMP:      return &date_stamp;
        case FS_RECENT:     return &recent_films;
        case FS_ISO_LOCK:   return &iso_lock;
        case FS_FAV:        return &fav_films;
        case FS_FAV2:       return &fav_fifth;
        case FS_FADE:       return &page_fade;
        case FS_CANON_OFF:  return &canon_hidden;
        case FS_LANG:       return &lang_set;
    }
    return 0;
}

/* The language of Canon's own menu, for Settings > Language: Auto. Canon keeps it in a property that
 * Magic Lantern names and nothing in it reads; which number is which language is not known yet, so
 * this only writes the number in the log (the handler is heard only in a build whose film OS is in
 * autoexec.bin), and Auto is English until the numbers are. */
#ifdef FEATURE_FILMOS_CORE
static int canon_lang = -1;
PROP_HANDLER(PROP_LANGUAGE)
{
    canon_lang = buf[0];
}
#else
#define canon_lang (-1)
#endif

static int cam_lang()
{
    static int said = -2;
    if (canon_lang != said)
    {
        said = canon_lang;
        dbg("language: Canon's menu language is %d", canon_lang);
    }
#ifdef CONFIG_6D2
    /* R4.4 实验卡默认简体中文，手动选择的语言仍优先。 */
    return FOS_LANG_ZHCN;
#else
    return -1;
#endif
}

int fos_port_get(int s)
{
    int *v = setting_var(s);
    if (s == FS_FSTOP) return current_fstop();
    if (s == FS_SCR_FLIP && !CAN_FLIP) return -1;
    if (s == FS_EXPSIM) return expsim_get();
    if (s == FS_FLASH) return flash_get();
    if (s == FS_CAM_LANG) return cam_lang();
    if (s == FS_CAF) return is_continuous_af() ? 1 : 0;
#ifndef CONFIG_PROP_REQUEST_CHANGE
    if (s == FS_ISO_LOCK) return -1;                    /* the 1300D: Magic Lantern can't set the ISO */
#endif
    if (s == FS_WIND) return wind_mode ? 1 : 0;
    if (s == FS_HUD_STYLE) return COERCE(hud_style, 0, FOS_HUD_STYLES - 1);
    if (s == FS_SIZE) return COERCE(print_size, 0, FOS_SIZES - 1);
    if (s == FS_CANON_OFF && !FOS_LV_ONLY) return -1;   /* a DSLR always holds Canon's screen under ours */
    return v ? *v : 0;
}

void fos_port_set(int s, int value)
{
    int *v = setting_var(s);
    if (v) *v = value;
    hud_dirty = 1;
    if (s == FS_SCR_FLIP) flip_step(1);
    if (s == FS_EXPSIM) expsim_due = 1;
    if (s == FS_FLASH) flash_due = value ? 1 : 0;
    /* screen colour: the whole film OS changes at once */
    if (s == FS_SCR_STD || s == FS_SCR_SAT || s == FS_SCR_WARM || s == FS_SCR_BRIGHT)
    {
        palette_ours();
        ui_last_palette = get_ms_clock();
    }
}

/* The screen's backlight to its lowest while the darkroom works by itself
 * (INFO on the developing screen), as Magic Lantern's own power saving dims
 * it in LiveView. It is Canon's LCD brightness setting, which the camera
 * keeps: so what it was goes into a file on the card before it is turned
 * down, and comes back when the film OS closes or, had the camera lost
 * power meanwhile (a battery run flat by a long roll), when it next starts. */
#define DIM_FILE "ML/SETTINGS/FILMDIM.BIN"
static int dim_saved = 0;               /* the brightness from before, 0: not dimmed */

static void screen_dim(int on)
{
    if (on && !dim_saved && backlight_level > 1)
    {
        uint8_t level = (uint8_t) backlight_level;
        FILE *f = FIO_CreateFile(DIM_FILE);
        if (!f) return;                 /* nowhere to keep it: not dimmed */
        FIO_WriteFile(f, &level, 1);
        FIO_CloseFile(f);
        dim_saved = level;
        set_backlight_level(1);
        dbg("screen: dimmed from %d", dim_saved);
    }
    else if (!on && dim_saved)
    {
        set_backlight_level(COERCE(dim_saved, 1, 7));
        FIO_RemoveFile(DIM_FILE);
        dbg("screen: brightness back to %d", dim_saved);
        dim_saved = 0;
    }
}

/* at start: the camera went off dimmed */
static void screen_dim_recover()
{
    int size = 0;
    uint8_t *level = (uint8_t *) read_entire_file(DIM_FILE, &size);
    if (!level) return;
    if (size >= 1 && level[0] >= 2 && level[0] <= 7) dim_saved = level[0];
    fio_free(level);
    if (dim_saved) screen_dim(0);
    else FIO_RemoveFile(DIM_FILE);
}

void fos_port_action(int action, int a, int b)
{
    switch (action)
    {
        case FA_LOAD:
            if (ROLL_IN_PROGRESS) rewind_roll();
            load_roll(a, fos_exposure_choices[COERCE(b, 0, FOS_NEXP - 1)]);
            ui_after |= AFTER_APPLY;
            break;
        case FA_REWIND:
            rewind_roll();
            break;
        case FA_BUSY:
            if (a && !dev_busy) powersave_prohibit();
            if (!a && dev_busy) powersave_permit();
            dev_busy = a;
            dbg("darkroom: %s; memory free: malloc %d KB, AllocateMemory %d KB", a ? "developing" : "done",
                GetFreeMemForMalloc() / 1024, GetFreeMemForAllocateMemory() / 1024);
            break;
        case FA_DIM:
            screen_dim(a);
            break;
        case FA_REAPPLY:
            if (roll_loaded) ui_after |= AFTER_APPLY;
            break;
        case FA_CANON_MENU:
            ui_after |= AFTER_CANON_MENU;
            break;
    }
}

void fos_port_clock(char *buf, int size)
{
    /* screens ask every frame; the RTC is read once a second */
    static char cached[8];
    static int last = -100000;
    int now_ms = get_ms_clock();
    if (now_ms - last > 1000)
    {
        struct tm now;
        LoadCalendarFromRTC(&now);
        snprintf(cached, sizeof(cached), "%02d:%02d", now.tm_hour, now.tm_min);
        last = now_ms;
    }
    snprintf(buf, size, "%s", cached);
}

int fos_port_lens_manual()
{
    return lens_is_manual();
}

const char *fos_port_lens_name()
{
    return lens_info.name[0] ? lens_info.name : "Lens";
}

/* M-Film's version (VERSION at the top of the repository; build_fork.sh writes fos_version.h) */
#if defined(__has_include)
#if __has_include("fos_version.h")
#include "fos_version.h"
#endif
#endif
#ifndef MFILM_VERSION
#define MFILM_VERSION "dev"
#endif

const char *fos_port_model()
{
    /* "Canon EOS 650D": as the camera reports itself */
    return camera_model[0] ? camera_model : "Canon camera";
}

const char *fos_port_version()
{
    return MFILM_VERSION;
}

/* The battery. The LP-E6 cameras' battery reports its charge (Magic Lantern
 * reads it once a second: battery.c); on the others Canon gives the level of
 * its own icon and nothing finer (0 nearly flat, 1 low, more: fine), which
 * Magic Lantern's own LiveView bar draws as 5, 30 and 100 %. */
int fos_port_battery(int *exact)
{
    int bars = battery_level_bars;
    if (exact) *exact = 0;
#ifdef CONFIG_BATTERY_INFO
    int pct = GetBatteryLevel();
    if (pct > 0 && pct <= 100)          /* 0 until the battery has answered */
    {
        if (exact) *exact = 1;
        return pct;
    }
#endif
    return bars == 0 ? 5 : bars == 1 ? 30 : 100;
}


void fos_port_stat(const struct fos_stat *s)
{
    stat_all.frames += s->frames;
    stat_all.draw_ms += s->draw_ms;
    stat_all.present_ms += s->present_ms;
    stat_all.rest_ms += s->rest_ms;
    stat_all.cans_ms += s->cans_ms;
    stat_all.paint_ms += s->paint_ms;
    stat_all.labels += s->labels;
    stat_all.labels_ms += s->labels_ms;
    stat_all.coarse += s->coarse;
    if (s->worst_ms > stat_all.worst_ms) stat_all.worst_ms = s->worst_ms;
    if (s->open_ms) stat_all.open_ms = s->open_ms;
}

/* ---------------------------------------------------------------- viewfinder HUD */

static volatile int hud_showing = 0;    /* HUD drawn on the LiveView screen */

static int hud_visible()
{
    return hud_enabled && roll_loaded && lv && display_idle() && !film_movie_mode() && !ui_running;
}

/* a DSLR shooting through the viewfinder: the back screen shows Canon's
 * settings display, and the top plate (fos_hud_plate) goes over it */
static int plate_visible()
{
    return !FOS_LV_ONLY && hud_enabled && roll_loaded && !lv && display_is_on() && display_idle()
        && !film_movie_mode() && !ui_running;
}

/* Magic Lantern's own LiveView overlays never draw: the film OS (or
 * Canon's clean screen) is all you see */
int filmroll_overlays_active()
{
    return 1;
}

/* the HUD draws with Canon's palette */
static struct fos_hud_palette hud_pal;

static void hud_palette_init()
{
    hud_pal.clear = COLOR_EMPTY;
    hud_pal.black = COLOR_BLACK;
    hud_pal.white = COLOR_WHITE;
    hud_pal.red = COLOR_RED;
    hud_pal.dark_red = COLOR_DARK_RED;
    for (int i = 0; i <= 100; i++)
        hud_pal.gray[i] = COLOR_GRAY(i);
}

/* the shutter speed as the LEDs show it: 1/125 is 125, slow ones keep the " */
static void shutter_led(char *buf, int size)
{
#ifdef CONFIG_6D2
    /* lens_init 将 raw_shutter 预填为 100，换算后会误显为 45。
     * 等待真实快门属性更新，不把占位值当成实测值。 */
    if (!lens_info.raw_shutter || (lens_info.raw_shutter == 100 && lens_info.shutter != 45))
#else
    if (!lens_info.raw_shutter)
#endif
    {
        snprintf(buf, size, "--");
        return;
    }
    const char *s = lens_format_shutter(lens_info.raw_shutter);
    int n = 0;
    for (; *s && n < size - 1; s++)
        if ((*s >= '0' && *s <= '9') || *s == '.' || *s == '"')
            buf[n++] = *s;
    buf[n] = 0;
}

static int hud_stale = 0;               /* some rows are stale, nothing else changed: copy just those */

#if !FOS_LV_ONLY
/* On a DSLR the HUD and the plate are put together off-screen, a band of
 * rows at a time, and only the rows that differ from what is on the screen
 * go to it. Drawn straight onto the screen, each redraw showed for a moment
 * what it starts with: the plate's black, then its digits, the HUD's strip
 * without its scale. The plate was redrawn so every 400 ms for its blink,
 * and on each of Canon's overdraws: the meter and the settings flickering
 * to black and back (#44, #64). Rows Canon drew over, or that were wiped,
 * are stale: they go to the screen whatever their sum. The EOS M draws its
 * HUD straight onto the screen as before: its boot memory is short
 * (MEMORY.md), and no flicker has been reported there. */
#define BAND 48                         /* rows at a time: 34 KB, from malloc the first time */
static uint8_t *band;
static uint32_t *put_sum;               /* each row as we last put it on the screen, all its pixels (in band's block) */
static uint8_t *stale;                  /* a bit a row (in band's block) */

static void hud_all_stale()
{
    if (stale) memset(stale, 0xFF, FOS_H / 8);
}

/* the pixels of a row in [x0, x1) pairs, to tell when it changed */
static uint32_t span_sum(const uint8_t *row, const int *x, int n)
{
    uint32_t a = 1, b = 0;
    for (int i = 0; i < n; i += 2)
    {
        int j = x[i], end = x[i + 1];
        for (; j < end && (j & 3); j++) { a += row[j]; b += a; }
        for (; j + 4 <= end; j += 4) { a += *(const uint32_t *) (row + j); b += a; }
        for (; j < end; j++) { a += row[j]; b += a; }
    }
    return a ^ (b << 16) ^ (b >> 16);
}

/* What Canon drew on LiveView while it had let go of its screen, wiped
 * around the HUD: its own parts stay as they are and go back from band
 * (all stale). clrscr() would show LiveView without the HUD until then,
 * and on the 50D that came ten times a second: in LiveView with Canon's
 * display not the clean one, ML's own kill-flicker gives Canon its screen
 * back every 100 ms (powersave.c), and hud_step takes it again. */
static void hud_wipe_around()
{
    uint8_t *vram = bmp_vram();
    if (!vram) return;
    if (!band) { clrscr(); return; }        /* drawn straight onto the screen anyway */
    for (int y = 0; y < FOS_H; y++)
    {
        int x[4], n = fos_hud_spans(COERCE(hud_style, 0, FOS_HUD_STYLES - 1), y, x), at = 0;
        uint8_t *row = vram + y * BMPPITCH;
        for (int i = 0; i < n; i += 2)
        {
            if (x[i] > at) memset(row + at, hud_pal.clear, x[i] - at);
            at = x[i + 1];
        }
        if (at < FOS_W) memset(row + at, hud_pal.clear, FOS_W - at);
    }
}
#else
static void hud_all_stale() {}
static void hud_wipe_around() { clrscr(); }     /* drawn straight onto the screen: all of it again (hud_dirty) */
#endif

/* The HUD (plate 0) or the plate onto the screen: the rows that changed and
 * the stale ones, or every row (all). only_stale: nothing on it changed, so
 * only the bands with stale rows need putting together. Returns how many
 * rows it copied, -1 if it drew straight onto the screen (no memory). */
static int hud_put(const struct fos_hud *h, int plate, int all, int only_stale)
{
    uint8_t *vram = bmp_vram();
    if (!vram) return 0;
#if FOS_LV_ONLY
    (void) plate; (void) all; (void) only_stale;
    fos_hud_draw(vram, BMPPITCH, h, &hud_pal);
    return -1;
#else
    static int no_band = 0;
    if (!band && !no_band)
    {
        band = malloc(BAND * FOS_W + FOS_H * sizeof(uint32_t) + FOS_H / 8);
        if (band)
        {
            put_sum = (uint32_t *) (band + BAND * FOS_W);
            stale = (uint8_t *) (put_sum + FOS_H);
            hud_all_stale();
        }
        else
        {
            no_band = 1;
            dbg("hud: no memory to put it together off-screen, drawing it straight onto the screen");
        }
    }
    if (!band)
    {
        if (plate) fos_hud_plate(vram, BMPPITCH, h, &hud_pal);
        else fos_hud_draw(vram, BMPPITCH, h, &hud_pal);
        return -1;
    }

    if (vram_moved(vram)) hud_all_stale();
    int copied = 0;
    for (int y0 = 0; y0 < FOS_H; y0 += BAND)
    {
        int n = MIN(BAND, FOS_H - y0);
        if (only_stale && !all)
        {
            int any = 0;
            for (int y = y0; y < y0 + n; y += 8) any |= stale[y >> 3];
            if (!any) continue;
        }
        memset(band, hud_pal.clear, n * FOS_W);
        if (plate) fos_hud_plate_rows(band, FOS_W, y0, n, h, &hud_pal);
        else fos_hud_draw_rows(band, FOS_W, y0, n, h, &hud_pal);
        for (int y = y0; y < y0 + n; y++)
        {
            int x[4] = { 0, FOS_W }, nx = plate ? 2 : fos_hud_spans(h->style, y, x);
            const uint8_t *src = band + (y - y0) * FOS_W;
            uint32_t sum = span_sum(src, x, nx);
            uint8_t bit = 1 << (y & 7);
            if (!all && !(stale[y >> 3] & bit) && sum == put_sum[y]) continue;
            uint8_t *dst = vram + y * BMPPITCH;
            for (int i = 0; i < nx; i += 2)
                memcpy(dst + x[i], src + x[i], x[i + 1] - x[i]);
            put_sum[y] = sum;
            stale[y >> 3] &= ~bit;
            if (plate) shown_sum[y] = row_sum(dst);     /* for the check, as it reads back */
            copied++;
        }
    }
    return copied;
#endif
}

#if !FOS_LV_ONLY
/* The top plate's watchdog (Canon drawing over our screen, above): checked
 * every 50 ms while the plate is up, from hud_step and the main loop. */
static volatile int plate_on_screen = 0;

static void plate_sums()
{
    uint8_t *vram = bmp_vram();
    if (!vram) return;
    for (int y = 0; y < FOS_H; y++)
        shown_sum[y] = row_sum(vram + y * BMPPITCH);
}

/* 1 if Canon drew over the plate: its rows are stale, for hud_step to put back */
static int plate_overdrawn()
{
    static struct overdraw_check check = { .what = "hud: the plate" };
    /* not up, or about to be drawn or put back anyway: the main loop's check
     * between hud_steps calls hud_step, whose own check would otherwise find
     * the same rows again, count them twice and read the screen twice */
    if (!plate_on_screen || !hud_showing || hud_dirty || hud_stale) return 0;
    /* one of our own messages up over it (film_notify): left to be read,
     * rather than painted over and drawn again in turn (#253); its rows are
     * put back once it has gone */
    if (notify_until && get_ms_clock() - notify_until < 0) return 0;
    notify_until = 0;
    uint8_t *vram = bmp_vram();
    int y0, y1;
    if (!vram || !overdrawn(&check, vram, stale, &y0, &y1)) return 0;
    if (stale) hud_stale = 1;
    else hud_dirty = 1;                             /* drawn straight onto the screen: all of it again */
    return 1;
}
#endif

static void hud_draw(int lit, int blink, int plate, int all, int only_stale)
{
    struct fos_hud h;
    memset(&h, 0, sizeof(h));
    h.lit = lit;
    h.blink = blink;
    h.fstop = current_fstop();
    h.widest = lens_is_manual() ? lens_widest : 0;
#if !defined(CONFIG_6D2) || defined(AE_VALUE)
    if (lit)
    {
        int ev8 = get_ae_value();               /* meter reading, 1/8 EV, + = too bright */
        h.meter = 1;
        h.want = h.fstop + (ev8 * 3 + (ev8 >= 0 ? 4 : -4)) / 8;
    }
#endif
    shutter_led(h.shutter, sizeof(h.shutter));
    h.frame = frames_shot + 1;
    h.exposures = roll_exposures;
    h.finished = ROLL_FINISHED;
    h.need_wind = need_wind;
    h.focus_screen = focus_screen;
    h.film = fos_films[COERCE(roll_film, 0, fos_nfilms - 1)].name;
    h.iso = fos_films[COERCE(roll_film, 0, fos_nfilms - 1)].box_iso;
    h.style = COERCE(hud_style, 0, FOS_HUD_STYLES - 1);
    h.flash = get_ms_clock() - leds_until < 0;
    h.batt = hud_batt ? fos_port_battery(&h.batt_exact) : -1;
    int put = hud_put(&h, plate, all, only_stale);
#ifdef CONFIG_6D2
    /* 纯净模式的临时计数器只在从显示转为隐藏时清一次。 */
    static int counter_up;
    int clean = !plate && h.style == FOS_HUD_CLEAN;
    int counter_now = clean && (h.flash || h.need_wind || h.finished);
    if (counter_up && clean && !counter_now && put != 0) film_hud_removed();
    counter_up = counter_now;
#endif
#ifdef CONFIG_6D2
    if (plate && put != 0)
    {
        if (plate_allowed()) lcd_present(1);
        else hud_dirty = 1;
    }
    else
#endif
    if (put != 0) film_request_refresh();
#if !FOS_LV_ONLY
    if (put < 0 && plate) plate_sums();
#else
    (void) put;
#endif
}

static void hud_clear()
{
    uint8_t *vram = bmp_vram();
    if (vram)
    {
        fos_hud_clear(vram, BMPPITCH, COERCE(hud_style, 0, FOS_HUD_STYLES - 1), &hud_pal);
        film_hud_removed();
    }
    hud_all_stale();
}

/* one HUD refresh; called from the main loop */
static void hud_step()
{
    static int last_sig = -1;
    static int last_all = 0;
    static int drawn = 0;
    static int was_visible = -1;
    static int plate_drawn = 0;

    int plate = plate_visible();
    int visible = hud_visible() || plate;
    if (visible * 2 + plate != was_visible)
    {
        dbg("hud: visible %d plate %d (enabled %d roll %d lv %d movie %d ui %d)",
            visible, plate, hud_enabled, roll_loaded, lv, film_movie_mode(), ui_running);
        was_visible = visible * 2 + plate;
        hud_all_stale();                    /* someone else's screen was there */
    }
    hud_showing = visible;

    /* On a DSLR Canon keeps drawing its own screen (the settings display, or
     * its LiveView overlays) and flipping it over ours: the two flicker in
     * turn, and a change of aperture or shutter brings Canon's back. While the
     * HUD or the plate is up, stop Canon flipping its buffer, as the ML menu
     * does, and wipe what it left. Canon gets the screen back as soon as ours
     * goes (a Canon menu, playback, the display off). The film OS's own pages
     * take the buffer themselves (film_ui_open), and leave it held for ours
     * when they close (film_ui_close). The EOS M does the same where it is
     * asked to (HUD_HOLDS). */
    /* Canon's screen comes back only once ours has been gone a moment: the
     * display isn't idle for a blink while a frame is taken, and giving the
     * screen back then (and taking it again) flashed Canon's screen, and its
     * picture of the frame, over ours (#17). The film OS's pages take the
     * screen at once, and so does anything that isn't a blink. */
    static int canon_held = 0, gone_since = 0, was_dark = 0;
    /* The display off by itself, with no Canon screen asked for: the eye
     * sensor below the viewfinder (the 700D's turns it off as the camera comes
     * up to the eye), or Canon's own power saving. The plate only went
     * because the display did, and comes back with it. Giving Canon its
     * screen back meanwhile, and wiping the plate, left Canon's settings
     * screen there when the display came on again, until ours was drawn
     * over it: the screen flashed between the two (#253). So the hold and
     * the plate are kept while it is off. A button still gives Canon its
     * screen at once, as does the film OS. */
    /* LiveView just turned on from the plate (its button): Canon's LiveView
     * screen wasn't asked for either. Ours comes back on it once LiveView has
     * settled, a second or so later; giving Canon its screen back meanwhile
     * showed Canon's overlays over the live picture until ours wiped them, and
     * the plate stayed over it until then where Canon didn't draw (#253). So
     * the hold is kept for that long, and the plate wiped off the picture. A
     * button pressed once LiveView is on, or a Canon screen, still gets
     * Canon's screen back. */
    static int lv_seen = 0, lv_on_at = 0;
#if !FOS_LV_ONLY
    int dark = canon_held && !lv && !DISPLAY_IS_ON && CURRENT_GUI_MODE == 0 && !ui_running;
    if (lv && !lv_seen) { int t = get_ms_clock(); lv_on_at = t ? t : 1; }
    lv_seen = lv;
    int lv_starting = canon_held && lv && lv_on_at && get_ms_clock() - lv_on_at < 3000 &&
                      CURRENT_GUI_MODE == 0 && !ui_running;
#else
    int dark = 0, lv_starting = 0;
    (void) lv_seen; (void) lv_on_at;
#endif
    if (canon_handover && !ui_running)      /* once the film OS has gone, or the hold would be dropped below */
    {
        canon_handover = 0;
        canon_held = 1;
        dbg("hud: Canon's screen still held from the film OS");
    }
    if (visible && HUD_HOLDS)
    {
        gone_since = 0;
        was_dark = 0;
        if (!canon_held)
        {
            canon_gui_disable_front_buffer();
            if (!plate) clrscr();           /* the plate covers all of it */
            canon_held = 1;
            hud_all_stale();
            hud_dirty = 1;
            dbg("hud: Canon's screen held");
        }
        else if (!canon_gui_front_buffer_disabled() && hold_again("hud"))
        {
            /* Canon let go of the hold by itself, and would draw over ours
             * from now on (#64): taken again, and all of ours put back. On a
             * camera that never keeps it (#73) the overdraw check alone puts
             * back what Canon draws, as on 0.1.5. */
            if (!plate) hud_wipe_around();
            hud_all_stale();
            hud_stale = 1;
            hud_dirty |= FOS_LV_ONLY;       /* drawn straight onto the screen there */
        }
    }
    else if (canon_held)
    {
        int now = get_ms_clock();
        if (!gone_since)
        {
            gone_since = now ? now : 1;
            /* how long since the last frame and the last button: the screen
             * going off by itself a few seconds after a shot on the 50D (#240) */
            if (!visible) dbg("hud: ours gone, Canon's screen still held (lv %d idle %d on %d gui %d job %d half %d; shot %d ms ago, button %d ms ago)",
                lv, display_idle(), DISPLAY_IS_ON, CURRENT_GUI_MODE, lens_info.job_state, get_halfshutter_pressed(),
                now - last_shot_ms, last_key_ms ? now - last_key_ms : -1);
        }
        /* on again without ours (a Canon screen came up with it): the
         * usual wait from here, as if ours had only just gone */
        if (was_dark && !dark)
        {
            gone_since = now ? now : 1;
            dbg("hud: display on again, ours not back yet (idle %d gui %d)", display_idle(), CURRENT_GUI_MODE);
        }
        was_dark = dark;
        /* and while a frame is being taken and saved (job_state), or just was:
         * the screen comes back to ours by itself, so Canon's needn't show for
         * the second or so in between (#17) */
        int saving = lens_info.job_state != 0;
        int shooting = saving || get_halfshutter_pressed() || now - last_shot_ms < 2500;
        /* a button (Q, MENU, INFO, the dial...) pressed as ours went, or since: that's
         * Canon's screen being asked for, not a blink, so it gets it at once */
        int asked = last_key_ms && last_key_ms - gone_since > -200;
        /* the button that turned LiveView on isn't one: only one pressed after */
        if (lv_starting && asked && last_key_ms - lv_on_at < 300) asked = 0;
        int ours_coming = dark || lv_starting;
        /* however long that takes: a slow card kept the 6D saving for more than
         * the 4 s this waited at most, and Canon's screen showed until it was
         * done (#17). 20 s at most, should the camera never say it has finished. */
        int longest = saving ? 20000 : 4000;
        int unasked = visible && !HUD_HOLDS;        /* the EOS M's setting turned off */
        if (ui_running || asked || unasked ||
            (!ours_coming && ((now - gone_since > 700 && !shooting) || now - gone_since > longest)))
        {
            dbg("hud: Canon's screen given back after %d ms%s", now - gone_since,
                ui_running ? " (to the film OS)" : asked ? " (a button)" : unasked ? " (not hidden any more)" :
                now - gone_since > longest ? " (waited long enough)" : "");
            canon_held = 0;
            gone_since = 0;
            was_dark = dark = 0;            /* the plate below is wiped now */
            if (!ui_running) { vram_shown = 0; canon_gui_enable_front_buffer(1); }
            if (unasked) hud_dirty = 1;
        }
    }

    /* the plate off (LiveView on, or a Canon menu over it): hand the screen
     * back; not while the display is only off, and the plate kept for it */
    if (plate_drawn && !plate && !dark)
    {
#if !FOS_LV_ONLY
        uint8_t *vram = bmp_vram();
        /* and off the live picture while LiveView starts with the screen still ours */
        if (vram && (display_idle() || (canon_held && lv)) && !ui_running)
        {
            fos_hud_plate_clear(vram, BMPPITCH, &hud_pal);
            film_hud_removed();
        }
#endif
        plate_drawn = 0;
#if !FOS_LV_ONLY
        plate_on_screen = 0;
#endif
        hud_all_stale();
        last_sig = -1;
    }

    if (!visible)
    {
        /* HUD switched off or roll rewound: wipe it once we're back on the LiveView screen */
        if (drawn && (!hud_enabled || !roll_loaded) && lv && display_idle() && !ui_running)
        {
            hud_clear();
            drawn = 0;
        }
        last_sig = -1;
        return;
    }
    drawn = 1;
#if !FOS_LV_ONLY
    plate_overdrawn();
#endif

    int now = get_ms_clock();
    /* A dial turned: the readout lights for a moment, as a camera's does when
     * its shutter or aperture is changed. With "LEDs on half-press" it stayed
     * dim until the shutter button was pressed, so a change only showed
     * clearly once a picture was taken (#23).
     * Only for a value the photographer sets (the shutter in M and Tv, the
     * aperture in M and Av), or one that changed as a button or dial was used:
     * the camera's own metering changing them is not a dial. */
    static int seen_shutter = -1, seen_fstop = -1, dial_until = 0;
    int fstop_now = current_fstop();
    int by_hand = last_key_ms && now - last_key_ms < 600;
    int shutter_set = shooting_mode == SHOOTMODE_M || shooting_mode == SHOOTMODE_TV || by_hand;
    int fstop_set = shooting_mode == SHOOTMODE_M || shooting_mode == SHOOTMODE_AV || by_hand;
    if (seen_shutter >= 0 && ((lens_info.raw_shutter != seen_shutter && shutter_set) || (fstop_now != seen_fstop && fstop_set)))
        dial_until = now + 2000;
    seen_shutter = lens_info.raw_shutter;
    seen_fstop = fstop_now;
    int lit = !leds_on_half || get_halfshutter_pressed() || now < leds_until || now - dial_until < 0;
#ifdef CONFIG_6D2
    /* 常规拍摄信息页保持数字清晰，实时取景仍按半按快门设置。 */
    if (plate) lit = 1;
#endif
    int blink = (now / 400) % 2;
#if !defined(CONFIG_6D2) || defined(AE_VALUE)
    int ev8 = lit ? get_ae_value() : 0;
#else
    /* 仅用于重绘签名，未提供测光读数时不画指针。 */
    int ev8 = 0;
#endif

    int sig = lit | blink << 1 | need_wind << 2 | (frames_shot & 0xFF) << 3
            | lens_info.raw_shutter << 11 | (ev8 & 0xFF) << 19 | (current_fstop() & 0x1F) << 27;
#ifdef CONFIG_6D2
    if (lens_info.raw_shutter == 100 && lens_info.shutter != 45) sig ^= 0x800;
#endif
    if (now - leds_until < 0) sig ^= 0x400;     /* the clean viewfinder's count goes when this does */

    /* put together on change (the rows that changed go to the screen), the
     * stale rows put back, and every second all of it, to win over Canon's
     * overlays where the check doesn't see them */
    int changed = sig != last_sig || hud_dirty;
    int all = now - last_all > 1000;
    if (changed || all || hud_stale)
    {
#ifdef CONFIG_6D2
        /* 仅推迟重绘，退出、半按和关机不在这里等待。 */
        if (film_busy() || ui_running) { hud_dirty = 1; return; }
#endif
        hud_dirty = 0;
        hud_stale = 0;
        last_sig = sig;
        if (all || FOS_LV_ONLY) last_all = now;     /* the EOS M draws all of it each time */
        hud_draw(lit, blink, plate, all, !changed);
        plate_drawn = plate;
#if !FOS_LV_ONLY
        plate_on_screen = plate;
#endif
    }
}

/* ---------------------------------------------------------------- keys */

/* while the film OS is up it gets the dial and the buttons; anything it
 * doesn't use goes on to Canon, like the ML menu does */
static int ui_key(struct event *event, int key)
{
    int dir = 0;
    switch (key)
    {
        case MODULE_KEY_PRESS_HALFSHUTTER:
        case MODULE_KEY_PRESS_FULLSHUTTER:
        case MODULE_KEY_REC:
            ui_abort = 1;               /* back to the camera, ready to shoot */
            return 1;
        case MODULE_KEY_UNPRESS_HALFSHUTTER:
        case MODULE_KEY_UNPRESS_FULLSHUTTER:
            return 1;                   /* Canon must see the shutter let go */

        case MODULE_KEY_WHEEL_LEFT:     dir = FOS_TWO_DIALS ? FK_DIAL_L : FK_WHEEL_L; break;    /* the top dial, or the only one */
        case MODULE_KEY_WHEEL_RIGHT:    dir = FOS_TWO_DIALS ? FK_DIAL_R : FK_WHEEL_R; break;
        case MODULE_KEY_WHEEL_UP:       dir = FK_WHEEL_L; break;
        case MODULE_KEY_WHEEL_DOWN:     dir = FK_WHEEL_R; break;

        case MODULE_KEY_PRESS_LEFT:     keyq_push(FK_LEFT); return 0;
        case MODULE_KEY_PRESS_RIGHT:    keyq_push(FK_RIGHT); return 0;
        case MODULE_KEY_PRESS_UP:       keyq_push(FK_UP); return 0;
        case MODULE_KEY_PRESS_DOWN:     keyq_push(FK_DOWN); return 0;
        case MODULE_KEY_UNPRESS_UDLR:
            keyq_push(FK_RELEASE | FK_LEFT);
            keyq_push(FK_RELEASE | FK_RIGHT);
            keyq_push(FK_RELEASE | FK_UP);
            keyq_push(FK_RELEASE | FK_DOWN);
            return 0;

        case MODULE_KEY_PRESS_SET:
        case MODULE_KEY_Q:
        case MODULE_KEY_JOY_CENTER:     keyq_push(FK_SET); return 0;
        case MODULE_KEY_UNPRESS_SET:    return 0;
        case MODULE_KEY_MENU:           keyq_push(FK_MENU); return 0;
        case MODULE_KEY_INFO:           keyq_push(FK_INFO); return 0;
        case MODULE_KEY_PLAY:           keyq_push(FK_PLAY); return 0;
        case MODULE_KEY_TRASH:
        case MODULE_KEY_TOUCH_2_FINGER: keyq_push(FK_HOME); return 0;

        case 0:
            return 1;                   /* not a button: Canon's business */
        default:
            return 0;
    }

    /* newer firmware may group several wheel clicks into one event */
    int count = MAX(1, MIN(event->arg, 8));
    for (int i = 0; i < count; i++)
        keyq_push(dir);
    return 0;
}

static unsigned int lv_key(unsigned int key)
{
    /* what used to open the Magic Lantern menu opens home instead */
    if (key == MODULE_KEY_TRASH || key == MODULE_KEY_TOUCH_2_FINGER)
    {
        if (shooting_screen())
        {
            dbg("key: home");
            open_ui(FOS_OPEN_HOME);
        }
        return 0;
    }

    /* PLAY: the developed prints, never Canon's playback of what the
     * darkroom hasn't seen yet */
    if (key == MODULE_KEY_PLAY && play_lock && shooting_screen())
    {
        dbg("key: PLAY -> prints");
        open_ui(FOS_OPEN_PRINTS);
        return 0;
    }

    /* only on the plain LiveView screen: never steal keys from Canon's menus or dialogs */
    if (!lv || !roll_loaded || !display_idle())
        return 1;

    if (key == MODULE_KEY_PRESS_HALFSHUTTER || key == MODULE_KEY_UNPRESS_HALFSHUTTER)
        hud_dirty = 1;

    /* aperture ring for manual lenses: the wheel in Av mode (where it has
     * nothing to adjust without a lens), or up/down if the user prefers */
    if (lens_is_manual() && !ROLL_FINISHED)
    {
        int dir = 0;
        if (aperture_keys == 0 && shooting_mode == SHOOTMODE_AV)
            dir = (key == MODULE_KEY_WHEEL_RIGHT) ? 1 : (key == MODULE_KEY_WHEEL_LEFT) ? -1 : 0;
        else if (aperture_keys == 1)
            dir = (key == MODULE_KEY_PRESS_UP) ? 1 : (key == MODULE_KEY_PRESS_DOWN) ? -1 : 0;
        if (dir)
        {
            step_manual_fstop(dir);
            leds_until = get_ms_clock() + 2000;
            hud_dirty = 1;
            return 0;
        }
    }

    if (ROLL_FINISHED)
    {
        if (key == MODULE_KEY_PRESS_SET)
        {
            open_ui(FOS_OPEN_END);
            return 0;
        }
        return 1;
    }

    if (need_wind)
    {
        if (key == MODULE_KEY_PRESS_SET)
        {
            need_wind = 0;
            leds_until = get_ms_clock() + 1500;
            hud_dirty = 1;
            return 0;
        }
    }

    return 1;
}

int handle_filmroll_keys(struct event *event)
{
#ifdef CONFIG_6D2
    if (!ui_running && event->type == 0 && plate_on_screen &&
        (event->param == BGMT_WHEEL_LEFT || event->param == BGMT_WHEEL_RIGHT ||
         event->param == BGMT_WHEEL_UP || event->param == BGMT_WHEEL_DOWN))
        wheel_ms = get_ms_clock();
    if (ui_running && event->type == 0 && event->param >= 0x69 && event->param <= 0x74 &&
        film_touch(event->param, event->arg, get_ms_clock())) return 0;
#endif
#ifdef FEATURE_FILMOS_RETRACT
    /* test builds only (retract.c): the power-off request is held there while the lens is pulled in */
    extern int retract_event(struct event *event);
    retract_event(event);
#endif
    int key = module_translate_key(event->param, MODULE_KEY_PORTABLE);
    if (key && key != MODULE_KEY_PRESS_HALFSHUTTER && key != MODULE_KEY_UNPRESS_HALFSHUTTER &&
        key != MODULE_KEY_PRESS_FULLSHUTTER && key != MODULE_KEY_UNPRESS_FULLSHUTTER)
    {
        int now = get_ms_clock();
        last_key_ms = now ? now : 1;
    }
    if (ui_running)
    {
#ifdef BGMT_UNPRESS_LEFT
        /* the EOS M reports each direction's release on its own, and the
         * portable key codes have no name for those */
        switch (event->param)
        {
            case BGMT_UNPRESS_LEFT:  keyq_push(FK_RELEASE | FK_LEFT);  return 0;
            case BGMT_UNPRESS_RIGHT: keyq_push(FK_RELEASE | FK_RIGHT); return 0;
            case BGMT_UNPRESS_UP:    keyq_push(FK_RELEASE | FK_UP);    return 0;
            case BGMT_UNPRESS_DOWN:  keyq_push(FK_RELEASE | FK_DOWN);  return 0;
        }
#endif
        return ui_key(event, key);
    }

    if (!key)
        return 1;

    /* newer firmware may group several wheel clicks into one event */
    int count = 1;
    if (key == MODULE_KEY_WHEEL_LEFT || key == MODULE_KEY_WHEEL_RIGHT)
        count = MAX(1, event->arg);

    int pass = 1;
    for (int i = 0; i < count; i++)
        pass = lv_key(key);
    return pass;
}

/* ---------------------------------------------------------------- the ML menu, replaced */

#ifdef MODULE
int filmroll_menu_requested()
{
    if (shooting_screen())
        open_ui(FOS_OPEN_HOME);
    return 1;
}
#else
void filmroll_menu_requested()
{
    if (shooting_screen())
        open_ui(FOS_OPEN_HOME);
}
#endif

static void filmroll_init()
{
    if (roll_loaded)
        update_log_path();
    fos_ui_init();
    hud_palette_init();
    dbg("init: M-Film " MFILM_VERSION ", fork build %s %s, roll %d loaded %d shot %d/%d, startup %d hud %d",
        __DATE__, __TIME__, roll_number, roll_loaded, frames_shot, roll_exposures,
        startup_picker, hud_enabled);
}

/* The film OS's fonts are a file on the card (see fos_gfx.h): kept in
 * memory taken after boot, not in autoexec.bin */
static void load_fonts()
{
    int size = 0;
    uint8_t *raw = read_entire_file("ML/DATA/" FOS_FONT_FILE, &size);
    if (!raw)
    {
        dbg("fonts: ML/DATA/%s not found", FOS_FONT_FILE);
        return;
    }
    uint8_t *blob = malloc(size);       /* cached memory, for drawing */
    if (blob)
    {
        memcpy(blob, raw, size);
        if (!fos_fonts_load(blob, size))
        {
            free(blob);
            blob = 0;
        }
    }
    fio_free(raw);
    dbg("fonts: %d bytes, %s", size, blob ? "loaded" : "not usable");
}

/* the films beyond the built-in ones, from the card; the file stays in
 * memory (the films point into it) */
static void load_films()
{
    int size = 0;
    uint8_t *raw = read_entire_file("ML/DATA/" FOS_FILM_FILE, &size);
    if (!raw)
    {
        dbg("films: ML/DATA/%s not found, the built-in ones only", FOS_FILM_FILE);
        return;
    }
    uint8_t *blob = malloc(size);
    if (blob)
    {
        memcpy(blob, raw, size);
        if (!fos_films_load(blob, size))
        {
            free(blob);
            blob = 0;
        }
    }
    fio_free(raw);
#if defined(FEATURE_FILMOS_CORE) && defined(FOS_TRY_LJDEC)
    fos_dev_hwdec(&ljdec);              /* Canon's decoder, tried on the first two frames developed */
#endif
    dbg("films: %d (%d bytes, %s)", fos_nfilms, size, blob ? "loaded" : "not usable");
}

/* the film OS is the camera's start screen */
static void startup_task()
{
    /* wait (up to ~15 s) for ML to finish booting and LiveView to settle */
    for (int i = 0; i < 150; i++)
    {
        if (ml_started && shooting_screen())
            break;
        if (i % 10 == 0 && ml_started)
            DBG_STATE("startup waiting");
        msleep(100);
    }
    msleep(300);

    DBG_STATE("startup check");
    if (!ml_started || !shooting_screen())
    {
        dbg("startup: not on the shooting screen, film OS skipped");
        return;
    }
    int shelf = startup_picker == 2 || (startup_picker == 1 && !ROLL_IN_PROGRESS);
    if (boot_anim && startup_picker)
        open_ui(shelf ? FOS_OPEN_BOOT : FOS_OPEN_BOOT_LV);
    else if (shelf)
        open_ui(FOS_OPEN_SHELF);
}

/* Film ISO: Locked (FS_ISO_LOCK), as M-Film for Sony has it. A film has one speed, so while a roll is
 * in the camera the ISO goes back to the film's whenever it is turned, a second after, between
 * pictures and not on a half-press; Canon's Auto ISO too. Free leaves it to the hand, as before. */
static void iso_lock_step()
{
#ifdef CONFIG_PROP_REQUEST_CHANGE
    static int wait_until = 0, logged = 0;
    if (!iso_lock || !roll_loaded || ROLL_FINISHED || ui_running) return;
    const struct fos_film *f = &fos_films[COERCE(roll_film, 0, fos_nfilms - 1)];
    int want = iso_to_raw(f->iso), now = get_ms_clock();
    if (lens_info.raw_iso == want) { wait_until = now + 1000; return; }
    if (now - wait_until < 0 || film_movie_mode() || get_halfshutter_pressed() || !job_state_ready_to_take_pic()) return;
    if (logged++ < 20) dbg("iso lock: raw ISO %d, back to the film's %d (raw %d)", lens_info.raw_iso, f->iso, want);
    lens_set_rawiso(want);
#ifdef CONFIG_6D2
    zh_post(Z_ISO,f->box_iso);
#else
    NotifyBox(2000, "ISO locked to the film: %d", f->box_iso);
#endif
    wait_until = now + 1000;
#endif
}

/* Canon's AF method (FlexiZone - Single, - Multi, Face+Tracking on the EOS M), as it stands and
 * whenever it changes, in the log. Magic Lantern follows it (lv_af_system, propvalues.c) and nothing
 * in it sets it; which number is which on a given camera is not written down anywhere. A Focus area
 * item in Settings would have to ask Canon for one of them, and must only ever ask for a number
 * this log has shown that camera to give. Only read here. */
static void af_method_log()
{
    static int was = -1000;
    int now = lv_af_system;
    if (now == was) return;
    was = now;
    dbg("af: Canon's AF method is %d", now);
}

/* Everything runs from one task that waits for ML to finish booting, so
 * nothing touches Canon's GUI state before it exists: start screen first,
 * then frame logging and the HUD. */
#ifdef CONFIG_6D2
static void zh_message(char *text, int capacity, unsigned kind, int arg)
{
    switch (kind) {
        case Z_LOG: snprintf(text,capacity,"胶卷日志写入失败 请检查存储卡"); break;
        case Z_RAW: snprintf(text,capacity,"请在佳能菜单将画质设为 RAW"); break;
        case Z_REVIEW: snprintf(text,capacity,"请在佳能菜单关闭图像确认"); break;
        case Z_BOTH: snprintf(text,capacity,"请将画质设为 RAW 并关闭图像确认"); break;
        case Z_JPEG: snprintf(text,capacity,"第%d张仅有 JPEG 无法冲洗 请改用 RAW",arg); break;
        case Z_ISO: snprintf(text,capacity,"感光度已锁定为 ISO %d",arg); break;
        default: snprintf(text,capacity,"字库缺失或损坏 请重新复制原版字库"); break;
    }
}
static void zh_banner(uint8_t *pixels, int pitch, const char *text, int white, int black)
{
    uint8_t map[16];
    for (int i=0; i<16; ++i) map[i]=i>=5 ? white : 0;
    const struct fos_font *font=&fos_font_mdb;
    int x=(FOS_W-fos_text_w(font,text,0))/2;
    if (x<10) x=10;
    for (int y=48; y<86; ++y) memset(pixels+y*pitch+10,black,FOS_W-20);
    fos_text_map(pixels,pitch,FOS_W,86,font,x,74,text,map,0);
}
/* 仅使用已有的取景器绘图接口，按 720x480 可见区裁剪。 */
static void zh_tick(void)
{
    static unsigned active, start;
    static int shown;
    unsigned now = (unsigned)get_ms_clock();
    unsigned pending = zh_pending;
    if (pending) {
        zh_pending = 0;
        active = fos_fonts_ready() ? pending : (Z_FONT << 24);
        start = now;
    }
    if (!active) return;
    unsigned kind = active >> 24;
    int arg = active & 0xffffff;
    unsigned duration = kind==Z_ISO ? 2000 : kind==Z_LOG ? 3000 : kind==Z_FONT || kind==Z_JPEG ? 5000 : 6000;
    if (now-start >= duration || ui_running) {
        active = 0;
        if (shown && !ui_running && display_is_on()) redraw();
        shown = 0;
        return;
    }
    if (!display_is_on() || !display_idle() || film_movie_mode()) return;
#ifdef CONFIG_6D2
    if (film_busy()) return;
#endif
    uint8_t *pixels = bmp_vram();
    if (!pixels || ui_running) return;
    char text[112];
    zh_message(text, sizeof(text), kind, arg);
    zh_banner(pixels, BMPPITCH, text, COLOR_WHITE, COLOR_BLACK);
    film_request_refresh();
    shown = 1;
}

#endif
static void filmroll_task()
{
    while (!ml_started)
        msleep(100);
    dbg("main: started");

    load_fonts();
    fos_ui_lang();
    load_films();
    dbg("read: %s", card_buffer() ? "card buffer ready" : "no card buffer: the darkroom can't read the card");
    screen_dim_recover();
    startup_task();
    film_capture_check();

    int last_alive = 0;
    TASK_LOOP
    {
        poll_frames();
#ifdef CONFIG_6D2
        zh_tick();
#endif

        /* the roll has just been finished: once the camera is quiet, ask
         * whether to develop it now or load a new one first */
        if (end_due && get_ms_clock() > end_due && ROLL_FINISHED)
        {
            if (!ui_running && shooting_screen() && !get_halfshutter_pressed() && job_state_ready_to_take_pic())
            {
                end_due = 0;
                dbg("roll %03d finished: asking", roll_number);
                open_ui(FOS_OPEN_END);
            }
        }
        else if (end_due && !ROLL_FINISHED) end_due = 0;
#ifdef CONFIG_6D2
        int dialing = plate_on_screen && !ui_running && wheel_ms && (unsigned)get_ms_clock()-wheel_ms < 480;
        if (dialing && k % 2) hud_step();
#endif
        if (k % 2 == 0)
        {
            hud_step();                     /* every 100 ms */
            flip_step(0);
            expsim_step();
            flash_step();
            iso_lock_step();
            af_method_log();
        }
#if !FOS_LV_ONLY
        else if (
#ifdef CONFIG_6D2
            !dialing &&
#endif
            plate_overdrawn())
            hud_step();                     /* Canon drew over the plate: at once */
#endif
        dbg_flush_step();                   /* the lines kept while Canon saved a frame (the 50D, #240) */

        int now = get_ms_clock();
        if (now - last_alive > 60000)
        {
            dbg("main: alive, roll %d loaded %d shot %d/%d file %d",
                roll_number, roll_loaded, frames_shot, roll_exposures, last_file_number);
            last_alive = now;
        }
#ifdef CONFIG_6D2
        if (plate_on_screen && !hud_dirty && !hud_stale && hud_enabled && roll_loaded)
            lcd_repair();
        msleep(dialing ? 20 : 50);
#else
        msleep(50);
#endif
    }
}

#ifndef MODULE
INIT_FUNC("filmroll", filmroll_init);
TASK_CREATE("film_main", filmroll_task, 0, 0x1e, 0x2000);
#else
#include "filmos_mod.h"
#endif
