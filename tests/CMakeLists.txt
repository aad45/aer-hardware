cmake_minimum_required(VERSION 3.28)
project(glass_host_tests LANGUAGES C)

enable_testing()

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(GLASS_TEST_SANITIZERS "Enable address and undefined behavior checks" ON)

add_library(glass_test_options INTERFACE)

if(MSVC)
    target_compile_options(glass_test_options INTERFACE /W4 /WX)
elseif(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(glass_test_options INTERFACE -Wall -Wextra -Werror)
endif()

if(GLASS_TEST_SANITIZERS)
    if(NOT CMAKE_C_COMPILER_ID MATCHES "GNU|Clang" OR MSVC)
        message(FATAL_ERROR "Host sanitizer tests require GCC or Clang with the GNU command-line interface")
    endif()

    target_compile_options(glass_test_options INTERFACE -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
    target_link_options(glass_test_options INTERFACE -fsanitize=address,undefined -fno-sanitize-recover=all)
endif()

function(add_glass_test test_name test_file module)
    add_executable(${test_name} ${test_file})
    target_link_libraries(${test_name} PRIVATE ${module} unity glass_test_options)

    add_test(NAME ${test_name} COMMAND ${test_name})
    set_tests_properties(${test_name} PROPERTIES TIMEOUT 10 LABELS "host;${module}")
endfunction()

add_library(unity STATIC unity/unity.c)
target_include_directories(unity PUBLIC unity)
target_link_libraries(unity PRIVATE glass_test_options)

add_library(glass_graphics STATIC ../src/graphics/framebuffer.c)
target_include_directories(glass_graphics PUBLIC ../src/graphics)
target_link_libraries(glass_graphics PRIVATE glass_test_options)

add_glass_test(framebuffer_test framebuffer_test.c glass_graphics)

add_library(glass_font STATIC ../src/graphics/font.c ../src/graphics/font_8x8.c)
target_include_directories(glass_font PUBLIC ../src/graphics)
target_link_libraries(glass_font PRIVATE glass_test_options)
add_glass_test(font_test font_test.c glass_font)

add_library(glass_text STATIC ../src/graphics/text.c)
target_include_directories(glass_text PUBLIC ../src/graphics)
target_link_libraries(glass_text PUBLIC glass_graphics glass_font PRIVATE glass_test_options)
add_glass_test(text_test text_test.c glass_text)

add_library(glass_text_layout STATIC ../src/graphics/text_layout.c)
target_include_directories(glass_text_layout PUBLIC ../src/graphics)
target_link_libraries(glass_text_layout PUBLIC glass_text PRIVATE glass_test_options)
add_glass_test(text_layout_test text_layout_test.c glass_text_layout)

add_library(glass_text_pager STATIC ../src/ui/text_pager.c)
target_include_directories(glass_text_pager PUBLIC ../src/ui)
target_link_libraries(glass_text_pager PUBLIC glass_text_layout PRIVATE glass_test_options)
add_glass_test(text_pager_test text_pager_test.c glass_text_pager)

add_library(glass_clock_text STATIC ../src/ui/clock_text.c)
target_include_directories(glass_clock_text PUBLIC ../src/ui)
target_link_libraries(glass_clock_text PRIVATE glass_test_options)
add_glass_test(clock_text_test clock_text_test.c glass_clock_text)

add_library(glass_status_bar STATIC ../src/ui/status_bar.c)
target_include_directories(glass_status_bar PUBLIC ../src/ui)
target_link_libraries(glass_status_bar PUBLIC glass_clock_text glass_text PRIVATE glass_test_options)
add_glass_test(status_bar_test status_bar_test.c glass_status_bar)

add_library(glass_clock STATIC ../src/time/clock.c)
target_include_directories(glass_clock PUBLIC ../src/time)
target_link_libraries(glass_clock PRIVATE glass_test_options)
add_glass_test(clock_test clock_test.c glass_clock)

find_package(SDL3 3.4 CONFIG REQUIRED)

add_library(glass_preview_time STATIC ../tools/preview/preview_time.c)
target_include_directories(glass_preview_time PUBLIC ../tools/preview)
target_link_libraries(glass_preview_time PUBLIC SDL3::Headers PRIVATE glass_test_options)
add_glass_test(preview_time_test preview_time_test.c glass_preview_time)

add_library(glass_preview_input STATIC ../tools/preview/preview_input.c)
target_include_directories(glass_preview_input PUBLIC ../tools/preview)
target_link_libraries(glass_preview_input PUBLIC SDL3::Headers PRIVATE glass_test_options)
add_glass_test(preview_input_test preview_input_test.c glass_preview_input)

add_library(glass_preview STATIC ../tools/preview/preview.c)
target_include_directories(glass_preview PUBLIC ../tools/preview)
target_include_directories(glass_preview PRIVATE ../src/graphics)
target_link_libraries(glass_preview PUBLIC SDL3::Headers glass_preview_input PRIVATE glass_test_options)

add_glass_test(preview_test preview_test.c glass_preview)
target_link_libraries(preview_test PRIVATE glass_graphics)
add_glass_test(preview_sdl_test preview_sdl_test.c glass_preview)
target_link_libraries(preview_sdl_test PRIVATE SDL3::SDL3 glass_graphics)
set_tests_properties(preview_sdl_test PROPERTIES LABELS "host;integration;headless")

add_library(glass_preview_entry STATIC ../tools/preview/main.c)
target_include_directories(glass_preview_entry PUBLIC ../tools/preview ../src/graphics)
target_compile_definitions(glass_preview_entry PRIVATE SDL_MAIN_HANDLED main=glass_preview_main)
target_link_libraries(glass_preview_entry PUBLIC SDL3::Headers PRIVATE glass_test_options)

add_glass_test(preview_main_test preview_main_test.c glass_preview_entry)
target_link_libraries(preview_main_test PRIVATE glass_font)

add_executable(glass_preview_app ../tools/preview/main.c)
target_link_libraries(glass_preview_app PRIVATE glass_preview glass_preview_time glass_text_pager glass_status_bar SDL3::SDL3 glass_test_options)
