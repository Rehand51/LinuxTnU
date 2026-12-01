
#include <ncurses.h>
#include <stdio.h>
#include <string.h>

#include "../core/package_manager.h"
#include "package_manager_view.h"

#define INPUT_SIZE 256

static int get_input(const char *prompt,
                     char *buffer,
                     size_t size)
{
    clear();

    mvprintw(2, 2, "%s", prompt);
    mvprintw(4, 2, "Input: ");

    echo();
    curs_set(1);

    int result = mvgetnstr(4, 9, buffer, (int)size - 1);

    noecho();
    curs_set(0);

    if (result == ERR)
        return -1;

    buffer[size - 1] = '\0';

    return buffer[0] == '\0' ? -1 : 0;
}

static int confirm_action(const char *message)
{
    clear();

    mvprintw(3, 2, "%s", message);
    mvprintw(5, 2, "Continue? (y/n): ");

    refresh();

    int key = getch();

    return key == 'y' || key == 'Y';
}

static void execute_action(PackageAction action,
                           const char *argument)
{
    def_prog_mode();
    endwin();

    printf("\nLinuxTnU - Applications & Packages\n");
    printf("----------------------------------\n\n");

    int result = package_manager_run(action, argument);

    printf("\n----------------------------------\n");

    if (result == 0)
    {
        printf("Operation completed successfully.\n");
    }
    else if (result == 127)
    {
        printf("Required command could not be found.\n");
    }
    else if (result == -1)
    {
        printf("Could not execute the operation.\n");
    }
    else
    {
        printf("Operation failed (exit status: %d).\n", result);
    }

    printf("\nPress ENTER to return to LinuxTnU...");
    fflush(stdout);

    int character;

    while ((character = getchar()) != '\n' &&
           character != EOF)
    {
        // Wait until the user presses Enter.
    }

    reset_prog_mode();
    clearok(stdscr, TRUE);
    refresh();
}

static void run_package_action(PackageAction action,
                               const char *argument,
                               const char *confirmation)
{
    if (confirmation != NULL &&
        !confirm_action(confirmation))
    {
        return;
    }

    execute_action(action, argument);
}

void package_manager_view_show(void)
{
    if (!package_manager_is_supported())
    {
        clear();

        mvprintw(3, 2,
                 "APT is not available on this system.");

        mvprintw(5, 2,
                 "LinuxTnU currently supports APT-based systems.");

        mvprintw(7, 2,
                 "Press any key to return...");

        refresh();
        getch();

        return;
    }

    const char *options[] = {
        "List Installed Packages",
        "Search Packages",
        "Install Package",
        "Remove Package",
        "Update Package Lists",
        "Upgrade Installed Packages",
        "Back to Main Menu"
    };

    const int option_count = 7;

    int selected = 0;
    int running = 1;

    while (running)
    {
        clear();

        mvprintw(1, 2, "APPLICATIONS & PACKAGES");
        mvhline(2, 2, '-', 55);

        for (int i = 0; i < option_count; i++)
        {
            if (i == selected)
                attron(A_REVERSE);

            mvprintw(4 + i, 2, "  %s", options[i]);

            if (i == selected)
                attroff(A_REVERSE);
        }

        mvprintw(14, 2,
                 "Use UP/DOWN to navigate and ENTER to select.");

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
            {
                char input[INPUT_SIZE] = {0};

                switch (selected)
                {
                    case 0:
                        run_package_action(
                            PACKAGE_ACTION_LIST,
                            NULL,
                            NULL
                        );
                        break;

                    case 1:
                        if (get_input("SEARCH PACKAGES",
                                      input,
                                      sizeof(input)) == 0)
                        {
                            run_package_action(
                                PACKAGE_ACTION_SEARCH,
                                input,
                                NULL
                            );
                        }
                        break;

                    case 2:
                        if (get_input("INSTALL PACKAGE",
                                      input,
                                      sizeof(input)) == 0)
                        {
                            run_package_action(
                                PACKAGE_ACTION_INSTALL,
                                input,
                                "This will install the selected package."
                            );
                        }
                        break;

                    case 3:
                        if (get_input("REMOVE PACKAGE",
                                      input,
                                      sizeof(input)) == 0)
                        {
                            run_package_action(
                                PACKAGE_ACTION_REMOVE,
                                input,
                                "This will remove the selected package."
                            );
                        }
                        break;

                    case 4:
                        run_package_action(
                            PACKAGE_ACTION_UPDATE,
                            NULL,
                            "This will refresh APT package lists."
                        );
                        break;

                    case 5:
                        run_package_action(
                            PACKAGE_ACTION_UPGRADE,
                            NULL,
                            "This will upgrade installed packages."
                        );
                        break;

                    case 6:
                        running = 0;
                        break;
                }

                break;
            }

            case 'q':
            case 'Q':
                running = 0;
                break;
        }
    }
}
