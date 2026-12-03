cmake_minimum_required(VERSION 3.21)
project(
  seedee
  VERSION 0.1.0
  LANGUAGES C)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(SEEDEE_WARNINGS
    -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion
    -Wcast-qual -Wcast-align -Wpointer-arith -Wformat=2 -Wundef
    -Wwrite-strings -Wstrict-prototypes -Wmissing-prototypes
    -Wmissing-declarations -Wold-style-definition -Wredundant-decls
    -Wnested-externs -Wswitch-enum -Wvla)

file(GLOB LIB_SOURCES CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/src/*.c)
list(REMOVE_ITEM LIB_SOURCES ${PROJECT_SOURCE_DIR}/src/main.c)

add_library(seedee_core STATIC ${LIB_SOURCES})
target_include_directories(seedee_core PUBLIC ${PROJECT_SOURCE_DIR}/include)
target_compile_options(seedee_core PRIVATE ${SEEDEE_WARNINGS})

add_executable(seedee src/main.c)
target_link_libraries(seedee PRIVATE seedee_core)
target_compile_options(seedee PRIVATE ${SEEDEE_WARNINGS})

option(SEEDEE_BUILD_TESTS "Build unit tests" ON)
if(SEEDEE_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
