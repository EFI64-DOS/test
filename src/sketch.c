// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
// A keyboard sketchpad for native EFI64-DOS. Only S writes to the disk.
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "efi64dos.h"

enum { COLS = 64, ROWS = 40 };
static const char filename[] = "SKETCH.DAT";
static const uint32_t colors[] = {
    0x182238, 0xf4f6ff, 0xff6262, 0xffbf47, 0x4dd89c, 0x45a7ff, 0xbb82ff, 0xff8cb3
};
static unsigned char canvas[ROWS][COLS];

static int load(void) {
    FILE *fp = fopen(filename, "rb");
    if (!fp) return errno == ENOENT ? 0 : -1;
    char magic[4];
    int ok = fread(magic, 1, 4, fp) == 4 && !memcmp(magic, "SK01", 4) &&
             fread(canvas, 1, sizeof canvas, fp) == sizeof canvas;
    if (fclose(fp) || !ok) return -1;
    return 1;
}

static int save(int existing) {
    FILE *fp = fopen(filename, existing ? "r+b" : "wbx");
    if (!fp) return 0;
    int ok = (existing || fwrite("SK01", 1, 4, fp) == 4) &&
             fseek(fp, 4, SEEK_SET) == 0 &&
             fwrite(canvas, 1, sizeof canvas, fp) == sizeof canvas;
    return fclose(fp) == 0 && ok;
}

int main(void) {
    int existing = load();
    if (existing < 0) {
        puts("Cannot read SKETCH.DAT or unknown file format.");
        return 1;
    }
    unsigned cell = fb_width() / COLS;
    if (cell > fb_height() / ROWS) cell = fb_height() / ROWS;
    if (cell < 3) return 2;
    puts("I J K L move, 0-7 paint (0 erases), S saves, Q quits.");
    puts("Press a key to draw.");
    fflush(stdout);
    getchar();
    fb_clear(0x080f20);
    int x = COLS / 2, y = ROWS / 2, status = 0;
    for (;;) {
        for (int r = 0; r < ROWS; ++r)
            for (int c = 0; c < COLS; ++c)
                fb_fill_rect(c * cell, r * cell, cell - 1, cell - 1,
                             colors[canvas[r][c] & 7]);
        fb_fill_rect(x * cell, y * cell, cell, cell, 0x00ffff);
        fb_fill_rect(x * cell + 1, y * cell + 1, cell - 2, cell - 2,
                     colors[canvas[y][x] & 7]);
        int ch = getchar();
        if (ch == EOF || ch == 'q' || ch == 'Q') break;
        if (ch >= '0' && ch <= '7') canvas[y][x] = ch - '0';
        if ((ch == 'i' || ch == 'I') && y > 0) --y;
        if ((ch == 'k' || ch == 'K') && y < ROWS - 1) ++y;
        if ((ch == 'j' || ch == 'J') && x > 0) --x;
        if ((ch == 'l' || ch == 'L') && x < COLS - 1) ++x;
        if (ch == 's' || ch == 'S') {
            if (!save(existing)) { status = 1; break; }
            existing = 1;
        }
    }
    fb_clear(0);
    if (status) puts("Could not save SKETCH.DAT.");
    return status;
}
