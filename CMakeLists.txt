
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

find_package(PNG REQUIRED)
configure_file(assets/branding/splash.png assets/branding/splash.png COPYONLY)
configure_file(assets/sprites/start.png assets/sprites/start.png COPYONLY)
target_sources(GrowAPup PRIVATE platform/desktop/DesktopCanvas.cpp)
target_include_directories(GrowAPup PRIVATE src/screens)
target_link_libraries(GrowAPup PRIVATE PNG::PNG)

include(CTest)
if(BUILD_TESTING)
    add_executable(SplashTests tests/SplashTests.cpp platform/desktop/DesktopCanvas.cpp)
    target_include_directories(SplashTests PRIVATE src/screens platform/desktop)
    target_link_libraries(SplashTests PRIVATE SDL3::SDL3 PNG::PNG)
    add_test(NAME Splash COMMAND SplashTests)
endif()

if(BUILD_TESTING)
    add_executable(StartTests tests/StartTests.cpp platform/desktop/DesktopCanvas.cpp)
    target_include_directories(StartTests PRIVATE src/screens platform/desktop)
    target_link_libraries(StartTests PRIVATE SDL3::SDL3 PNG::PNG)
    add_test(NAME Start COMMAND StartTests)
endif()

configure_file(assets/sprites/customize.png assets/sprites/customize.png COPYONLY)
if(BUILD_TESTING)
    add_executable(CustomizeTests tests/CustomizeTests.cpp platform/desktop/DesktopCanvas.cpp)
    target_include_directories(CustomizeTests PRIVATE src/screens platform/desktop)
    target_link_libraries(CustomizeTests PRIVATE SDL3::SDL3 PNG::PNG)
    add_test(NAME Customize COMMAND CustomizeTests)
endif()

if(BUILD_TESTING)
    add_executable(NameTests tests/NameTests.cpp platform/desktop/DesktopCanvas.cpp)
    target_include_directories(NameTests PRIVATE src/screens platform/desktop)
    target_link_libraries(NameTests PRIVATE SDL3::SDL3 PNG::PNG)
    add_test(NAME Name COMMAND NameTests)
endif()

configure_file(assets/sprites/home.png assets/sprites/home.png COPYONLY)
if(BUILD_TESTING)
    add_executable(HomeTests tests/HomeTests.cpp platform/desktop/DesktopCanvas.cpp)
    target_include_directories(HomeTests PRIVATE src/screens platform/desktop)
    target_link_libraries(HomeTests PRIVATE SDL3::SDL3 PNG::PNG)
    add_test(NAME Home COMMAND HomeTests)
endif()
