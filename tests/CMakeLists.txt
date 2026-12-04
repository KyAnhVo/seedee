include(CheckLinkerFlag)

add_executable(seedee_tests
  main.c
  test_util.c
  test_cd_stack.c
  test_filecursor.c)

target_link_libraries(seedee_tests PRIVATE seedee_core)

# SYSTEM: suppress warnings originating inside the vendored header
target_include_directories(seedee_tests SYSTEM PRIVATE ${PROJECT_SOURCE_DIR}/vendor)

# Lighter warnings than the main code; utest macros trip several of SEEDEE_WARNINGS
target_compile_options(seedee_tests PRIVATE -Wall -Wextra -g)

# ASan/UBSan if the runtimes are installed (Fedora: libasan, libubsan)
check_linker_flag(C "-fsanitize=address,undefined" SEEDEE_HAVE_SANITIZERS)
if(SEEDEE_HAVE_SANITIZERS)
  target_compile_options(seedee_tests PRIVATE
    -fsanitize=address,undefined -fno-omit-frame-pointer)
  target_link_options(seedee_tests PRIVATE -fsanitize=address,undefined)
else()
  message(STATUS "Sanitizer runtimes not found; building tests without ASan/UBSan")
endif()

add_test(NAME seedee_tests COMMAND seedee_tests)
