cmake_minimum_required(VERSION 3.16)
project(ForkX C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_compile_options(-Wall -Wextra -g)

add_executable(server
    server.c
    field.c
    bomb.c
    # client.c
)