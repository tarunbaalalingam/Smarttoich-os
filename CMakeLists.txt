cmake_minimum_required(VERSION 3.25)

project(SmartTouchOS VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 Network Pdf QuickDialogs2 Multimedia)

qt_standard_project_setup()

find_package(OpenSSL REQUIRED COMPONENTS Crypto)

add_subdirectory(apps/desktop)
