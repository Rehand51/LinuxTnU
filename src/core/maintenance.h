#ifndef LINUXTNU_MAINTENANCE_H
#define LINUXTNU_MAINTENANCE_H

#include <stdint.h>

typedef struct
{
    uint64_t disk_total_bytes;
    uint64_t disk_available_bytes;
    uint64_t apt_cache_bytes;
    unsigned int failed_service_count;

    int disk_info_available;
    int apt_cache_info_available;
    int failed_services_info_available;
} MaintenanceInfo;

int maintenance_get_info(MaintenanceInfo *info);

#endif
