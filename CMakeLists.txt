cmake_minimum_required(VERSION 3.24)
project(MonkeyTyper LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Turn this off to build and test only the game rules, without downloading SFML.
option(MONKEYTYPER_BUILD_GAME "Build the SFML game executable" ON)

# The rules of the game: no graphics, no keyboard, so they can be unit tested anywhere.
add_library(typing_core
        src/Config.cpp
        src/Storage.cpp
        src/TypingSession.cpp)
target_include_directories(typing_core PUBLIC src)
if(MSVC)
    target_compile_options(typing_core PRIVATE /W4)
else()
    target_compile_options(typing_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()
add_executable(core_tests tests/core_tests.cpp)
target_link_libraries(core_tests PRIVATE typing_core)
add_test(NAME core_tests COMMAND core_tests)

if(MONKEYTYPER_BUILD_GAME)
    # SFML is downloaded and built with the project, so nothing has to be installed by hand.
    include(FetchContent)
    set(SFML_BUILD_AUDIO OFF CACHE BOOL "" FORCE)
    set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(SFML
            GIT_REPOSITORY https://github.com/SFML/SFML.git
            GIT_TAG 3.0.2
            GIT_SHALLOW ON
            EXCLUDE_FROM_ALL
            SYSTEM)
    FetchContent_MakeAvailable(SFML)

    add_executable(MonkeyTyper
            src/main.cpp
            src/Game.cpp)
    target_link_libraries(MonkeyTyper PRIVATE typing_core SFML::Graphics)

    # The game looks for the "assets" folder next to the executable.
    add_custom_command(TARGET MonkeyTyper POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:MonkeyTyper>/assets)
endif()
