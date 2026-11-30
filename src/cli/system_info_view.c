
#include <ncurses.h>
#include <stdio.h>

#include "../core/system_info.h"
#include "system_info_view.h"

static void format_size(unsigned long long bytes,
                        char *buffer,
                        size_t size)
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

    snprintf(buffer, size, "%.2f %s", value, units[unit]);
}

static void format_uptime(unsigned long long seconds,
                          char *buffer,
                          size_t size)
{
    unsigned long long days = seconds / 86400;
    unsigned long long hours = (seconds % 86400) / 3600;
    unsigned long long minutes = (seconds % 3600) / 60;

    snprintf(buffer, size, "%llu days, %llu hours, %llu minutes",
             days, hours, minutes);
}

void system_info_view_show(void)
{
    SystemInfo info;

    char memory_total[64];
    char memory_available[64];
    char disk_total[64];
    char disk_available[64];
    char uptime[128];

    clear();

    mvprintw(1, 2, "SYSTEM INFORMATION");
    mvhline(2, 2, '-', 55);

    if (system_info_get(&info) != 0)
    {
        mvprintw(4, 2, "Could not retrieve system information.");
        mvprintw(6, 2, "Press any key to return...");
        refresh();
        getch();
        return;
    }

    format_size(info.memory_total * 1024,
                memory_total, sizeof(memory_total));

    format_size(info.memory_available * 1024,
                memory_available, sizeof(memory_available));

    format_size(info.disk_total,
                disk_total, sizeof(disk_total));

    format_size(info.disk_available,
                disk_available, sizeof(disk_available));

    format_uptime(info.uptime,
                  uptime, sizeof(uptime));

    // Operating system
    mvprintw(4, 2, "OPERATING SYSTEM");
    mvhline(5, 2, '-', 55);

    mvprintw(6, 2, "Distribution : %s", info.distribution);
    mvprintw(7, 2, "Kernel       : %s", info.kernel);
    mvprintw(8, 2, "Architecture : %s", info.architecture);
    mvprintw(9, 2, "Hostname     : %s", info.hostname);
    mvprintw(10, 2, "Desktop      : %s", info.desktop_environment);

    // Processor
    mvprintw(12, 2, "PROCESSOR");
    mvhline(13, 2, '-', 55);

    mvprintw(14, 2, "CPU Model    : %s", info.cpu_model);
    mvprintw(15, 2, "CPU Cores    : %d", info.cpu_cores);

    // Memory
    mvprintw(17, 2, "MEMORY");
    mvhline(18, 2, '-', 55);

    mvprintw(19, 2, "Total RAM    : %s", memory_total);
    mvprintw(20, 2, "Available RAM: %s", memory_available);

    // Storage
    mvprintw(22, 2, "STORAGE");
    mvhline(23, 2, '-', 55);

    mvprintw(24, 2, "Total Disk   : %s", disk_total);
    mvprintw(25, 2, "Available    : %s", disk_available);

    // Uptime
    mvprintw(27, 2, "UPTIME");
    mvhline(28, 2, '-', 55);

    mvprintw(29, 2, "%s", uptime);

    mvprintw(32, 2, "Press any key to return...");

    refresh();
    getch();
}
