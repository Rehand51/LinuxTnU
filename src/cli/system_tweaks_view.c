#include <ncurses.h>
#include <stdio.h>

#include "../core/system_tweaks.h"
#include "system_tweaks_view.h"

void system_tweaks_view_show(void)
{
    SystemTweaksInfo info;

    clear();

    mvprintw(2, 2, "Collecting system settings...");
    refresh();

    if (system_tweaks_get(&info) != 0)
    {
        mvprintw(4, 2, "Could not collect system information.");
        mvprintw(6, 2, "Press any key to return...");
        refresh();
        getch();
        return;
    }

    clear();

    int row = 1;

    mvprintw(row++, 2, "SYSTEM TWEAKS - SYSTEM OVERVIEW");
    mvhline(row++, 2, '-', 60);

    mvprintw(row++, 2, "DESKTOP");
    mvprintw(row++, 4, "Environment: %s",
             info.desktop_environment);
    mvprintw(row++, 4, "Session type: %s",
             info.session_type);
    mvprintw(row++, 4, "Display server: %s",
             info.display_server);

    row++;

    mvprintw(row++, 2, "DISPLAYS");

    if (info.display_count == 0)
        mvprintw(row++, 4, "No connected displays detected.");
    else
    {
        for (size_t i = 0; i < info.display_count && row < 20; i++)
        {
            TweaksDisplay *display = &info.displays[i];

            mvprintw(row++, 4, "%s - %s",
                     display->name, display->status);

            if (display->mode_count > 0 && row < 20)
            {
                mvprintw(row++, 6, "Available modes: ");

                for (size_t j = 0;
                     j < display->mode_count && row < 20;
                     j++)
                {
                    printw("%s%s",
                           display->modes[j],
                           j + 1 < display->mode_count ? ", " : "");
                }
            }
        }
    }

    row++;

    if (row < 21)
        mvprintw(row++, 2, "POWER");

    if (info.power_source_count == 0 && row < 21)
        mvprintw(row++, 4, "No battery detected (possibly a desktop).");
    else
    {
        for (size_t i = 0;
             i < info.power_source_count && row < 21;
             i++)
        {
            TweaksPowerSource *source = &info.power_sources[i];

            if (source->has_capacity)
                mvprintw(row++, 4, "%s: %d%% - %s",
                         source->name,
                         source->capacity,
                         source->status);
            else
                mvprintw(row++, 4, "%s: %s",
                         source->name,
                         source->status);
        }
    }

    row++;

    if (row < 21)
        mvprintw(row++, 2, "STARTUP APPLICATIONS");

    if (info.startup_app_count == 0 && row < 21)
        mvprintw(row++, 4, "No startup entries detected.");
    else
    {
        for (size_t i = 0;
             i < info.startup_app_count && row < 21;
             i++)
        {
            mvprintw(row++, 4, "- %.65s",
                     info.startup_apps[i]);
        }

        if (info.startup_app_count > 0 && row >= 21)
            mvprintw(21, 4, "Additional entries omitted from this view.");
    }

    mvprintw(23, 2, "Read-only overview. Press any key to return.");

    refresh();
    getch();
}
