# PS2Recomp Hub — interface gráfica (módulo isolado, spike M0)
# Copyright (C) 2026 RazielSpectro887. Licença GPL-3.0. Baseado no PS2Recomp (ran-j).
cmake_minimum_required(VERSION 3.21)
project(ps2xHub VERSION 0.1.3 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

include(FetchContent)

# Dependências pinadas (mesmas linhagens já provadas na build da baseline):
# SDL2 pela tag oficial; ImGui pelo commit exato da branch docking que compilou.
FetchContent_Declare(
    SDL2
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG        release-2.32.10
    GIT_SHALLOW    TRUE
)
set(SDL_SHARED ON  CACHE BOOL "" FORCE)
set(SDL_STATIC OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG        5635ee045a44345c42ab906d341018a3123568a6
    GIT_SHALLOW    TRUE
)

FetchContent_MakeAvailable(SDL2 imgui)

find_package(OpenGL REQUIRED)

set(IMGUI_SOURCES
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdl2.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
)

add_library(hub_imgui STATIC ${IMGUI_SOURCES})
target_include_directories(hub_imgui PUBLIC
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
)
target_link_libraries(hub_imgui PUBLIC SDL2::SDL2 OpenGL::GL)

configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Version.hpp.in"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/Version.hpp"
    @ONLY
)

add_executable(ps2xHub src/main.cpp src/Language.cpp src/Theme.cpp src/Platform.cpp src/Jobs.cpp src/Steps.cpp src/Shell.cpp src/LanguagePtPt.cpp src/LanguageEs.cpp src/LanguageZh.cpp src/LanguageJa.cpp)
target_include_directories(ps2xHub PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
target_link_libraries(ps2xHub PRIVATE hub_imgui SDL2::SDL2 OpenGL::GL)

# Quando integrado à raiz do PS2Recomp, prova o link com as bibliotecas do núcleo.
# No modo isolado (spike), esses alvos não existem e nada muda.
if(TARGET ps2_recomp_lib AND TARGET ps2_analyzer_lib)
    target_link_libraries(ps2xHub PRIVATE ps2_recomp_lib ps2_analyzer_lib)
    target_compile_definitions(ps2xHub PRIVATE PS2X_HUB_LINKED_LIBS=1)
endif()

# Diagnostics (F4b): usa a MESMA biblioteca de testes do ps2x_tests/ps2xStudio.
if(TARGET ps2_test_lib)
    target_link_libraries(ps2xHub PRIVATE ps2_test_lib)
    target_include_directories(ps2xHub PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../ps2xTest/include")
    target_compile_definitions(ps2xHub PRIVATE PS2X_HUB_HAS_TESTS=1)
endif()

if(WIN32)
    target_link_libraries(ps2xHub PRIVATE SDL2::SDL2main comdlg32 shell32)
    # Icone proprio embutido no executavel (recurso Win32; ver ps2xHub.rc).
    target_sources(ps2xHub PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/ps2xHub.rc")
    # Copia a DLL do SDL para a pasta do executável ao final do build.
    add_custom_command(TARGET ps2xHub POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:SDL2::SDL2>"
            "$<TARGET_FILE_DIR:ps2xHub>"
        COMMENT "Copiando SDL2.dll para a pasta do ps2xHub")
    # Fonte com acentos latinos (pt-BR) ao lado do executável.
    set(HUB_FONT "${CMAKE_CURRENT_SOURCE_DIR}/../ps2xStudio/external/Font/Font_1.ttf")
    if(EXISTS "${HUB_FONT}")
        add_custom_command(TARGET ps2xHub POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${HUB_FONT}"
                "$<TARGET_FILE_DIR:ps2xHub>/Font_1.ttf"
            COMMENT "Copiando Font_1.ttf para a pasta do ps2xHub")
    endif()
    set(HUB_FONT2 "${CMAKE_CURRENT_SOURCE_DIR}/../ps2xStudio/external/Font/Font_2.ttf")
    if(EXISTS "${HUB_FONT2}")
        add_custom_command(TARGET ps2xHub POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${HUB_FONT2}"
                "$<TARGET_FILE_DIR:ps2xHub>/Font_2.ttf"
            COMMENT "Copiando Font_2.ttf para a pasta do ps2xHub")
    endif()
endif()
