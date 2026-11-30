
#include <ncurses.h>

#include "menu.h"
#include "system_info_view.h"
#include "file_activity_view.h"

void menu_run(void)
{
    const char *options[] = {
        "System Information",
        "File Activity",
        "Applications & Packages",
        "System Tweaks",
        "Maintenance",
        "Diagnostics",
        "Exit"
    };

    int option_count = 7;
    int selected = 0;
    int running = 1;

    initscr();
    noecho();
    cbreak();
    keypad(stdscr, TRUE);

    while (running)
    {
        clear();

        printw("LinuxTnU - Linux Tools and Utilities\n");
        printw("------------------------------------\n\n");

        for (int i = 0; i < option_count; i++)
        {
            if (i == selected)
                attron(A_REVERSE);

            printw("  %s  \n", options[i]);

            if (i == selected)
                attroff(A_REVERSE);
        }

        printw("\nUse UP/DOWN to navigate, ENTER to select, Q to quit.");

        refresh();

        int key = getch();

        switch (key)
        {
            case KEY_UP:
                selected--;

                if (selected < 0)
                    selected = option_count - 1;

                break;

            case KEY_DOWN:
                selected++;

                if (selected >= option_count)
                    selected = 0;

                break;

            case '\n':
            case KEY_ENTER:
                if (selected == option_count - 1)
                {
                    running = 0;
                }
                else if (selected == 0)
                {
                    system_info_view_show();
                }
                else if (selected == 1)
                {
                    file_activity_view_show();
                }
                else
                {
                    clear();

                    printw("%s\n", options[selected]);
                    printw("------------------------------\n\n");
                    printw("This feature is not implemented yet.\n\n");
                    printw("Press any key to return...");

                    refresh();
                    getch();
                }

                break;

            case 'q':
            case 'Q':
                running = 0;
                break;
        }
    }

    endwin();
}
