cmake_minimum_required(VERSION 3.20)
project(colai VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(colai src/main.cpp)

find_package(Threads REQUIRED)
target_link_libraries(colai PRIVATE Threads::Threads)

if(WIN32)
  target_link_libraries(colai PRIVATE ws2_32)
  target_compile_definitions(colai PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
endif()

if(MSVC)
  target_compile_options(colai PRIVATE /W4)
else()
  target_compile_options(colai PRIVATE -Wall -Wextra -Wpedantic)
endif()
