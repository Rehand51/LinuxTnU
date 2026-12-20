cmake_minimum_required(VERSION 3.16)

project(LinuxTnU
    VERSION 0.1.0
    LANGUAGES C
)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

set(CURSES_NEED_WIDE TRUE)
find_package(Curses REQUIRED)

add_executable(linuxtnu
    src/main.c

    # Bagian antarmuka terminal
    src/cli/menu.c
    src/cli/system_info_view.c
    src/cli/file_activity_view.c
    src/cli/package_manager_view.c
    src/cli/system_tweaks_view.c
    src/cli/maintenance_view.c

    # Bagian logika utama aplikasi
    src/core/system_info.c
    src/core/file_activity.c
    src/core/package_manager.c
    src/core/system_tweaks.c
    src/core/maintenance.c
)

target_include_directories(linuxtnu PRIVATE
    ${CURSES_INCLUDE_DIRS}
)

target_link_libraries(linuxtnu PRIVATE
    ${CURSES_LIBRARIES}
)
