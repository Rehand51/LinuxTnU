#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

#include "package_manager.h"

/* Daftar aplikasi yang tersedia di katalog */
static const PackageCatalogEntry application_catalog[] =
{
    {"Git", "git", "Development"},
    {"GCC Compiler", "gcc", "Development"},
    {"CMake", "cmake", "Development"},
    {"Python 3", "python3", "Development"},
    {"Neovim", "neovim", "Development"},

    {"htop", "htop", "System Utilities"},
    {"btop", "btop", "System Utilities"},
    {"curl", "curl", "System Utilities"},
    {"wget", "wget", "System Utilities"},
    {"tree", "tree", "System Utilities"},
    {"jq", "jq", "System Utilities"},

    {"OpenSSH Client", "openssh-client", "Networking"},
    {"OpenSSH Server", "openssh-server", "Networking"},

    {"Docker Engine (Distribution Package)", "docker.io", "Containers"},
    {"Docker Compose V2", "docker-compose-v2", "Containers"},

    {"VLC", "vlc", "Multimedia"},
    {"GIMP", "gimp", "Graphics"},
    {"Inkscape", "inkscape", "Graphics"},
    {"OBS Studio", "obs-studio", "Multimedia"}
};

#define CATALOG_COUNT \
    (sizeof(application_catalog) / sizeof(application_catalog[0]))

/* Mengecek apakah sistem menggunakan APT */
int package_manager_is_supported(void)
{
    return access("/usr/bin/apt-get", X_OK) == 0 &&
           access("/usr/bin/dpkg-query", X_OK) == 0;
}

/* Menunggu proses selesai dan mengambil status keluarnya */
static int wait_for_process(pid_t child)
{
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

/* Menjalankan perintah tanpa menggunakan shell */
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

    return wait_for_process(child);
}

/* Menjalankan perintah dan menyimpan output-nya ke buffer */
static int run_process_capture(char *const arguments[],
                               char *buffer,
                               size_t buffer_size)
{
    int pipe_fd[2];

    if (buffer == NULL || buffer_size == 0)
        return -1;

    buffer[0] = '\0';

    if (pipe(pipe_fd) < 0)
        return -1;

    pid_t child = fork();

    if (child < 0)
    {
        close(pipe_fd[0]);
        close(pipe_fd[1]);
        return -1;
    }

    if (child == 0)
    {
        close(pipe_fd[0]);

        if (dup2(pipe_fd[1], STDOUT_FILENO) < 0)
            _exit(127);

        close(pipe_fd[1]);

        execvp(arguments[0], arguments);
        _exit(127);
    }

    close(pipe_fd[1]);

    size_t used = 0;
    char temporary[256];
    ssize_t bytes_read;
    int read_error = 0;

    /* Membaca output dari proses anak */
    while ((bytes_read = read(pipe_fd[0],
                              temporary,
                              sizeof(temporary))) > 0)
    {
        size_t available = buffer_size - 1 - used;
        size_t copy_size = (size_t)bytes_read;

        if (copy_size > available)
            copy_size = available;

        if (copy_size > 0)
        {
            memcpy(buffer + used, temporary, copy_size);
            used += copy_size;
        }
    }

    if (bytes_read < 0)
        read_error = 1;

    close(pipe_fd[0]);

    buffer[used] = '\0';

    /* Tetap menunggu proses anak agar tidak meninggalkan zombie */
    int result = wait_for_process(child);

    if (read_error)
        return -1;

    return result;
}

/* Mengambil jumlah aplikasi dalam katalog */
size_t package_manager_catalog_count(void)
{
    return CATALOG_COUNT;
}

/* Mengambil informasi aplikasi berdasarkan indeks */
const PackageCatalogEntry *package_manager_catalog_get(size_t index)
{
    if (index >= CATALOG_COUNT)
        return NULL;

    return &application_catalog[index];
}

/* Mengecek apakah paket tersedia di repositori APT */
int package_manager_package_is_available(const char *package)
{
    if (!package_manager_is_supported() ||
        package == NULL ||
        package[0] == '\0')
    {
        return 0;
    }

    char *args[] =
    {
        "apt-cache",
        "show",
        (char *)package,
        NULL
    };

    char output[256];

    int result = run_process_capture(
        args,
        output,
        sizeof(output)
    );

    return result == 0 && output[0] != '\0';
}

/* Mengecek apakah paket sudah terpasang */
int package_manager_package_is_installed(const char *package)
{
    if (!package_manager_is_supported() ||
        package == NULL ||
        package[0] == '\0')
    {
        return 0;
    }

    char *args[] =
    {
        "dpkg-query",
        "-W",
        "-f=${db:Status-Status}",
        (char *)package,
        NULL
    };

    char output[128];

    int result = run_process_capture(
        args,
        output,
        sizeof(output)
    );

    return result == 0 && strcmp(output, "installed") == 0;
}

// Memasang beberapa paket sekaligus 
int package_manager_install_many(const char *const packages[],
                                 size_t count)
{
    if (!package_manager_is_supported() ||
        packages == NULL ||
        count == 0)
    {
        return -1;
    }

    char **args = calloc(count + 5, sizeof(char *));

    if (args == NULL)
        return -1;

    args[0] = "sudo";
    args[1] = "apt-get";
    args[2] = "install";
    args[3] = "--";

    for (size_t i = 0; i < count; i++)
    {
        if (packages[i] == NULL || packages[i][0] == '\0')
        {
            free(args);
            return -1;
        }

        args[i + 4] = (char *)packages[i];
    }

    args[count + 4] = NULL;

    int result = run_process(args);

    free(args);

    return result;
}

/* Menjalankan operasi package manager */
int package_manager_run(PackageAction action,
                        const char *argument)
{
    if (!package_manager_is_supported())
        return -1;

    switch (action)
    {
        case PACKAGE_ACTION_LIST:
        {
            char *args[] =
            {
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

            char *args[] =
            {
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

            char *args[] =
            {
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

            char *args[] =
            {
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
            char *args[] =
            {
                "sudo",
                "apt-get",
                "update",
                NULL
            };

            return run_process(args);
        }

        case PACKAGE_ACTION_UPGRADE:
        {
            char *args[] =
            {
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
