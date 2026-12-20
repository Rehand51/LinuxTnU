#include <ncurses.h>

#include "menu.h"
#include "system_info_view.h"
#include "file_activity_view.h"
#include "package_manager_view.h"
#include "system_tweaks_view.h"
#include "maintenance_view.h"

/* Menampilkan pesan untuk fitur yang belum tersedia */
static void show_unavailable_message(void)
{
    clear();

    mvprintw(3, 2, "This feature is not implemented yet.");
    mvprintw(5, 2, "It is planned for a future version.");
    mvprintw(7, 2, "Press any key to return...");

    refresh();
    getch();
}

/* Menjalankan menu utama LinuxTnU */
void menu_run(void)
{
    const char *options[] =
    {
        "System Information",
        "File Activity",
        "Applications & Packages",
        "System Tweaks",
        "Maintenance",
        "Diagnostics (Coming Soon)",
        "Exit"
    };

    const int option_count =
        sizeof(options) / sizeof(options[0]);

    int selected = 0;
    int running = 1;

    initscr();
    noecho();
    cbreak();
    keypad(stdscr, TRUE);
    curs_set(0);

    while (running)
    {
        clear();

        mvprintw(1, 2, "LinuxTnU - Linux Tools and Utilities");
        mvhline(2, 2, '-', 45);

        /* Menampilkan semua pilihan menu */
        for (int i = 0; i < option_count; i++)
        {
            if (i == selected)
                attron(A_REVERSE);

            mvprintw(4 + i, 2, "  %s", options[i]);

            if (i == selected)
                attroff(A_REVERSE);
        }

        mvprintw(LINES - 2, 2,
                 "UP/DOWN: Navigate | ENTER: Select | Q: Quit");

        refresh();

        int key = getch();

        switch (key)
        {
            case KEY_UP:
                selected =
                    (selected - 1 + option_count) % option_count;
                break;

            case KEY_DOWN:
                selected =
                    (selected + 1) % option_count;
                break;

            case '\n':
            case KEY_ENTER:
                switch (selected)
                {
                    case 0:
                        system_info_view_show();
                        break;

                    case 1:
                        file_activity_view_show();
                        break;

                    case 2:
                        package_manager_view_show();
                        break;

                    case 3:
                        system_tweaks_view_show();
                        break;

                    case 4:
                        maintenance_view_show();
                        break;

                    case 5:
                        show_unavailable_message();
                        break;

                    case 6:
                        running = 0;
                        break;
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
#include <ncurses.h>

#include "menu.h"
#include "system_info_view.h"
#include "file_activity_view.h"
#include "package_manager_view.h"
#include "system_tweaks_view.h"
#include "maintenance_view.h"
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
// Opsi opsi yang tersedia dalam menu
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
        //Navigasi menu
        printw("\nUse UP/DOWN to navigate, ENTER to select, Q to quit.");

        refresh();

        int key = getch();

        switch (key)
        {
            case KEY_UP:
                selected = (selected - 1 + option_count) % option_count;
                break;

            case KEY_DOWN:
                selected = (selected + 1) % option_count;
                break;

            case '\n':
            case KEY_ENTER:
                switch (selected)
                {
                    case 0:
                        system_info_view_show();
                        break;

                    case 1:
                        file_activity_view_show();
                        break;

                    case 2:
                        package_manager_view_show();
                        break;

                    case 3:
                        system_tweaks_view_show();
                        break;

                    case 4:
                        maintenance_view_show();
                        break;

                    case 6:
                        running = 0;
                        break;

                    default:
                        clear();
                        printw("%s\n", options[selected]);
                        printw("------------------------------\n\n");
                        printw("This feature is not implemented yet.\n\n");
                        printw("Press any key to return...");
                        refresh();
                        getch();
                        break; //Fitur belom di implementasikan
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
