
#ifndef LINUXTNU_FILE_ACTIVITY_H
#define LINUXTNU_FILE_ACTIVITY_H

#include <limits.h>
#include <stddef.h>
#include <sys/types.h>
#include <time.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

#define FILE_ACTIVITY_MAX_RESULTS 200

typedef enum
{
    FILE_ACTIVITY_MODIFIED,
    FILE_ACTIVITY_CREATED
} FileActivityMode;

typedef struct
{
    char path[PATH_MAX];
    time_t timestamp;
    off_t size;
} FileActivityEntry;

typedef struct
{
    FileActivityEntry *entries;
    size_t count;
    size_t scanned_files;
    size_t skipped_entries;
    int creation_time_supported;
} FileActivityList;

int file_activity_scan(const char *directory,
                       FileActivityMode mode,
                       FileActivityList *result);

void file_activity_free(FileActivityList *result);

#endif
