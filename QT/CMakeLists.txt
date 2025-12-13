cmake_minimum_required(VERSION 3.16)
project(mJpegPlayer VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Network)

set(SOURCES
    src/main.cpp
    src/MainWindow.cpp
    src/VideoGrid.cpp
    src/Camera.cpp
    src/MjpegDecoder.cpp
)

set(HEADERS
    src/MainWindow.h
    src/VideoGrid.h
    src/Camera.h
    src/MjpegDecoder.h
)

set(RESOURCES
    resources/resources.qrc
)

qt_add_executable(${PROJECT_NAME}
    ${SOURCES}
    ${HEADERS}
    ${RESOURCES}
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Network
)

target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/configuration.xml
     DESTINATION ${CMAKE_CURRENT_BINARY_DIR})

