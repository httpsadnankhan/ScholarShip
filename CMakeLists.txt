cmake_minimum_required(VERSION 3.16)
project(ScholarMatchAI_CPP VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

qt_add_executable(ScholarMatchAI
    src/main.cpp
    src/mainwindow.h
    src/mainwindow.cpp
    src/models.h
    src/datastore.h
    src/datastore.cpp
    src/dsa.h
    src/dsa.cpp
)

target_link_libraries(ScholarMatchAI PRIVATE Qt6::Widgets)
