cmake_minimum_required(VERSION 3.21)
project(
  seedee
  VERSION 0.1.0
  LANGUAGES C)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include_directories(${PROJECT_SOURCE_DIR}/include)

file(GLOB SOURCES CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/src/*.c")

add_executable(${PROJECT_NAME} ${SOURCES})

target_include_directories(${PROJECT_NAME}
                           PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)

# Warnings considered good practice for C code
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(
    ${PROJECT_NAME}
    PRIVATE -Wall
            -Wextra
            -Wpedantic
            -Wshadow
            -Wconversion
            -Wsign-conversion
            -Wcast-qual
            -Wcast-align
            -Wpointer-arith
            -Wformat=2
            -Wundef
            -Wwrite-strings
            -Wstrict-prototypes
            -Wmissing-prototypes
            -Wmissing-declarations
            -Wold-style-definition
            -Wredundant-decls
            -Wnested-externs
            -Wswitch-enum
            -Wvla)
elseif(MSVC)
  target_compile_options(${PROJECT_NAME} PRIVATE /W4)
endif()
