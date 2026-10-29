cmake_minimum_required(VERSION 3.16)

project(TabBarModule LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)

# TabBar Static Library

add_library(TabBar STATIC

    include/TabBar/Debug.hpp
    include/TabBar/TabBarStyle.h
    include/TabBar/TabBarWidget.h
    include/TabBar/TabAnimator.h
    src/TabAnimator.cpp
    src/TabBarWidget.cpp
)


target_include_directories(TabBar PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)


target_link_libraries(TabBar PUBLIC
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Components
)


# ============================
# Demo / Host Application
# ============================
add_executable(HostApplication
    demo/main.cpp
    demo/resources.qrc
)

add_subdirectory(Components)

target_link_libraries(HostApplication PRIVATE
    TabBar
)