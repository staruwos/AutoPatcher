cmake_minimum_required(VERSION 3.16)

project(AutoPatcher VERSION 1.0.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 6.0 REQUIRED COMPONENTS Widgets Network)

qt_standard_project_setup()

add_executable(AutoPatcher
    main.cpp
    autopatcher.cpp
    autopatcher.h
    autopatcher.ui
    miniz.c
    miniz.h
    UnzipHelper.h
    autopatcher.h autopatcher.cpp autopatcher.ui
)

target_link_libraries(AutoPatcher PRIVATE
    Qt6::Widgets
    Qt6::Network
)
