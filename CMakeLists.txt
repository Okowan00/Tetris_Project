cmake_minimum_required(VERSION 3.16)
project(WitchCastleTetris CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/*.cpp)
add_executable(WitchCastleTetris ${SOURCES})
target_include_directories(WitchCastleTetris PRIVATE ${CMAKE_SOURCE_DIR}/src)

if(MSVC)
    target_compile_options(WitchCastleTetris PRIVATE /W4)
else()
    target_compile_options(WitchCastleTetris PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(WIN32)
    target_link_libraries(WitchCastleTetris PRIVATE winmm)   # BeepAudio의 PlaySound
endif()
