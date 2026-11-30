
#include <ncurses.h>

#include "../core/system_info.h"
#include "system_info_view.h"

void system_info_view_show(void)
{
    SystemInfo info;

    clear();

    mvprintw(1, 2, "SYSTEM INFORMATION");
    mvhline(2, 2, '-', 40);

    if (system_info_get(&info) != 0)
    {
        mvprintw(4, 2, "Could not retrieve system information.");
    }
    else
    {
        mvprintw(4, 2, "Distribution : %s", info.distribution);
        mvprintw(5, 2, "Kernel       : %s", info.kernel);
        mvprintw(6, 2, "Architecture : %s", info.architecture);
        mvprintw(7, 2, "Hostname     : %s", info.hostname);
    }

    mvprintw(10, 2, "Press any key to return...");

    refresh();
    getch();
}
