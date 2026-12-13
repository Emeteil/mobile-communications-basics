cmake_minimum_required(VERSION 3.21)
project(rgr LANGUAGES C)

if(MINGW AND NOT GSL_ROOT_DIR)
    get_filename_component(compiler_directory "${CMAKE_C_COMPILER}" DIRECTORY)
    get_filename_component(GSL_ROOT_DIR "${compiler_directory}" DIRECTORY)
endif()

find_package(GSL REQUIRED)

add_executable(rgr
    src/main.c
    src/bit_sequence.c
    src/correlation.c
    src/crc.c
    src/gold.c
    src/plot.c
    src/signal_samples.c
    src/spectrum.c
)

target_include_directories(rgr PRIVATE include)
target_link_libraries(rgr PRIVATE GSL::gsl GSL::gslcblas)
set_target_properties(rgr PROPERTIES C_STANDARD 23 C_STANDARD_REQUIRED YES C_EXTENSIONS NO)

if(MSVC)
    target_compile_options(rgr PRIVATE /W4 /utf-8)
else()
    target_compile_options(rgr PRIVATE -Wall -Wextra -Wpedantic)
    target_link_libraries(rgr PRIVATE m)
endif()
