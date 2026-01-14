cmake_minimum_required(VERSION 3.10)

project(HPScrapper)

# Specify the required C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# Aggressive optimization flags for maximum performance
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -march=native -mtune=native -flto -ffast-math -funroll-loops -finline-functions -fomit-frame-pointer -DNDEBUG")
set(CMAKE_CXX_FLAGS_DEBUG "-O0 -g -Wall -Wextra")

# Enable Link Time Optimization
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION TRUE)

# Default to Release build if not specified
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Include directories for libcurl, libuv, and lexbor
include_directories(/usr/include)

# Include directories for lexbor (adjust if the headers are located elsewhere)
include_directories(/usr/include/lexbor)

# Link directories for libcurl and libuv (On Ubuntu, they are often in these directories)
link_directories(/usr/lib/x86_64-linux-gnu)

# Link directories for lexbor (adjust if the libraries are located elsewhere)
link_directories(/usr/lib)

# Build specific examples that have main functions
set(EXAMPLES_WITH_MAIN 
    "examples/example1.cpp"
    "examples/benchmark.cpp"
    "examples/example_optimized.cpp"
)

foreach(example_src ${EXAMPLES_WITH_MAIN})
    get_filename_component(example_name ${example_src} NAME_WE)
    add_executable(${example_name} ${example_src})
    target_link_libraries(${example_name} curl uv lexbor)
endforeach()

# For backward compatibility, create HPScrapper as example1
add_executable(${PROJECT_NAME} "examples/example1.cpp")
target_link_libraries(${PROJECT_NAME} curl uv lexbor)
