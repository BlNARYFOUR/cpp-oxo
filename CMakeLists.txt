cmake_minimum_required(VERSION 3.20)
project(cpp_async_oxo LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(OXO_BUILD_GAME "Build the graphical game (downloads raylib)" ON)

add_subdirectory(third_party/cpp-tiny-di-container)

# An OBJECT library keeps the DI module translation units in every executable;
# a static library could let the linker drop their registrations.
add_library(oxo_core OBJECT
    src/Game/Board.cpp
    src/Game/GameSession.cpp
    src/Strategy/MinimaxMoveStrategy.cpp
    src/Strategy/RandomMoveStrategy.cpp
    src/Modules/GameModule.cpp
)
target_include_directories(oxo_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(oxo_core PUBLIC tiny_di::composition_root tiny_di::async)

include(CTest)
if(BUILD_TESTING)
    add_executable(oxo-tests tests/OxoTests.cpp)
    target_link_libraries(oxo-tests PRIVATE oxo_core)
    add_test(NAME oxo-tests COMMAND oxo-tests)
endif()

if(OXO_BUILD_GAME)
    include(FetchContent)

    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib.git
        GIT_TAG 5.5
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(raylib)

    add_executable(oxo src/App/main.cpp src/App/OxoWindow.cpp)
    target_link_libraries(oxo PRIVATE oxo_core raylib)
endif()
