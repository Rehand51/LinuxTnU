#define _POSIX_C_SOURCE 200809L

#include "system_tweaks.h"
#include <string.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

static void copy_string(char *dest, size_t size, const char *src)
{
    if (size == 0)
        return;

    snprintf(dest, size, "%s", src ? src : "Unknown");
}

static int read_value(const char *path, char *buffer, size_t size)
{
    FILE *file = fopen(path, "r");

    if (!file)
        return -1;

    if (!fgets(buffer, (int)size, file))
    {
        fclose(file);
        return -1;
    }

    fclose(file);

    buffer[strcspn(buffer, "\r\n")] = '\0';

    return 0;
}

static void collect_desktop_info(SystemTweaksInfo *info)
{
    const char *desktop = getenv("XDG_CURRENT_DESKTOP");
    const char *session = getenv("XDG_SESSION_TYPE");
    const char *session_name = getenv("DESKTOP_SESSION");

    if (desktop && desktop[0])
        copy_string(info->desktop_environment,
                    sizeof(info->desktop_environment), desktop);
    else if (session_name && session_name[0])
        copy_string(info->desktop_environment,
                    sizeof(info->desktop_environment), session_name);
    else
        copy_string(info->desktop_environment,
                    sizeof(info->desktop_environment), "Unknown");

    if (session && session[0])
        copy_string(info->session_type,
                    sizeof(info->session_type), session);
    else
        copy_string(info->session_type,
                    sizeof(info->session_type), "Unknown");

    if (getenv("WAYLAND_DISPLAY"))
        copy_string(info->display_server,
                    sizeof(info->display_server), "Wayland");
    else if (getenv("DISPLAY"))
        copy_string(info->display_server,
                    sizeof(info->display_server), "X11");
    else
        copy_string(info->display_server,
                    sizeof(info->display_server), "Unknown");
}

static void collect_displays(SystemTweaksInfo *info)
{
    DIR *dir = opendir("/sys/class/drm");

    if (!dir)
        return;

    struct dirent *entry;

    while ((entry = readdir(dir)) != NULL)
    {
        if (strncmp(entry->d_name, "card", 4) != 0 ||
            strchr(entry->d_name, '-') == NULL)
            continue;

        if (info->display_count >= TWEAKS_MAX_DISPLAYS)
            break;

        char path[PATH_MAX];
        char value[128];

        snprintf(path, sizeof(path),
                 "/sys/class/drm/%s/status", entry->d_name);

        if (read_value(path, value, sizeof(value)) != 0)
            continue;

        if (strcmp(value, "connected") != 0)
            continue;

        TweaksDisplay *display =
            &info->displays[info->display_count];

        copy_string(display->name, sizeof(display->name),
                    entry->d_name);

        copy_string(display->status, sizeof(display->status),
                    "Connected");

        snprintf(path, sizeof(path),
                 "/sys/class/drm/%s/modes", entry->d_name);

        FILE *file = fopen(path, "r");

        if (file)
        {
            while (display->mode_count < TWEAKS_MAX_MODES &&
                   fgets(value, sizeof(value), file))
            {
                value[strcspn(value, "\r\n")] = '\0';

                if (value[0])
                {
                    copy_string(
                        display->modes[display->mode_count],
                        sizeof(display->modes[0]),
                        value
                    );

                    display->mode_count++;
                }
            }

            fclose(file);
        }

        info->display_count++;
    }

    closedir(dir);
}

static void collect_power_info(SystemTweaksInfo *info)
{
    DIR *dir = opendir("/sys/class/power_supply");

    if (!dir)
        return;

    struct dirent *entry;

    while ((entry = readdir(dir)) != NULL)
    {
        if (entry->d_name[0] == '.')
            continue;

        if (info->power_source_count >= TWEAKS_MAX_POWER_SOURCES)
            break;

        char path[PATH_MAX];
        char value[128];

        snprintf(path, sizeof(path),
                 "/sys/class/power_supply/%s/type",
                 entry->d_name);

        if (read_value(path, value, sizeof(value)) != 0)
            continue;

        if (strcmp(value, "Battery") != 0)
            continue;

        TweaksPowerSource *source =
            &info->power_sources[info->power_source_count];

        copy_string(source->name, sizeof(source->name),
                    entry->d_name);

        snprintf(path, sizeof(path),
                 "/sys/class/power_supply/%s/status",
                 entry->d_name);

        if (read_value(path, value, sizeof(value)) == 0)
            copy_string(source->status,
                        sizeof(source->status), value);
        else
            copy_string(source->status,
                        sizeof(source->status), "Unknown");

        snprintf(path, sizeof(path),
                 "/sys/class/power_supply/%s/capacity",
                 entry->d_name);

        if (read_value(path, value, sizeof(value)) == 0)
        {
            source->capacity = atoi(value);
            source->has_capacity = 1;
        }

        info->power_source_count++;
    }

    closedir(dir);
}

static void collect_startup_directory(
    SystemTweaksInfo *info,
    const char *directory)
{
    DIR *dir = opendir(directory);

    if (!dir)
        return;

    struct dirent *entry;

    while ((entry = readdir(dir)) != NULL)
    {
        size_t length = strlen(entry->d_name);

        if (length < 9 ||
            strcmp(entry->d_name + length - 8, ".desktop") != 0)
            continue;

        if (info->startup_app_count >= TWEAKS_MAX_STARTUP_APPS)
            break;

        char path[PATH_MAX];

        snprintf(path, sizeof(path), "%s/%s",
                 directory, entry->d_name);

        FILE *file = fopen(path, "r");

        if (!file)
            continue;

        char line[512];
        char name[256] = "";
        int hidden = 0;

        while (fgets(line, sizeof(line), file))
        {
            if (strncmp(line, "Name=", 5) == 0 && !name[0])
            {
                copy_string(name, sizeof(name), line + 5);
                name[strcspn(name, "\r\n")] = '\0';
            }

                       if (strncmp(line, "Hidden=true", 11) == 0 ||
                strncmp(line, "X-GNOME-Autostart-enabled=false",
                        strlen("X-GNOME-Autostart-enabled=false")) == 0)
            {
                hidden = 1;
            }

            {
                hidden = 1;
            }
        }

        fclose(file);

        if (hidden)
            continue;

        if (!name[0])
            copy_string(name, sizeof(name), entry->d_name);

        copy_string(
            info->startup_apps[info->startup_app_count],
            sizeof(info->startup_apps[0]),
            name
        );

        info->startup_app_count++;
    }

    closedir(dir);
}

static void collect_startup_apps(SystemTweaksInfo *info)
{
    const char *home = getenv("HOME");

    if (home && home[0])
    {
        char path[PATH_MAX];

        snprintf(path, sizeof(path),
                 "%s/.config/autostart", home);

        collect_startup_directory(info, path);
    }

    collect_startup_directory(info, "/etc/xdg/autostart");
}

int system_tweaks_get(SystemTweaksInfo *info)
{
    if (!info)
        return -1;

    memset(info, 0, sizeof(*info));

    collect_desktop_info(info);
    collect_displays(info);
    collect_power_info(info);
    collect_startup_apps(info);

    return 0;
}
