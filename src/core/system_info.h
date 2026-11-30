
#ifndef LINUXTNU_SYSTEM_INFO_H
#define LINUXTNU_SYSTEM_INFO_H

typedef struct
{
    // Basic system information
    char distribution[128];
    char kernel[128];
    char architecture[128];
    char hostname[256];

    // Processor information
    char cpu_model[256];
    int cpu_cores;

    // Memory information (KB)
    unsigned long long memory_total;
    unsigned long long memory_available;

    // System uptime (seconds)
    unsigned long long uptime;

    // Disk information (bytes)
    unsigned long long disk_total;
    unsigned long long disk_available;

    // Desktop environment
    char desktop_environment[128];

} SystemInfo;

int system_info_get(SystemInfo *info);

#endif
