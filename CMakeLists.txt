cmake_minimum_required(VERSION 3.16)
project(apos LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GPIOD REQUIRED IMPORTED_TARGET libgpiod)

# Picks Qt 6 if it's installed, otherwise Qt 5.
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

# C layer: HAL and drivers
add_library(apos_drivers STATIC hal.c lcd_driver.c input_driver.c)
target_include_directories(apos_drivers PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_options(apos_drivers PRIVATE -Wall -Wextra)
target_link_libraries(apos_drivers PUBLIC PkgConfig::GPIOD)

# C++ layer: Qt glue
add_library(apos_glue STATIC lcd_glue.cpp input_glue.cpp)
target_compile_options(apos_glue PRIVATE -Wall -Wextra)
target_link_libraries(apos_glue PUBLIC apos_drivers Qt${QT_VERSION_MAJOR}::Widgets)

add_executable(glue_test glue_test.cpp)
target_link_libraries(glue_test PRIVATE apos_glue)

# The standalone C tests, built here too (skipped if a file doesn't exist)
foreach(t hal_test hal_spi_test lcd_test input_test)
  if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${t}.c)
    add_executable(${t} ${t}.c)
    target_compile_options(${t} PRIVATE -Wall -Wextra)
    target_link_libraries(${t} PRIVATE apos_drivers)
  endif()
endforeach()