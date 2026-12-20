#ifndef LINUXTNU_PACKAGE_MANAGER_H
#define LINUXTNU_PACKAGE_MANAGER_H

#include <stddef.h>

typedef enum
{
    PACKAGE_ACTION_LIST,
    PACKAGE_ACTION_SEARCH,
    PACKAGE_ACTION_INSTALL,
    PACKAGE_ACTION_REMOVE,
    PACKAGE_ACTION_UPDATE,
    PACKAGE_ACTION_UPGRADE
} PackageAction;

typedef struct
{
    const char *name;
    const char *package;
    const char *category;
} PackageCatalogEntry;

int package_manager_is_supported(void);

int package_manager_run(PackageAction action,
                        const char *argument);

size_t package_manager_catalog_count(void);

const PackageCatalogEntry *package_manager_catalog_get(size_t index);

int package_manager_package_is_available(const char *package);

int package_manager_package_is_installed(const char *package);

int package_manager_install_many(const char *const packages[],
                                 size_t count);

#endif
#ifndef LINUXTNU_PACKAGE_MANAGER_H
#define LINUXTNU_PACKAGE_MANAGER_H

typedef enum
{
    PACKAGE_ACTION_LIST,
    PACKAGE_ACTION_SEARCH,
    PACKAGE_ACTION_INSTALL,
    PACKAGE_ACTION_REMOVE,
    PACKAGE_ACTION_UPDATE,
    PACKAGE_ACTION_UPGRADE
} PackageAction;

int package_manager_is_supported(void);

int package_manager_run(PackageAction action,
                        const char *argument);

#endif
