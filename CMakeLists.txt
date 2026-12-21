cmake_minimum_required(VERSION 3.27)
project(website C)
set(CMAKE_C_STANDARD 99)

file(GLOB_RECURSE PROJECT_SOURCES src/*.c src/*.h)

add_executable(${PROJECT_NAME})
target_sources(${PROJECT_NAME} PRIVATE ${PROJECT_SOURCES})
