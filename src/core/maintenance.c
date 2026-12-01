#define _POSIX_C_SOURCE 200809L

#include "maintenance.h"

#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/statvfs.h>

#define APT_CACHE_DIRECTORY "/var/cache/apt/archives"

static uint64_t directory_size(const char *path)
{
    DIR *directory = opendir(path);

    if (directory == NULL)
        return 0;

    uint64_t total = 0;
    struct dirent *entry;

    while ((entry = readdir(directory)) != NULL)
    {
        if (strcmp(entry->d_name, ".") == 0 ||
            strcmp(entry->d_name, "..") == 0)
            continue;

        char child_path[4096];
        int length = snprintf(child_path, sizeof(child_path),
                             "%s/%s", path, entry->d_name);

        if (length < 0 || (size_t)length >= sizeof(child_path))
            continue;

        struct stat file_info;

        if (lstat(child_path, &file_info) != 0)
            continue;

        if (S_ISDIR(file_info.st_mode))
        {
            total += directory_size(child_path);
        }
        else if (S_ISREG(file_info.st_mode))
        {
            if (file_info.st_size > 0)
                total += (uint64_t)file_info.st_size;
        }
    }

    closedir(directory);
    return total;
}

static void collect_disk_info(MaintenanceInfo *info)
{
    struct statvfs disk_info;

    if (statvfs("/", &disk_info) != 0)
        return;

    info->disk_total_bytes =
        (uint64_t)disk_info.f_blocks * disk_info.f_frsize;

    info->disk_available_bytes =
        (uint64_t)disk_info.f_bavail * disk_info.f_frsize;

    info->disk_info_available = 1;
}

static void collect_apt_cache_info(MaintenanceInfo *info)
{
    struct stat directory_info;

    if (stat(APT_CACHE_DIRECTORY, &directory_info) != 0 ||
        !S_ISDIR(directory_info.st_mode))
        return;

    info->apt_cache_bytes = directory_size(APT_CACHE_DIRECTORY);
    info->apt_cache_info_available = 1;
}

static void collect_failed_services(MaintenanceInfo *info)
{
    FILE *command = popen(
        "systemctl --failed --no-legend --no-pager 2>/dev/null",
        "r"
    );

    if (command == NULL)
        return;

    char line[512];

    while (fgets(line, sizeof(line), command) != NULL)
    {
        if (line[0] != '\0' && line[0] != '\n')
            info->failed_service_count++;
    }

    int result = pclose(command);

    if (result == 0)
        info->failed_services_info_available = 1;
}

int maintenance_get_info(MaintenanceInfo *info)
{
    if (info == NULL)
        return -1;

    memset(info, 0, sizeof(*info));

    collect_disk_info(info);
    collect_apt_cache_info(info);
    collect_failed_services(info);

    return 0;
}
