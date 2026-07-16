cmake_minimum_required(VERSION 3.20)

project(
    LifeGame
    VERSION 0.1.0
    LANGUAGES CXX
)

# ------------------------------------------------------------
# C++ settings
# ------------------------------------------------------------

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)


# ------------------------------------------------------------
# Dependencies
# ------------------------------------------------------------

find_package(
    SDL2 CONFIG REQUIRED
    COMPONENTS SDL2
)

find_package(
    SDL2 CONFIG QUIET
    COMPONENTS SDL2main
)

find_package(OpenGL REQUIRED)


# ------------------------------------------------------------
# Dear ImGui
# ------------------------------------------------------------

set(IMGUI_DIR
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui"
)

# submoduleを取得し忘れた場合、意味不明なコンパイルエラーになる前に止める。
if(NOT EXISTS "${IMGUI_DIR}/imgui.cpp")
    message(
        FATAL_ERROR
        "Dear ImGui was not found.\n"
        "Run:\n"
        "  git submodule update --init --recursive"
    )
endif()

add_library(imgui STATIC
    "${IMGUI_DIR}/imgui.cpp"
    "${IMGUI_DIR}/imgui_draw.cpp"
    "${IMGUI_DIR}/imgui_tables.cpp"
    "${IMGUI_DIR}/imgui_widgets.cpp"

    "${IMGUI_DIR}/imgui_demo.cpp"

    # Platform backend
    "${IMGUI_DIR}/backends/imgui_impl_sdl2.cpp"

    # Renderer backend
    "${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp"
)

target_include_directories(imgui
    PUBLIC
        "${IMGUI_DIR}"
        "${IMGUI_DIR}/backends"
)

target_link_libraries(imgui
    PRIVATE
        SDL2::SDL2
        OpenGL::GL
)


# ------------------------------------------------------------
# Life Game application
# ------------------------------------------------------------

add_executable(life_game
    life/main.cpp

    life/life_app.cpp
    life/life_app.hpp

    life/pattern/life_pattern.hpp
    life/simulation/life_simulation.cpp
    life/simulation/life_simulation.hpp

    life/ui/native_window.cpp
    life/ui/native_window.hpp
    life/ui/gui_window.hpp
    life/ui/main_window.cpp
    life/ui/main_window.hpp

    life/render/life_board_texture.cpp
    life/render/life_board_texture.hpp

    life/io/rle_codec.cpp
    life/io/rle_codec.hpp
)

target_include_directories(life_game
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/life"
)

target_link_libraries(life_game
    PRIVATE
        imgui
        SDL2::SDL2
        OpenGL::GL
)

if(TARGET SDL2::SDL2main)
    target_link_libraries(life_game
        PRIVATE
            SDL2::SDL2main
    )
endif()


# ------------------------------------------------------------
# Compiler warnings
# ------------------------------------------------------------

if(MSVC)
    target_compile_options(life_game
        PRIVATE
            /W4
            /permissive-
    )
else()
    target_compile_options(life_game
        PRIVATE
            -Wall
            -Wextra
            -Wpedantic
    )
endif()
