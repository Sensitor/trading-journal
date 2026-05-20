cmake_minimum_required(VERSION 3.20)
project(nonogramme C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_executable(nonogramme
    main.c
    consoleIo.c
    consoleDisplay.c
    consoleInput.c
    consoleCommands.c
    consoleGridView.c
    services.c
    constraint_cell.c
    constraints.c
    dimension.c
    grid.c
    nonogram.c
)

target_include_directories(nonogramme PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_compile_options(nonogramme PRIVATE
    -Wall -Wextra -Wpedantic -Wshadow
    -Wstrict-prototypes -Wmissing-prototypes
)
