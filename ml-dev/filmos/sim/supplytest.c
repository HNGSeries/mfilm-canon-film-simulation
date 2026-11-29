/* supplytest: the film supply - the card's list, the cans taken, and the file that keeps them
 *
 *     ./out/supplytest
 *
 * It makes a card in a temporary folder, writes a list, takes cans, checks what is left after a
 * restart, and checks that a torn or unknown file gives the camera an endless shelf rather than
 * none. Exit status 1 on the first thing that is not as it should be. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "../fos.h"

void sim_fonts();             /* fonts.c */
void sim_films();             /* films.c */

/* the port's memory, as cantest has it: this test draws nothing on a camera */
void *fos_port_alloc(int size) { return malloc(size); }
void fos_port_free(void *p) { free(p); }
void fos_port_log(const char *msg) { }

static int failures;
static const char *card = "out/supplycard/";

static void ok(int cond, const char *what)
{
    if (!cond) { failures++; printf("   FAIL %s\n", what); }
}

static void write_file(const char *name, const char *text)
{
    char path[128];
    snprintf(path, sizeof(path), "%sML/%s", card, name);
    FILE *f = fopen(path, "wb");
    if (!f) { printf("   FAIL cannot write %s\n", path); failures++; return; }
    fwrite(text, 1, strlen(text), f);
    fclose(f);
}

static char *read_file(const char *name)
{
    static char buf[1024];
    char path[128];
    snprintf(path, sizeof(path), "%sML/%s", card, name);
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    size_t n = fread(buf, 1, sizeof(buf) - 1, f);
    fclose(f);
    buf[n] = 0;
    return buf;
}

static void clean_card()
{
    char cmd[160];
    snprintf(cmd, sizeof(cmd), "rm -rf %s && mkdir -p %sML", card, card);
    if (system(cmd) != 0) { printf("   FAIL cannot make the card\n"); failures++; }
}

int main()
{
    setenv("FOS_CARD", card, 1);
    sim_fonts();
    sim_films();

    /* no list at all: the endless shelf, which is what every camera has today */
    clean_card();
    ok(fos_supply_load() == 0, "no file means no supply");
    ok(fos_supply_remaining() == 0, "and nothing in it");

    /* a list of three, one line of which is nonsense and one film unknown */
    clean_card();
    write_file("FILMSUP.TXT", "# a bag\nv1\nportra400 36 1\nhp5 36 2\nhp5 36 3\nnosuchfilm 36 4\nportra400 36 x\n\n");
    ok(fos_supply_load() == 1, "a list is read");
    ok(fos_supply_count() == 2, "two films, the repeat and the unknown dropped");
    ok(fos_supply_remaining() == 3, "three cans in all");
    ok(fos_supply_left("portra400", 36) == 1, "one can of portra400 at 36");
    ok(fos_supply_left("portra400", 24) == -1, "and none at 24: the list says nothing of it");
    ok(fos_supply_left("nosuchfilm", 36) == -1, "an unknown film is not in the supply");

    /* a can is taken, and the card says so afterwards */
    ok(fos_supply_take("portra400", 36) == 1, "the can is taken");
    ok(fos_supply_left("portra400", 36) == 0, "and none is left");
    ok(fos_supply_take("portra400", 36) == 0, "a taken can cannot be taken twice");
    ok(fos_supply_take("portra400", 24) == 0, "nor can a can the list has not got");
    char *use = read_file("FILMSUP.USE");
    ok(use && strstr(use, "portra400 36 1"), "the card records the can");

    /* a restart reads what was taken, not what was asked for */
    ok(fos_supply_load() == 1, "the list is read again");
    ok(fos_supply_left("portra400", 36) == 0, "the taken can is still taken");
    ok(fos_supply_left("hp5", 36) == 2, "and the others are untouched");

    /* two more of hp5, then the bag is empty there */
    ok(fos_supply_take("hp5", 36) == 1 && fos_supply_take("hp5", 36) == 1, "both cans of hp5 are taken");
    ok(fos_supply_take("hp5", 36) == 0, "and a third is refused");
    ok(fos_supply_remaining() == 0, "the bag is empty");

    /* a new order */
    fos_supply_reset();
    ok(fos_supply_remaining() == 3, "reset gives the bag back");
    ok(read_file("FILMSUP.USE") == 0, "and takes the record off the card");

    /* a list that is nothing but a header, and a torn record */
    clean_card();
    write_file("FILMSUP.TXT", "v1\n");
    ok(fos_supply_load() == 0, "a header alone is no list");
    write_file("FILMSUP.TXT", "v1\nportra400 36 2\n");
    write_file("FILMSUP.USE", "v1\nportra400 36 1\nportra400");     /* the last line has no numbers */
    ok(fos_supply_load() == 1, "the list is read beside a torn record");
    ok(fos_supply_left("portra400", 36) == 1, "the whole line counts and the torn one does not");

    /* a record that claims more than was ever in the bag */
    write_file("FILMSUP.USE", "v1\nportra400 36 9\n");
    ok(fos_supply_load() == 1 && fos_supply_left("portra400", 36) == 0, "no more can be taken than there were");

    /* a card that cannot be written to still gives a can, once */
    clean_card();
    write_file("FILMSUP.TXT", "v1\nportra400 36 1\n");
    ok(fos_supply_load() == 1, "the list is read");
    char ml[128];
    snprintf(ml, sizeof(ml), "%sML", card);
    chmod(ml, 0555);                                     /* no writing on the card */
    int took = fos_supply_take("portra400", 36);
    chmod(ml, 0755);
    ok(took == 0, "a card that will not take the record gives the can back");
    ok(fos_supply_left("portra400", 36) == 1, "so the can is still there");

    if (failures) { printf("supplytest: %d failed\n", failures); return 1; }
    printf("supplytest: all passed\n");
    return 0;
}
