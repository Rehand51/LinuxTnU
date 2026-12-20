#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/utsname.h>
#include <sys/statvfs.h>
#include <unistd.h>

#include "system_info.h"

static void get_distribution(char *buffer, size_t size)
{
    FILE *file = fopen("/etc/os-release", "r");

    if (file == NULL)
    {
        snprintf(buffer, size, "Unknown");
        return;
    }

    char line[256];

    while (fgets(line, sizeof(line), file))
    {
        if (strncmp(line, "PRETTY_NAME=", 12) == 0)
        {
            char *value = line + 12;

            if (*value == '"')
            {
                value++;
                char *end = strrchr(value, '"');

                if (end != NULL)
                    *end = '\0';
            }

            value[strcspn(value, "\n")] = '\0';
            snprintf(buffer, size, "%s", value);

            fclose(file);
            return;
        }
    }

    fclose(file);
    snprintf(buffer, size, "Unknown");
}

static void get_cpu_model(char *buffer, size_t size)
{
    FILE *file = fopen("/proc/cpuinfo", "r");

    if (file == NULL)
    {
        snprintf(buffer, size, "Unknown");
        return;
    }

    char line[512];

    while (fgets(line, sizeof(line), file))
    {
        if (strncmp(line, "model name", 10) == 0 ||
            strncmp(line, "Hardware", 8) == 0 ||
            strncmp(line, "Processor", 9) == 0)
        {
            char *value = strchr(line, ':');

            if (value != NULL)
            {
                value++;

                while (*value == ' ' || *value == '\t')
                    value++;

                value[strcspn(value, "\n")] = '\0';
                snprintf(buffer, size, "%s", value);
            }

            fclose(file);
            return;
        }
    }

    fclose(file);
    snprintf(buffer, size, "Unknown");
}

static void get_memory_info(unsigned long long *total,
                            unsigned long long *available)
{
    *total = 0;
    *available = 0;

    FILE *file = fopen("/proc/meminfo", "r");

    if (file == NULL)
        return;

    char line[256];

    while (fgets(line, sizeof(line), file))
    {
        if (sscanf(line, "MemTotal: %llu kB", total) == 1)
            continue;

        if (sscanf(line, "MemAvailable: %llu kB", available) == 1)
            continue;
    }

    fclose(file);
}

static unsigned long long get_uptime(void)
{
    FILE *file = fopen("/proc/uptime", "r");

    if (file == NULL)
        return 0;

    double uptime = 0;

    fscanf(file, "%lf", &uptime);
    fclose(file);

    return (unsigned long long)uptime;
}

static void get_disk_info(unsigned long long *total,
                          unsigned long long *available)
{
    *total = 0;
    *available = 0;

    struct statvfs disk;

    if (statvfs("/", &disk) != 0)
        return;

    *total = (unsigned long long)disk.f_blocks *
             disk.f_frsize;

    *available = (unsigned long long)disk.f_bavail *
                 disk.f_frsize;
}

static void get_desktop_environment(char *buffer, size_t size)
{
    const char *desktop = getenv("XDG_CURRENT_DESKTOP");

    if (desktop == NULL || desktop[0] == '\0')
        desktop = getenv("DESKTOP_SESSION");

    if (desktop == NULL || desktop[0] == '\0')
        desktop = getenv("XDG_SESSION_DESKTOP");

    if (desktop == NULL || desktop[0] == '\0')
        desktop = "TTY / Unknown";

    snprintf(buffer, size, "%s", desktop);
}

int system_info_get(SystemInfo *info)
{
    if (info == NULL)
        return -1;

    memset(info, 0, sizeof(SystemInfo));

    struct utsname system;

    if (uname(&system) != 0)
        return -1;

    get_distribution(info->distribution,
                     sizeof(info->distribution));

    snprintf(info->kernel, sizeof(info->kernel),
             "%s", system.release);

    snprintf(info->architecture, sizeof(info->architecture),
             "%s", system.machine);

    if (gethostname(info->hostname,
                    sizeof(info->hostname)) != 0)
    {
        snprintf(info->hostname,
                 sizeof(info->hostname), "Unknown");
    }

    info->hostname[sizeof(info->hostname) - 1] = '\0';

    get_cpu_model(info->cpu_model,
                  sizeof(info->cpu_model));

    long cores = sysconf(_SC_NPROCESSORS_ONLN);

    info->cpu_cores = cores > 0 ? (int)cores : 0;

    get_memory_info(&info->memory_total,
                    &info->memory_available);

    info->uptime = get_uptime();

    get_disk_info(&info->disk_total,
                  &info->disk_available);

    get_desktop_environment(info->desktop_environment,
                            sizeof(info->desktop_environment));

    return 0;
}
