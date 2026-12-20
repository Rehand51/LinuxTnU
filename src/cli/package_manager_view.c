#include <ncurses.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../core/package_manager.h"
#include "package_manager_view.h"

#define INPUT_SIZE 256

/* Mengambil input dari pengguna */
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

/* Meminta konfirmasi sebelum menjalankan operasi */
static int confirm_action(const char *message)
{
    clear();

    mvprintw(3, 2, "%s", message);
    mvprintw(5, 2, "Continue? (y/n): ");

    refresh();

    int key = getch();

    return key == 'y' || key == 'Y';
}

/* Menunggu pengguna menekan Enter setelah operasi selesai */
static void wait_for_enter(void)
{
    printf("\nPress ENTER to return...");
    fflush(stdout);

    int character;

    while ((character = getchar()) != '\n' &&
           character != EOF)
    {
        /* Menunggu sampai pengguna menekan Enter */
    }
}

/* Menampilkan hasil operasi */
static void show_result(int result)
{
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
}

/* Menjalankan operasi package manager */
static void execute_action(PackageAction action,
                           const char *argument)
{
    def_prog_mode();
    endwin();

    printf("\nLinuxTnU - Applications & Packages\n");
    printf("----------------------------------\n\n");

    int result = package_manager_run(action, argument);

    show_result(result);
    wait_for_enter();

    reset_prog_mode();
    clearok(stdscr, TRUE);
    refresh();
}

/* Memasang beberapa aplikasi sekaligus */
static void execute_catalog_install(const char *const packages[],
                                    size_t count)
{
    def_prog_mode();
    endwin();

    printf("\nLinuxTnU - Application Catalogue\n");
    printf("--------------------------------\n\n");

    printf("Selected packages: %zu\n\n", count);

    int result = package_manager_install_many(packages, count);

    show_result(result);
    wait_for_enter();

    reset_prog_mode();
    clearok(stdscr, TRUE);
    refresh();
}

/* Meminta konfirmasi sebelum menjalankan operasi */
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

/* Menampilkan katalog aplikasi */
static void application_catalog_show(void)
{
    size_t count = package_manager_catalog_count();

    if (count == 0)
        return;

    int *available = calloc(count, sizeof(int));
    int *installed = calloc(count, sizeof(int));
    int *selected_packages = calloc(count, sizeof(int));

    if (available == NULL ||
        installed == NULL ||
        selected_packages == NULL)
    {
        free(available);
        free(installed);
        free(selected_packages);

        clear();
        mvprintw(3, 2, "Not enough memory to open the catalogue.");
        mvprintw(5, 2, "Press any key to return...");
        refresh();
        getch();

        return;
    }

    /* Memeriksa status setiap paket */
    for (size_t i = 0; i < count; i++)
    {
        const PackageCatalogEntry *entry =
            package_manager_catalog_get(i);

        installed[i] =
            package_manager_package_is_installed(entry->package);

        available[i] =
            installed[i] ||
            package_manager_package_is_available(entry->package);
    }

    int current = 0;
    int running = 1;

    while (running)
    {
        clear();

        mvprintw(1, 2, "APPLICATION CATALOGUE");
        mvhline(2, 2, '-', 65);

        mvprintw(3, 2,
                 "UP/DOWN: Navigate | SPACE: Select | ENTER: Install");

        mvprintw(4, 2, "Q: Back");

        int visible_rows = LINES - 8;

        if (visible_rows < 1)
            visible_rows = 1;

        int first = 0;

        /* Mengatur posisi daftar agar item terpilih tetap terlihat */
        if (current >= visible_rows)
            first = current - visible_rows + 1;

        for (int row = 0; row < visible_rows; row++)
        {
            size_t index = (size_t)(first + row);

            if (index >= count)
                break;

            const PackageCatalogEntry *entry =
                package_manager_catalog_get(index);

            if ((int)index == current)
                attron(A_REVERSE);

            const char *status;

            if (installed[index])
                status = "Installed";
            else if (available[index])
                status = "Available";
            else
                status = "Not found";

            mvprintw(6 + row, 2,
                     "%s [%c] %-24s %-17s %s",
                     selected_packages[index] ? "*" : " ",
                     selected_packages[index] ? 'x' : ' ',
                     entry->name,
                     entry->category,
                     status);

            if ((int)index == current)
                attroff(A_REVERSE);
        }

        size_t selected_count = 0;

        for (size_t i = 0; i < count; i++)
        {
            if (selected_packages[i])
                selected_count++;
        }

        mvprintw(LINES - 2, 2,
                 "Selected: %zu", selected_count);

        refresh();

        int key = getch();

        switch (key)
        {
            case KEY_UP:
                current--;

                if (current < 0)
                    current = (int)count - 1;

                break;

            case KEY_DOWN:
                current++;

                if ((size_t)current >= count)
                    current = 0;

                break;

            case ' ':
                /* Paket yang sudah terpasang tidak bisa dipilih */
                if (!installed[current] && available[current])
                {
                    selected_packages[current] =
                        !selected_packages[current];
                }

                break;

            case '\n':
            case KEY_ENTER:
            {
                const char **packages =
                    calloc(count, sizeof(char *));

                if (packages == NULL)
                    break;

                size_t package_count = 0;

                /* Mengumpulkan semua paket yang dipilih */
                for (size_t i = 0; i < count; i++)
                {
                    if (selected_packages[i])
                    {
                        const PackageCatalogEntry *entry =
                            package_manager_catalog_get(i);

                        packages[package_count++] = entry->package;
                    }
                }

                if (package_count > 0 &&
                    confirm_action(
                        "Install all selected applications?"
                    ))
                {
                    execute_catalog_install(packages, package_count);

                    for (size_t i = 0; i < count; i++)
                        selected_packages[i] = 0;
                }

                free(packages);

                break;
            }

            case 'q':
            case 'Q':
                running = 0;
                break;
        }
    }

    free(available);
    free(installed);
    free(selected_packages);
}

/* Menampilkan menu pengelolaan paket lanjutan */
static void advanced_package_management_show(void)
{
    const char *options[] =
    {
        "List Installed Packages",
        "Search Packages",
        "Install Package by Name",
        "Remove Package",
        "Update Package Lists",
        "Upgrade Installed Packages",
        "Back"
    };

    const int option_count = 7;

    int selected = 0;
    int running = 1;

    while (running)
    {
        clear();

        mvprintw(1, 2, "ADVANCED PACKAGE MANAGEMENT");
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
                        execute_action(PACKAGE_ACTION_LIST, NULL);
                        break;

                    case 1:
                        if (get_input("SEARCH PACKAGES",
                                      input,
                                      sizeof(input)) == 0)
                        {
                            execute_action(PACKAGE_ACTION_SEARCH, input);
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

/* Menu utama untuk Applications & Packages */
void package_manager_view_show(void)
{
    if (!package_manager_is_supported())
    {
        clear();

        mvprintw(3, 2, "APT is not available on this system.");
        mvprintw(5, 2,
                 "LinuxTnU currently supports APT-based systems.");
        mvprintw(7, 2, "Press any key to return...");

        refresh();
        getch();

        return;
    }

    const char *options[] =
    {
        "Browse Application Catalogue",
        "Advanced Package Management",
        "Back to Main Menu"
    };

    const int option_count = 3;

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

        mvprintw(10, 2,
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
                switch (selected)
                {
                    case 0:
                        application_catalog_show();
                        break;

                    case 1:
                        advanced_package_management_show();
                        break;

                    case 2:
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
}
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
