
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
