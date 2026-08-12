cmake_minimum_required(VERSION 3.16)

project(CustomTabBarDemo CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
# Find Qt6 packages
find_package(Qt6 COMPONENTS 
    Core 
    Gui 
    Widgets 
    REQUIRED
)

# Set Qt6 automoc, autorcc, and autouic
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Define the executable
add_executable(${PROJECT_NAME}
    demo/main.cpp
    src/TabBarWidget.cpp
    src/TabBarStyle.cpp
    src/CustomButton.cpp
    src/TabComponents.cpp
    src/TitleText.cpp
    include/TabBarWidget.h
    include/TabBarStyle.h
    include/TabComponents.h
    include/CustomButton.h
    include/TitleText.h
    include/Debug.hpp

)

# Link Qt6 libraries
target_link_libraries(${PROJECT_NAME}
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
)

# Include directories
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
