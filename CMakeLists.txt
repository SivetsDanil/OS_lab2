cmake_minimum_required(VERSION 3.20)
project(OS_lab2 C)

set(CMAKE_C_STANDARD 11)

find_package(Threads REQUIRED)

add_executable(lab2 main.c timsort.c)
target_link_libraries(lab2 Threads::Threads)
target_compile_options(lab2 PRIVATE -O2)
