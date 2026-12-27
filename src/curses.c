#include <curses.h>

int main(void) {
    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);

    if (has_colors()) {
        start_color();
        init_pair(1, COLOR_CYAN, COLOR_BLACK);
        init_pair(2, COLOR_BLACK, COLOR_GREEN);
    }

    box(stdscr, 0, 0);

    attron(COLOR_PAIR(1) | A_BOLD);
    mvprintw(2, 4, "PDCursesMod running on EFI64-DOS!");
    attroff(COLOR_PAIR(1) | A_BOLD);

    attron(COLOR_PAIR(2));
    mvprintw(4, 4, " Console size: %d cols x %d rows ", COLS, LINES);
    attroff(COLOR_PAIR(2));

    mvprintw(6, 4, "Press any key (or arrow keys) to test input, 'q' to exit...");
    refresh();

    int ch;
    while ((ch = getch()) != 'q') {
        mvprintw(8, 4, "Last key code: %d (0x%X)      ", ch, ch);
        refresh();
    }

    endwin();
    return 0;
}
