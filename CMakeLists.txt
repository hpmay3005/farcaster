cmake_minimum_required(VERSION 3.10)
project(farcaster)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Include directories
include_directories(include)

file(GLOB_RECURSE SOURCES "src/*.cpp")

add_executable(farcaster main.cpp benchmark.cpp ${SOURCES})

target_compile_options(farcaster PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/O2 /arch:AVX2 /fp:fast>
    $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-O3 -march=native>
)

#target_compile_options(farcaster PRIVATE
#    $<$<CXX_COMPILER_ID:MSVC>:/O2 >
#    $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-O3>
#)
