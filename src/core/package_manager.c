
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <errno.h>

#include "package_manager.h"

int package_manager_is_supported(void)
{
    return access("/usr/bin/apt-get", X_OK) == 0 &&
           access("/usr/bin/dpkg-query", X_OK) == 0;
}

static int run_process(char *const arguments[])
{
    pid_t child = fork();

    if (child < 0)
        return -1;

    if (child == 0)
    {
        execvp(arguments[0], arguments);
        _exit(127);
    }

    int status;

    while (waitpid(child, &status, 0) < 0)
    {
        if (errno != EINTR)
            return -1;
    }

    if (WIFEXITED(status))
        return WEXITSTATUS(status);

    if (WIFSIGNALED(status))
        return 128 + WTERMSIG(status);

    return -1;
}

int package_manager_run(PackageAction action,
                        const char *argument)
{
    if (!package_manager_is_supported())
        return -1;

    switch (action)
    {
        case PACKAGE_ACTION_LIST:
        {
            char *args[] = {
                "dpkg-query",
                "-W",
                "-f=${binary:Package}\\t${Version}\\n",
                NULL
            };

            return run_process(args);
        }

        case PACKAGE_ACTION_SEARCH:
        {
            if (argument == NULL || argument[0] == '\0')
                return -1;

            char *args[] = {
                "apt-cache",
                "search",
                "--",
                (char *)argument,
                NULL
            };

            return run_process(args);
        }

        case PACKAGE_ACTION_INSTALL:
        {
            if (argument == NULL || argument[0] == '\0')
                return -1;

            char *args[] = {
                "sudo",
                "apt-get",
                "install",
                "--",
                (char *)argument,
                NULL
            };

            return run_process(args);
        }

        case PACKAGE_ACTION_REMOVE:
        {
            if (argument == NULL || argument[0] == '\0')
                return -1;

            char *args[] = {
                "sudo",
                "apt-get",
                "remove",
                "--",
                (char *)argument,
                NULL
            };

            return run_process(args);
        }

        case PACKAGE_ACTION_UPDATE:
        {
            char *args[] = {
                "sudo",
                "apt-get",
                "update",
                NULL
            };

            return run_process(args);
        }

        case PACKAGE_ACTION_UPGRADE:
        {
            char *args[] = {
                "sudo",
                "apt-get",
                "upgrade",
                NULL
            };

            return run_process(args);
        }

        default:
            return -1;
    }
}
