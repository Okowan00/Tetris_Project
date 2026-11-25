cmake_minimum_required(VERSION 3.16)
project(WitchCastleTetris CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/*.cpp)
add_executable(WitchCastleTetris ${SOURCES})
target_include_directories(WitchCastleTetris PRIVATE ${CMAKE_SOURCE_DIR}/src)

if(MSVC)
    target_compile_options(WitchCastleTetris PRIVATE /W4)
else()
    target_compile_options(WitchCastleTetris PRIVATE -Wall -Wextra -Wpedantic)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(WitchCastleTetrisRegression
        tests/Regression.cpp
        src/core/Board.cpp
        src/core/PieceGenerator.cpp
        src/core/Playfield.cpp
        src/core/Tetromino.cpp
        src/curse/Curse.cpp
        src/curse/CurseBook.cpp
        src/curse/Effect.cpp
        src/curse/Trigger.cpp
        src/platform/Console.cpp
        src/platform/PosixConsole.cpp
        src/platform/ResourcePath.cpp
        src/platform/TextUtil.cpp
        src/platform/WinConsole.cpp
        src/scene/Animation.cpp
        src/scene/AnimationFile.cpp
        src/scene/Characters.cpp
        src/scene/CurseBorder.cpp
        src/scene/PlayView.cpp
        src/scene/RoomPlay.cpp
        src/scene/RoomProgress.cpp
        src/scene/Sprite.cpp
        src/scene/SpriteView.cpp
    )
    target_include_directories(WitchCastleTetrisRegression PRIVATE src)
    add_test(NAME WitchCastleTetrisRegression COMMAND WitchCastleTetrisRegression)
    set_tests_properties(WitchCastleTetrisRegression PROPERTIES TIMEOUT 15)
endif()
