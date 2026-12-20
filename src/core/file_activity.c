#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <linux/stat.h>

#include "file_activity.h"

#define FILE_ACTIVITY_MAX_DEPTH 32

typedef struct
{
    FileActivityList *result;
    FileActivityMode mode;
} ScanContext;

static int compare_entries(const void *a, const void *b)
{
    const FileActivityEntry *first = a;
    const FileActivityEntry *second = b;

    if (first->timestamp < second->timestamp)
        return 1;

    if (first->timestamp > second->timestamp)
        return -1;

    return 0;
}

static void add_entry(ScanContext *context,
                      const char *path,
                      time_t timestamp,
                      off_t size)
{
    FileActivityList *result = context->result;
    size_t index;

    if (result->count < FILE_ACTIVITY_MAX_RESULTS)
    {
        index = result->count++;
    }
    else
    {
        // Find the oldest currently stored result.
        index = 0;

        for (size_t i = 1; i < result->count; i++)
        {
            if (result->entries[i].timestamp <
                result->entries[index].timestamp)
            {
                index = i;
            }
        }

        // Ignore this file if it is older than every stored result.
        if (timestamp <= result->entries[index].timestamp)
            return;
    }

    snprintf(result->entries[index].path,
             sizeof(result->entries[index].path),
             "%s", path);

    result->entries[index].timestamp = timestamp;
    result->entries[index].size = size;
}

static int get_creation_time(const char *path, time_t *timestamp)
{
    struct statx file_info;

    memset(&file_info, 0, sizeof(file_info));

    if (statx(AT_FDCWD,
              path,
              AT_SYMLINK_NOFOLLOW,
              STATX_BTIME,
              &file_info) != 0)
    {
        return -1;
    }

    if (!(file_info.stx_mask & STATX_BTIME))
        return -1;

    *timestamp = (time_t)file_info.stx_btime.tv_sec;

    return 0;
}

static void scan_directory(const char *directory,
                           unsigned int depth,
                           ScanContext *context)
{
    if (depth > FILE_ACTIVITY_MAX_DEPTH)
    {
        context->result->skipped_entries++;
        return;
    }

    DIR *dir = opendir(directory);

    if (dir == NULL)
    {
        context->result->skipped_entries++;
        return;
    }

    struct dirent *entry;

    while (1)
    {
        errno = 0;
        entry = readdir(dir);

        if (entry == NULL)
        {
            if (errno != 0)
                context->result->skipped_entries++;

            break;
        }

        if (strcmp(entry->d_name, ".") == 0 ||
            strcmp(entry->d_name, "..") == 0)
        {
            continue;
        }

        char path[PATH_MAX];

        int length = snprintf(path, sizeof(path),
                              "%s/%s",
                              directory, entry->d_name);

        if (length < 0 || (size_t)length >= sizeof(path))
        {
            context->result->skipped_entries++;
            continue;
        }

        struct stat file_info;

        if (lstat(path, &file_info) != 0)
        {
            context->result->skipped_entries++;
            continue;
        }

        // Recurse into actual directories only.
        // Symbolic links are deliberately not followed.
        if (S_ISDIR(file_info.st_mode))
        {
            scan_directory(path, depth + 1, context);
            continue;
        }

        if (!S_ISREG(file_info.st_mode))
            continue;

        context->result->scanned_files++;

        time_t timestamp;

        if (context->mode == FILE_ACTIVITY_MODIFIED)
        {
            timestamp = file_info.st_mtime;
        }
        else
        {
            if (get_creation_time(path, &timestamp) != 0)
                continue;

            context->result->creation_time_supported = 1;
        }

        add_entry(context,
                  path,
                  timestamp,
                  file_info.st_size);
    }

    closedir(dir);
}

int file_activity_scan(const char *directory,
                       FileActivityMode mode,
                       FileActivityList *result)
{
    if (directory == NULL ||
        directory[0] == '\0' ||
        result == NULL)
    {
        return -1;
    }

    if (mode != FILE_ACTIVITY_MODIFIED &&
        mode != FILE_ACTIVITY_CREATED)
    {
        return -1;
    }

    memset(result, 0, sizeof(*result));

    struct stat directory_info;

    if (stat(directory, &directory_info) != 0 ||
        !S_ISDIR(directory_info.st_mode))
    {
        return -1;
    }

    result->entries = calloc(FILE_ACTIVITY_MAX_RESULTS,
                             sizeof(FileActivityEntry));

    if (result->entries == NULL)
        return -1;

    ScanContext context = {
        .result = result,
        .mode = mode
    };

    scan_directory(directory, 0, &context);

    qsort(result->entries,
          result->count,
          sizeof(FileActivityEntry),
          compare_entries);

    return 0;
}

void file_activity_free(FileActivityList *result)
{
    if (result == NULL)
        return;

    free(result->entries);

    memset(result, 0, sizeof(*result));
}
