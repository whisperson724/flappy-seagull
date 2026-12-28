cmake_minimum_required(VERSION 3.28)

project(FlappySeagull VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

option(FLAPPY_BUILD_GAME "Build the graphical SFML game" ON)

include(CTest)

# Keep our warnings separate from third-party libraries.
function(enable_project_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive-)
    else()
        target_compile_options(${target} PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()
endfunction()

add_library(flappy_core STATIC
    src/Game.cpp
)

target_include_directories(flappy_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

enable_project_warnings(flappy_core)

if(FLAPPY_BUILD_GAME)
    include(FetchContent)

    set(SFML_BUILD_AUDIO ON CACHE BOOL "Build SFML audio")
    set(SFML_BUILD_NETWORK OFF CACHE BOOL "Build SFML network")
    set(SFML_BUILD_EXAMPLES OFF CACHE BOOL "Build SFML examples")
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build shared libraries")

    FetchContent_Declare(
        SFML
        GIT_REPOSITORY https://github.com/SFML/SFML.git
        GIT_TAG 3.1.0
        GIT_SHALLOW ON
        EXCLUDE_FROM_ALL
        SYSTEM
    )

    FetchContent_MakeAvailable(SFML)

    add_executable(flappy_seagull
        src/main.cpp
        src/Renderer.cpp
        src/PixelFont.cpp
    )

    if(IS_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets")
        add_custom_command(TARGET flappy_seagull POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${CMAKE_CURRENT_SOURCE_DIR}/assets"
                "$<TARGET_FILE_DIR:flappy_seagull>/assets"
            VERBATIM
        )
    endif()

    target_link_libraries(flappy_seagull PRIVATE
        flappy_core
        SFML::Graphics
        SFML::Audio
    )

    enable_project_warnings(flappy_seagull)

    set_property(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        PROPERTY VS_STARTUP_PROJECT flappy_seagull
    )
endif()

if(BUILD_TESTING)
    add_executable(flappy_tests tests/GameTests.cpp)
    target_link_libraries(flappy_tests PRIVATE flappy_core)
    enable_project_warnings(flappy_tests)

    add_test(NAME FlappySeagullSimulation COMMAND flappy_tests)
endif()
