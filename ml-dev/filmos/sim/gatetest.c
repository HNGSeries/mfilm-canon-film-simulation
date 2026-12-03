/* When the film OS opens and when movie mode keeps it away (fos_gate.h), for
 * each kind of camera, in the states the camera's logs have shown: ./out/gatetest
 * (cardtest.sh runs it). Exits 1 on the first wrong answer. This checks the
 * decision only: what Canon reports on a real body is the camera's to show. */
#include <stdio.h>
#include <stdlib.h>
#include "../fos_gate.h"

static int fails;

static void check(const char *what, int got, int want)
{
    printf("%s  %s\n", got == want ? "ok  " : "FAIL", what);
    if (got != want)
        fails++;
}

/* the startup check in filmroll.c: shooting screen with the display idle */
static int opens(int kind, int lv_only, int lv, int movie, int recording)
{
    return fos_shooting_screen(lv_only, lv, 1, fos_movie_blocks(kind, lv, movie, recording));
}

int main(void)
{
    /* #219: 5D Mark III, "startup check: ml=1 lv=0 idle=1 movie=1 mode=3" with the switch on stills */
    check("5D3/6D/70D: LiveView off, Canon says movie: the film OS opens (#219)",
          opens(FOS_MOVIE_SWITCH, 0, 0, 1, 0), 1);
    check("5D3/6D/70D: LiveView off, stills: opens",
          opens(FOS_MOVIE_SWITCH, 0, 0, 0, 0), 1);
    check("5D3/6D/70D: movie LiveView: kept away",
          opens(FOS_MOVIE_SWITCH, 0, 1, 1, 0), 0);
    check("5D3/6D/70D: stills LiveView: opens",
          opens(FOS_MOVIE_SWITCH, 0, 1, 0, 0), 1);
    check("5D3/6D/70D: movie LiveView: the HUD stays off",
          fos_movie_blocks(FOS_MOVIE_SWITCH, 1, 1, 0), 1);

    /* #211: the 50D's Movie display menu setting */
    check("50D: LiveView with Movie display on, not recording: opens (#211)",
          opens(FOS_MOVIE_MENU, 0, 1, 1, 0), 1);
    check("50D: recording: kept away",
          opens(FOS_MOVIE_MENU, 0, 1, 1, 1), 0);
    check("50D: LiveView off: opens",
          opens(FOS_MOVIE_MENU, 0, 0, 0, 0), 1);

    /* movie on the mode dial or the power switch: unchanged */
    check("dial: movie mode, LiveView off: kept away as before",
          opens(FOS_MOVIE_MODE, 0, 0, 1, 0), 0);
    check("dial: movie mode in LiveView: kept away",
          opens(FOS_MOVIE_MODE, 0, 1, 1, 0), 0);
    check("dial: stills, LiveView off: opens",
          opens(FOS_MOVIE_MODE, 0, 0, 0, 0), 1);

    /* EOS M and M2: LiveView only */
    check("EOS M: LiveView off: not the shooting screen",
          opens(FOS_MOVIE_MODE, 1, 0, 0, 0), 0);
    check("EOS M: stills LiveView: opens",
          opens(FOS_MOVIE_MODE, 1, 1, 0, 0), 1);
    check("EOS M: movie LiveView: kept away",
          opens(FOS_MOVIE_MODE, 1, 1, 1, 0), 0);

    /* Canon's screen busy (a menu, playback): never */
    check("display not idle: never opens",
          fos_shooting_screen(0, 1, 0, 0), 0);

    if (fails)
        printf("gatetest: %d wrong\n", fails);
    return fails ? 1 : 0;
}
