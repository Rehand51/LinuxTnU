
#include <stdio.h>
#include <string.h>
#include <sys/utsname.h>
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

            // Remove quotation marks.
            if (*value == '"')
            {
                value++;

                char *end = strrchr(value, '"');

                if (end != NULL)
                    *end = '\0';
            }

            // Remove trailing newline.
            value[strcspn(value, "\n")] = '\0';

            snprintf(buffer, size, "%s", value);
            fclose(file);
            return;
        }
    }

    fclose(file);
    snprintf(buffer, size, "Unknown");
}

int system_info_get(SystemInfo *info)
{
    if (info == NULL)
        return -1;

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

    return 0;
}
