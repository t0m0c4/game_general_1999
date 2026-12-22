cmake_minimum_required(VERSION 3.21)
project(TheGeneral VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)

set(CORE_SOURCES
    src/core/Types.h
    src/core/GameData.h
    src/core/GameData.cpp
    src/core/WorldMap.h
    src/core/WorldMap.cpp
    src/core/Economy.h
    src/core/Economy.cpp
    src/core/Combat.h
    src/core/Combat.cpp
    src/core/AiController.h
    src/core/AiController.cpp
    src/core/GameEngine.h
    src/core/GameEngine.cpp
    src/core/Serialization.h
    src/core/Serialization.cpp
)

add_library(general_core STATIC ${CORE_SOURCES})
target_include_directories(general_core PUBLIC src)
target_link_libraries(general_core PUBLIC Qt6::Core Qt6::Gui)

if(MINGW)
    target_compile_options(general_core PRIVATE -Wall -Wextra -Wpedantic)
elseif(MSVC)
    target_compile_options(general_core PRIVATE /W4 /utf-8 /permissive-)
    target_compile_definitions(general_core PUBLIC NOMINMAX WIN32_LEAN_AND_MEAN)
endif()

set(UI_SOURCES
    src/ui/Theme.h
    src/ui/Theme.cpp
    src/ui/MapWidget.h
    src/ui/MapWidget.cpp
    src/ui/ChartWidget.h
    src/ui/ChartWidget.cpp
    src/ui/EconomyPanel.h
    src/ui/EconomyPanel.cpp
    src/ui/SciencePanel.h
    src/ui/SciencePanel.cpp
    src/ui/GeneralsPanel.h
    src/ui/GeneralsPanel.cpp
    src/ui/WorldPanel.h
    src/ui/WorldPanel.cpp
    src/ui/LogPanel.h
    src/ui/LogPanel.cpp
    src/ui/NewGameDialog.h
    src/ui/NewGameDialog.cpp
    src/ui/HireGeneralDialog.h
    src/ui/HireGeneralDialog.cpp
    src/ui/GodModeDialog.h
    src/ui/GodModeDialog.cpp
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
    src/ui/main.cpp
)

add_executable(TheGeneral WIN32 ${UI_SOURCES})
target_include_directories(TheGeneral PRIVATE src)
target_link_libraries(TheGeneral PRIVATE general_core Qt6::Widgets)

if(MINGW)
    target_compile_options(TheGeneral PRIVATE -Wall -Wextra -Wpedantic)
elseif(MSVC)
    target_compile_options(TheGeneral PRIVATE /W4 /utf-8 /permissive-)
endif()

add_executable(general_core_tests tests/core_tests.cpp)
target_link_libraries(general_core_tests PRIVATE general_core)
target_include_directories(general_core_tests PRIVATE src)
if(MINGW)
    target_compile_options(general_core_tests PRIVATE -Wall -Wextra -Wpedantic)
elseif(MSVC)
    target_compile_options(general_core_tests PRIVATE /W4 /utf-8 /permissive-)
endif()

enable_testing()
add_test(NAME CoreSimulationTests COMMAND general_core_tests)
