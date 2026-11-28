cmake_minimum_required(VERSION 3.10)
project(ChessEngine LANGUAGES CXX)

include(CTest)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O3 -march=native -mpopcnt")
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -g -march=native")
set(CMAKE_EXE_LINKER_FLAGS "-static -static-libgcc -static-libstdc++")
add_definitions(-DSFML_STATIC)

# --- 1. Fathom static library ---
add_library(fathom STATIC IMPORTED)
set_target_properties(fathom PROPERTIES
    IMPORTED_LOCATION "${CMAKE_SOURCE_DIR}/Engine/endgame/Fathom/src/libtbprobe.a"
)

# --- 2. Core Engine library (No SFML/GUI dependencies) ---
set(ENGINE_SOURCES
    Engine/TTEntry.cpp
    Engine/Board.cpp
    Engine/PieceType.cpp
    Engine/pieceColor.cpp
    Engine/MoveGenerator.cpp
    Engine/Move.cpp
    Engine/MoveTree.cpp
    Engine/Search.cpp
    Engine/Evaluator.cpp
)

add_library(engine_core STATIC ${ENGINE_SOURCES})
target_include_directories(engine_core PUBLIC
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/Engine/endgame/Fathom/src
    ${CMAKE_SOURCE_DIR}
)
target_link_libraries(engine_core PUBLIC fathom)

# --- 3. Main GUI Executable ---
set(GUI_SOURCES
    GUI/Piece.cpp
    GUI/GUI.cpp
    GUI/ChessGUI.cpp
    GUI/MultiplayerChessGUI.cpp
    GUI/TextBox.cpp
    GUI/Button.cpp
    main.cpp
)

add_executable(ChessEngine ${GUI_SOURCES})

find_package(SFML 3 REQUIRED COMPONENTS Graphics Window Network System)
target_link_libraries(ChessEngine PRIVATE
    engine_core
    SFML::Graphics
    SFML::Window
    SFML::System
    SFML::Network
)

# --- 4. Performance Tests ---
if(BUILD_TESTING)
    add_executable(perf_tests Tests/PerformanceTests.cpp)
    target_link_libraries(perf_tests PRIVATE engine_core)

    # Uncomment once Tests/PerformanceTests.cpp accepts these arguments:
    add_test(NAME Perft_StartPos_D6 COMMAND perf_tests perft startpos 6)
    add_test(NAME Perft_Kiwipete_D5 COMMAND perf_tests perft kiwipete 5)
    add_test(NAME Perft_RandomPos1_D5 COMMAND perf_tests perft randomPosition1 5)
    add_test(NAME Perft_RandomPos2_D5 COMMAND perf_tests perft randomPosition2 5)
    add_test(NAME Perft_RandomPos3_D5 COMMAND perf_tests perft randomPosition3 5)
    add_test(NAME Search_Bench COMMAND perf_tests search startpos 5)
endif()

