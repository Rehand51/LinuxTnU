
cmake_minimum_required(VERSION 3.16)

project(LinuxTnU
    VERSION 0.1.0
    LANGUAGES C
)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CURSES_NEED_WIDE TRUE)
find_package(Curses REQUIRED)

add_executable(linuxtnu
    src/main.c
    src/cli/menu.c
    src/cli/system_info_view.c
    src/core/system_info.c
)

target_include_directories(linuxtnu PRIVATE
    ${CURSES_INCLUDE_DIRS}
)

target_link_libraries(linuxtnu PRIVATE
    ${CURSES_LIBRARIES}
)
