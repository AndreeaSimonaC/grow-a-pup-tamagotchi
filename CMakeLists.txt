
cmake_minimum_required(VERSION 3.20)

project(GrowAPup LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SDL3 CONFIG REQUIRED)

add_executable(GrowAPup
    platform/desktop/main.cpp
    platform/desktop/DesktopRenderer.cpp
)

target_link_libraries(GrowAPup PRIVATE SDL3::SDL3)
target_include_directories(GrowAPup PRIVATE
    src/core
    platform/desktop
)