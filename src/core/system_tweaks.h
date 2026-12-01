#ifndef LINUXTNU_SYSTEM_TWEAKS_H
#define LINUXTNU_SYSTEM_TWEAKS_H

#include <stddef.h>

#define TWEAKS_MAX_DISPLAYS 16
#define TWEAKS_MAX_MODES 8
#define TWEAKS_MAX_POWER_SOURCES 8
#define TWEAKS_MAX_STARTUP_APPS 64

typedef struct
{
    char name[128];
    char status[32];
    char modes[TWEAKS_MAX_MODES][32];
    size_t mode_count;
} TweaksDisplay;

typedef struct
{
    char name[128];
    char status[64];
    int capacity;
    int has_capacity;
} TweaksPowerSource;

typedef struct
{
    char desktop_environment[128];
    char session_type[32];
    char display_server[32];

    TweaksDisplay displays[TWEAKS_MAX_DISPLAYS];
    size_t display_count;

    TweaksPowerSource power_sources[TWEAKS_MAX_POWER_SOURCES];
    size_t power_source_count;

    char startup_apps[TWEAKS_MAX_STARTUP_APPS][256];
    size_t startup_app_count;
} SystemTweaksInfo;

int system_tweaks_get(SystemTweaksInfo *info);

#endif
