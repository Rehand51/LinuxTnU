#define _POSIX_C_SOURCE 200809L

#include <ncurses.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>

#include "../core/file_activity.h"
#include "file_activity_view.h"

#define RESULTS_PER_PAGE 12

static void format_size(off_t bytes, char *buffer, size_t size)
{
    const char *units[] = {
        "B", "KiB", "MiB", "GiB", "TiB"
    };

    double value = (double)bytes;
    int unit = 0;

    while (value >= 1024.0 && unit < 4)
    {
        value /= 1024.0;
        unit++;
    }

    snprintf(buffer, size, "%.1f %s", value, units[unit]);
}

static void show_results(const FileActivityList *list,
                         FileActivityMode mode,
                         const char *directory)
{
    size_t page = 0;
    size_t total_pages =
        (list->count + RESULTS_PER_PAGE - 1) / RESULTS_PER_PAGE;

    if (total_pages == 0)
        total_pages = 1;

    while (1)
    {
        clear();

        mvprintw(1, 2, "%s FILES",
                 mode == FILE_ACTIVITY_MODIFIED
                 ? "RECENTLY MODIFIED"
                 : "RECENTLY CREATED");

        mvhline(2, 2, '-', 75);

        mvprintw(3, 2, "Directory: %.90s", directory);
        mvprintw(4, 2, "Files scanned: %zu | Results: %zu",
                 list->scanned_files, list->count);

        if (mode == FILE_ACTIVITY_CREATED &&
            !list->creation_time_supported)
        {
            mvprintw(6, 2,
                     "This filesystem does not expose creation timestamps.");
            mvprintw(8, 2, "Press any key to return...");
            refresh();
            getch();
            return;
        }

        if (list->count == 0)
        {
            mvprintw(6, 2, "No matching files found.");
        }
        else
        {
            size_t start = page * RESULTS_PER_PAGE;
            size_t end = start + RESULTS_PER_PAGE;

            if (end > list->count)
                end = list->count;

            mvprintw(6, 2, "%-17s %-12s %s",
                     "DATE", "SIZE", "FILE PATH");

            mvhline(7, 2, '-', 100);

            for (size_t i = start; i < end; i++)
            {
                char date[32] = "Unknown";
                char size[32];

                struct tm time_info;

                if (localtime_r(&list->entries[i].timestamp,
                                &time_info) != NULL)
                {
                    strftime(date, sizeof(date),
                             "%Y-%m-%d %H:%M",
                             &time_info);
                }

                format_size(list->entries[i].size,
                            size, sizeof(size));

                mvprintw(8 + (int)(i - start), 2,
                         "%-17s %-12s %.100s",
                         date,
                         size,
                         list->entries[i].path);
            }
        }

        mvprintw(22, 2,
                 "Page %zu/%zu | N: Next | P: Previous | Q: Back",
                 page + 1, total_pages);

        refresh();

        int key = getch();

        if (key == 'q' || key == 'Q' || key == 27)
            return;

        if ((key == 'n' || key == 'N') &&
            page + 1 < total_pages)
        {
            page++;
        }
        else if ((key == 'p' || key == 'P') && page > 0)
        {
            page--;
        }
    }
}

static void scan_and_display(const char *directory,
                             FileActivityMode mode)
{
    FileActivityList list;

    clear();

    mvprintw(2, 2, "Scanning directory...");
    mvprintw(3, 2, "%.100s", directory);
    refresh();

    if (file_activity_scan(directory, mode, &list) != 0)
    {
        clear();

        mvprintw(3, 2, "Could not scan this directory.");
        mvprintw(5, 2, "Check that the directory exists and is accessible.");
        mvprintw(7, 2, "Press any key to return...");

        refresh();
        getch();
        return;
    }

    show_results(&list, mode, directory);

    file_activity_free(&list);
}

static void change_directory(char *directory, size_t size)
{
    char new_directory[PATH_MAX];

    snprintf(new_directory, sizeof(new_directory),
             "%s", directory);

    clear();

    mvprintw(2, 2, "ENTER DIRECTORY PATH");
    mvhline(3, 2, '-', 50);

    mvprintw(5, 2, "Current: %.100s", directory);
    mvprintw(7, 2, "New directory (leave empty to cancel):");

    echo();
    curs_set(1);

    int result = mvgetnstr(8, 2, new_directory,
                           sizeof(new_directory) - 1);

    noecho();
    curs_set(0);

    if (result == ERR || new_directory[0] == '\0')
        return;

    size_t length = strlen(new_directory);

    while (length > 0 &&
           (new_directory[length - 1] == '\n' ||
            new_directory[length - 1] == '\r'))
    {
        new_directory[--length] = '\0';
    }

    if (length > 0)
    {
        snprintf(directory, size, "%s", new_directory);
    }
}

void file_activity_view_show(void)
{
    char directory[PATH_MAX];

    if (getcwd(directory, sizeof(directory)) == NULL)
        snprintf(directory, sizeof(directory), ".");

    while (1)
    {
        clear();

        mvprintw(1, 2, "FILE ACTIVITY");
        mvhline(2, 2, '-', 55);

        mvprintw(4, 2, "Current directory:");
        mvprintw(5, 4, "%.100s", directory);

        mvprintw(8, 2, "1. Recently Modified");
        mvprintw(9, 2, "2. Recently Created");
        mvprintw(10, 2, "3. Change Directory");
        mvprintw(11, 2, "4. Back to Main Menu");

        mvprintw(14, 2, "Select an option (1-4):");

        refresh();

        int key = getch();

        switch (key)
        {
            case '1':
                scan_and_display(directory,
                                 FILE_ACTIVITY_MODIFIED);
                break;

            case '2':
                scan_and_display(directory,
                                 FILE_ACTIVITY_CREATED);
                break;

            case '3':
                change_directory(directory,
                                 sizeof(directory));
                break;

            case '4':
            case 'q':
            case 'Q':
                return;
        }
    }
}
