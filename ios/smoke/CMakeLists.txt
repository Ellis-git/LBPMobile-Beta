cmake_minimum_required(VERSION 3.24)
project(ios_smoke LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 1) plain C executable (proves: compile + link against libSystem for iOS)
add_executable(smoke_c main.c)

# 2) C++ static lib + C++ executable (proves: libc++ / C++20)
add_library(smoke_cpp STATIC lib.cpp)
add_executable(smoke_cpp_exe main_cpp.cpp)
target_link_libraries(smoke_cpp_exe PRIVATE smoke_cpp)

# 2b) C program linked against the C++ static lib (cross-language link)
add_executable(smoke_c_link main_c_link.c)
target_link_libraries(smoke_c_link PRIVATE smoke_cpp)

# 3) dylib (proves: Mach-O dylib link, the shape the game actually builds as)
add_library(smoke_dylib SHARED lib.cpp)
