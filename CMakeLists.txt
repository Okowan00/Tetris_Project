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

if(WIN32)
    target_link_libraries(WitchCastleTetris PRIVATE winmm)   # BeepAudio의 PlaySound
endif()

include(CTest)
if(BUILD_TESTING)
    set(REGRESSION_SOURCES ${SOURCES})
    list(REMOVE_ITEM REGRESSION_SOURCES "${CMAKE_SOURCE_DIR}/src/app/main.cpp")
    add_executable(WitchCastleTetrisRegression tests/Regression.cpp ${REGRESSION_SOURCES})
    target_include_directories(WitchCastleTetrisRegression PRIVATE ${CMAKE_SOURCE_DIR}/src)
    if(WIN32)
        target_link_libraries(WitchCastleTetrisRegression PRIVATE winmm)
    endif()
    add_test(NAME WitchCastleTetrisRegression COMMAND WitchCastleTetrisRegression)
    set_tests_properties(WitchCastleTetrisRegression PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
endif()
