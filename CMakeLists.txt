cmake_minimum_required(VERSION 3.16)

project(TabBarModule LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)


# ============================
# TabBar Static Library
# ============================

add_library(TabBar STATIC

    include/TabBar/CustomButton.h
    include/TabBar/Debug.hpp
    include/TabBar/TabBarStyle.h
    include/TabBar/TabBarWidget.h
    include/TabBar/TabComponents.h
    include/TabBar/TitleText.h

    src/CustomButton.cpp
    src/TabBarWidget.cpp
    src/TabComponents.cpp
    src/TitleText.cpp
)


target_include_directories(TabBar PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)


target_link_libraries(TabBar PUBLIC
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
)


# ============================
# Demo / Host Application
# ============================

add_executable(HostApplication
    demo/main.cpp
    demo/resources.qrc
)

target_link_libraries(HostApplication PRIVATE
    TabBar
)