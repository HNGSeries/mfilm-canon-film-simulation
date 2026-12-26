/* When the film OS keeps off the screen for movie mode, and when the screen is
 * the one it opens from. Nothing of Magic Lantern's here, so the simulator
 * tests the same decisions the camera makes (sim/gatetest.c). filmroll.c
 * picks its camera's kind and passes in what Magic Lantern sees. */

#ifndef FOS_GATE_H
#define FOS_GATE_H

enum fos_movie_kind {
    /* movie is a shooting mode (a dial or the power switch): is_movie_mode().
     * The 650D, 700D, 100D and EOS M read Canon's LiveView movie setting as
     * the 5D Mark III does, but their movie mode starts LiveView itself, so
     * it needs no LiveView check */
    FOS_MOVIE_MODE = 0,
    /* a stills/movie switch at the LiveView button (5D Mark III, 6D, 70D).
     * Magic Lantern reads it from Canon's LiveView setting, which can say
     * movie with the switch on stills and LiveView off (#219). A movie needs
     * LiveView, so with LiveView off the camera shoots stills either way */
    FOS_MOVIE_SWITCH = 1,
    /* the 50D: movie is a LiveView menu setting, true for every LiveView frame
     * once it is on, so only a recording counts (#211) */
    FOS_MOVIE_MENU = 2,
};

/* movie: is_movie_mode(); recording: a movie is being recorded */
static inline int fos_movie_blocks(int kind, int lv, int movie, int recording)
{
    switch (kind)
    {
        case FOS_MOVIE_MENU:   return recording ? 1 : 0;
        case FOS_MOVIE_SWITCH: return lv && movie;
        default:               return movie ? 1 : 0;
    }
}

/* Canon's screen waiting for a picture. lv_only: the EOS M and M2, which have
 * no viewfinder, open from LiveView only */
static inline int fos_shooting_screen(int lv_only, int lv, int idle, int movie_blocks)
{
    return (lv || !lv_only) && idle && !movie_blocks;
}

#endif
