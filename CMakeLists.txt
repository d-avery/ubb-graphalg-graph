cmake_minimum_required(VERSION 4.4)

project(Lab2 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(Lab2 main.cpp
        GraphLab4Impl.cpp
        GraphLab1Impl.cpp
        GraphLab2Impl.cpp
        GraphLab3Impl.cpp)

target_include_directories(Lab2 PRIVATE "/home/david/Documents/UBB/DSA Libraries")

if (CMAKE_CXX_COMPILER_ID MATCHES "Clang" AND CMAKE_BUILD_TYPE STREQUAL "Debug")
    target_compile_options(Lab2 PRIVATE
            -fsanitize=address,undefined
            -fsanitize=implicit-signed-integer-truncation
            -fsanitize=implicit-unsigned-integer-truncation
            -fsanitize=float-divide-by-zero
            -fno-omit-frame-pointer
            -fno-sanitize-recover=all
    )
    target_link_options(Lab2 PRIVATE
            -fsanitize=address,undefined
            -fsanitize=implicit-signed-integer-truncation
            -fsanitize=implicit-unsigned-integer-truncation
            -fsanitize=float-divide-by-zero
    )
endif ()