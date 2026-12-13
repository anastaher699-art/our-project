cmake_minimum_required(VERSION 3.16)
project(Calculator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

# Engine: no GUI dependency
add_library(engine STATIC Calculator.cpp)

# Engine tests
add_executable(engine_tests tests.cpp)
target_link_libraries(engine_tests PRIVATE engine)
enable_testing()
add_test(NAME engine_tests COMMAND engine_tests)

# GUI (Qt 5 or Qt 6)
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

add_executable(calculator
    main.cpp
    CalculatorGUI.cpp
    KeyboardHandler.cpp)
target_link_libraries(calculator PRIVATE engine Qt${QT_VERSION_MAJOR}::Widgets)
