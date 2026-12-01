#include <ncurses.h>
#include <stdint.h>

#include "../core/maintenance.h"
#include "maintenance_view.h"

static void print_size(int row, int column, const char *label,
                       uint64_t bytes)
{
    const char *units[] = {"B", "KiB", "MiB", "GiB", "TiB"};
    double size = (double)bytes;
    int unit = 0;

    while (size >= 1024.0 && unit < 4)
    {
        size /= 1024.0;
        unit++;
    }

    mvprintw(row, column, "%s: %.2f %s", label, size, units[unit]);
}

void maintenance_view_show(void)
{
    MaintenanceInfo info;

    clear();
    mvprintw(2, 2, "Reading maintenance information...");
    refresh();

    if (maintenance_get_info(&info) != 0)
    {
        clear();
        mvprintw(2, 2, "Could not collect maintenance information.");
        mvprintw(4, 2, "Press any key to return...");
        refresh();
        getch();
        return;
    }

    clear();

    int row = 2;

    mvprintw(row++, 2, "MAINTENANCE OVERVIEW");
    mvhline(row++, 2, '-', 50);

    mvprintw(row++, 2, "ROOT FILESYSTEM");

    if (info.disk_info_available)
    {
        print_size(row++, 4, "Total space", info.disk_total_bytes);
        print_size(row++, 4, "Available to users",
                   info.disk_available_bytes);

        if (info.disk_total_bytes > 0)
        {
            double used_percent =
                100.0 * (double)(info.disk_total_bytes -
                                  info.disk_available_bytes) /
                (double)info.disk_total_bytes;

            mvprintw(row++, 4, "Approximate usage: %.1f%%",
                     used_percent);
        }
    }
    else
    {
        mvprintw(row++, 4, "Disk information unavailable.");
    }

    row++;

    mvprintw(row++, 2, "APT DOWNLOAD CACHE");

    if (info.apt_cache_info_available)
        print_size(row++, 4, "Cache size", info.apt_cache_bytes);
    else
        mvprintw(row++, 4, "APT cache directory unavailable.");

    row++;

    mvprintw(row++, 2, "SYSTEMD SERVICES");

    if (info.failed_services_info_available)
    {
        if (info.failed_service_count == 0)
            mvprintw(row++, 4, "No failed services reported.");
        else
            mvprintw(row++, 4, "Failed services reported: %u",
                     info.failed_service_count);
    }
    else
    {
        mvprintw(row++, 4,
                 "Could not query systemd (may not be running).");
    }

    mvprintw(23, 2,
             "Read-only overview. Press any key to return.");

    refresh();
    getch();
}
