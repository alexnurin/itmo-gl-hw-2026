cmake_minimum_required(VERSION 3.16)
project(itmo-gl-hw-2026 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets OpenGL OpenGLWidgets)

add_executable(itmo-gl-hw-2026
    main.cpp
    window.cpp window.h
    fractalwidget.cpp fractalwidget.h
    openglwidget.cpp openglwidget.h
    resources.qrc
    shaders/sierpinski.vs shaders/sierpinski.fs
)

target_link_libraries(itmo-gl-hw-2026 PRIVATE Qt6::Widgets Qt6::OpenGL Qt6::OpenGLWidgets)

if(MSVC)
    target_compile_options(itmo-gl-hw-2026 PRIVATE /utf-8)
endif()
