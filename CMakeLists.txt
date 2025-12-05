cmake_minimum_required(VERSION 3.16)
project(tapo-view VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)
find_package(X11 REQUIRED)

set(SOURCES
    src/main.cpp
    src/mainwindow.cpp
    src/mainwindow.h
    src/videopane.cpp
    src/videopane.h
    src/configmanager.cpp
    src/configmanager.h
    src/recordingmanager.cpp
    src/recordingmanager.h
    src/settingsdialog.cpp
    src/settingsdialog.h
    src/cameraconfig.h
    src/logger.cpp
    src/logger.h
)

add_executable(${PROJECT_NAME} ${SOURCES})

target_include_directories(${PROJECT_NAME} PRIVATE
    ${X11_INCLUDE_DIR}
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    ${X11_LIBRARIES}
)

install(TARGETS ${PROJECT_NAME} DESTINATION bin)
