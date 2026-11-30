#ifndef LINUXTNU_SYSTEM_INFO_H
#define LINUXTNU_SYSTEM_INFO_H

typedef struct
{
    char distribution[128];
    char kernel[128];
    char architecture[128];
    char hostname[256];

} SystemInfo;

int system_info_get(SystemInfo *info);

#endif
