// PS2Recomp Hub — interface gráfica para o PS2Recomp (shell guiado, F2+).
// Copyright (C) 2026 RazielSpectro887. Licença GPL-3.0.
// Baseado no PS2Recomp (ran-j): https://github.com/ran-j/PS2Recomp
// Modo Simples por padrão; modo Avançado é superconjunto visível no topo, com explicação
// ao passar o mouse. Nenhuma função do PS2Recomp é executada ainda (análise vem na F2b).
#include "imgui.h"
#include "imgui_impl_opengl3.h"
#include "imgui_impl_sdl2.h"

#include "Language.hpp"
#include "Version.hpp"
#include "HubState.hpp"
#include "HubInternal.hpp"
#include "Theme.hpp"

#include <SDL.h>
#include <SDL_opengl.h>
#include <SDL_syswm.h>

#include <algorithm>
#include <atomic>
#include <cctype>
#include <map>
#include <unordered_map>
#include <cstdio>
#include <cstdint>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <future>
#include <iostream>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <vector>

#if defined(PS2X_HUB_LINKED_LIBS)
#include "ps2recomp/elf_analyzer.h"
#include "ps2recomp/elf_parser.h"
#include "ps2recomp/ps2_recompiler.h"
#include <toml.hpp>
#endif

#if defined(PS2X_HUB_HAS_TESTS)
#include "MiniTest.h"
extern void register_code_generator_tests();
extern void register_r5900_decoder_tests();
extern void register_elf_analyzer_tests();
extern void register_pad_input_tests();
extern void register_ps2_runtime_io_tests();
extern void register_ps2_runtime_kernel_tests();
extern void register_ps2_runtime_interrupt_tests();
extern void register_ps2_memory_tests();
extern void register_ps2_gs_tests();
extern void register_ps2_sif_rpc_tests();
extern void register_ps2_sif_dma_tests();
extern void register_ps2_recompiler_tests();
extern void register_ps2_runtime_expansion_tests();
#endif

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <commdlg.h>
#include <objbase.h>
#include <shellapi.h>
#include <shlobj.h>
#endif


const char* kStepKeys[5] = {"step_pick_game", "step_analyze", "step_functions", "step_adjust",
                            "step_recompile"};

void ApplyTheme() {
    auto& lang = ps2xhub::Lang();
    ImGuiStyle& style = ImGui::GetStyle();
    const bool custom = lang.Theme() == ps2xhub::ThemeMode::Custom;
    const ImVec4 customAccent = ImVec4(lang.Accent()[0], lang.Accent()[1], lang.Accent()[2],
                                        lang.Accent()[3]);

    // Modo Basico (Simples) intocado (decisao do usuario, 11/12/2026): mesmas
    // cores e metricas de antes. O reset garante que voltar do Avancado
    // restaure os defaults em vez de herdar arredondamento/padding dele.
    if (!lang.IsAdvanced()) {
        style = ImGuiStyle();
        switch (lang.Theme()) {
            case ps2xhub::ThemeMode::Light:
                ImGui::StyleColorsLight(&style);
                break;
            case ps2xhub::ThemeMode::Custom:
                ImGui::StyleColorsDark(&style);
                style.Colors[ImGuiCol_Button] = customAccent;
                style.Colors[ImGuiCol_ButtonHovered] = customAccent;
                style.Colors[ImGuiCol_Header] = customAccent;
                style.Colors[ImGuiCol_CheckMark] = customAccent;
                style.Colors[ImGuiCol_SliderGrab] = customAccent;
                style.Colors[ImGuiCol_SliderGrabActive] = customAccent;
                break;
            case ps2xhub::ThemeMode::Dark:
            default:
                ImGui::StyleColorsDark(&style);
                break;
        }
        return;
    }

    // So o Avancado muda: identidade PS2 tecnologica (direcao do usuario):
    // azul-marinho profundo -> azul PS2 -> ciano eletrico. Formato nao muda.
    if (lang.Theme() == ps2xhub::ThemeMode::Light) {
        // Tema Claro continua claro: mesma identidade em versao lavada.
        ImGui::StyleColorsLight(&style);
        const ImVec4 accent(0.0f, 0.55f, 0.70f, 1.0f);
        style.Colors[ImGuiCol_MenuBarBg] = ImVec4(0.80f, 0.89f, 0.98f, 1.0f);
        style.Colors[ImGuiCol_Button] = ImVec4(0.72f, 0.84f, 0.98f, 1.0f);
        style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.52f, 0.74f, 0.98f, 1.0f);
        style.Colors[ImGuiCol_ButtonActive] = ImVec4(0.38f, 0.64f, 0.96f, 1.0f);
        style.Colors[ImGuiCol_Header] = ImVec4(0.60f, 0.80f, 0.98f, 1.0f);
        style.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.48f, 0.72f, 0.98f, 1.0f);
        style.Colors[ImGuiCol_HeaderActive] = accent;
        style.Colors[ImGuiCol_CheckMark] = accent;
        style.Colors[ImGuiCol_SliderGrab] = accent;
        style.Colors[ImGuiCol_SliderGrabActive] = accent;
        style.Colors[ImGuiCol_TabSelected] = ImVec4(0.60f, 0.80f, 0.98f, 1.0f);
        style.Colors[ImGuiCol_TabSelectedOverline] = accent;
        style.Colors[ImGuiCol_Border] = ImVec4(0.0f, 0.38f, 0.78f, 0.650f);
        style.Colors[ImGuiCol_Separator] = ImVec4(0.0f, 0.40f, 0.80f, 0.500f);
        style.Colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.45f, 0.68f, 0.95f, 1.0f);
        style.Colors[ImGuiCol_ScrollbarGrabHovered] = accent;
        style.Colors[ImGuiCol_ScrollbarGrabActive] = accent;
    } else {
        ImGui::StyleColorsDark(&style);
        const ImVec4 accent = custom ? customAccent : ImVec4(0.0f, 0.85f, 1.0f, 1.0f);
        const ImVec4 button = custom ? accent : ImVec4(0.015f, 0.20f, 0.55f, 1.0f);
        const ImVec4 buttonHovered = custom ? accent : ImVec4(0.02f, 0.33f, 0.75f, 1.0f);
        const ImVec4 header = custom ? accent : ImVec4(0.02f, 0.24f, 0.58f, 1.0f);
        const ImVec4 headerHovered = custom ? accent : ImVec4(0.03f, 0.37f, 0.80f, 1.0f);
        const ImVec4 tabSelected = custom ? accent : ImVec4(0.02f, 0.32f, 0.85f, 1.0f);
        style.Colors[ImGuiCol_MenuBarBg] = ImVec4(0.008f, 0.022f, 0.070f, 1.0f);
        style.Colors[ImGuiCol_WindowBg] = ImVec4(0.008f, 0.025f, 0.080f, 1.0f);
        style.Colors[ImGuiCol_ChildBg] = ImVec4(0.015f, 0.045f, 0.120f, 1.0f);
        style.Colors[ImGuiCol_PopupBg] = ImVec4(0.012f, 0.035f, 0.100f, 0.980f);
        style.Colors[ImGuiCol_FrameBg] = ImVec4(0.025f, 0.085f, 0.210f, 1.0f);
        style.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.040f, 0.135f, 0.310f, 1.0f);
        style.Colors[ImGuiCol_FrameBgActive] = ImVec4(0.050f, 0.175f, 0.390f, 1.0f);
        style.Colors[ImGuiCol_Text] = ImVec4(0.870f, 0.950f, 1.000f, 1.0f);
        style.Colors[ImGuiCol_TextDisabled] = ImVec4(0.420f, 0.580f, 0.790f, 1.0f);
        style.Colors[ImGuiCol_Border] = ImVec4(0.000f, 0.520f, 0.880f, 0.750f);
        style.Colors[ImGuiCol_Separator] = ImVec4(0.000f, 0.470f, 0.830f, 0.550f);
        style.Colors[ImGuiCol_SeparatorHovered] = ImVec4(0.000f, 0.720f, 0.970f, 0.900f);
        style.Colors[ImGuiCol_SeparatorActive] = accent;
        style.Colors[ImGuiCol_Button] = button;
        style.Colors[ImGuiCol_ButtonHovered] = buttonHovered;
        style.Colors[ImGuiCol_ButtonActive] = custom ? accent : ImVec4(0.0f, 0.48f, 0.92f, 1.0f);
        style.Colors[ImGuiCol_Header] = header;
        style.Colors[ImGuiCol_HeaderHovered] = headerHovered;
        style.Colors[ImGuiCol_HeaderActive] = accent;
        style.Colors[ImGuiCol_CheckMark] = accent;
        style.Colors[ImGuiCol_SliderGrab] = accent;
        style.Colors[ImGuiCol_SliderGrabActive] = accent;
        style.Colors[ImGuiCol_TitleBg] = ImVec4(0.008f, 0.020f, 0.065f, 1.0f);
        style.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.015f, 0.105f, 0.340f, 1.0f);
        style.Colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.008f, 0.020f, 0.065f, 0.750f);
        style.Colors[ImGuiCol_Tab] = ImVec4(0.012f, 0.050f, 0.155f, 1.0f);
        style.Colors[ImGuiCol_TabHovered] = ImVec4(0.020f, 0.260f, 0.640f, 1.0f);
        style.Colors[ImGuiCol_TabSelected] = tabSelected;
        style.Colors[ImGuiCol_TabSelectedOverline] = accent;
        style.Colors[ImGuiCol_TabDimmed] = ImVec4(0.010f, 0.035f, 0.095f, 1.0f);
        style.Colors[ImGuiCol_TabDimmedSelected] = ImVec4(0.015f, 0.085f, 0.230f, 1.0f);
        style.Colors[ImGuiCol_ScrollbarBg] = ImVec4(0.008f, 0.020f, 0.065f, 0.600f);
        style.Colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.020f, 0.230f, 0.510f, 1.0f);
        style.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.030f, 0.360f, 0.730f, 1.0f);
        style.Colors[ImGuiCol_ScrollbarGrabActive] = accent;
        style.Colors[ImGuiCol_PlotLines] = accent;
        style.Colors[ImGuiCol_PlotHistogram] = accent;
        style.Colors[ImGuiCol_NavHighlight] = accent;
        style.Colors[ImGuiCol_TableHeaderBg] = header;
        style.Colors[ImGuiCol_ModalWindowDimBg] = ImVec4(0.000f, 0.020f, 0.080f, 0.650f);
    }

    // Metricas da identidade: respiro e cantos, igual nas janelas e popups.
    // So apresentacao — nenhum controle muda de lugar, tamanho ou funcao.
    style.WindowRounding = 6.0f;
    style.ChildRounding = 5.0f;
    style.FrameRounding = 4.0f;
    style.PopupRounding = 5.0f;
    style.TabRounding = 4.0f;
    style.ScrollbarRounding = 6.0f;
    style.GrabRounding = 4.0f;
    style.WindowBorderSize = 1.0f;
    style.ChildBorderSize = 1.0f;
    style.FrameBorderSize = 1.0f;
    style.PopupBorderSize = 1.0f;
    // Densidade do Avancado: compacta (cabine de trabalho — mais informacao
    // por tela, menos respiro). O Basico nunca chega aqui (retorno acima).
    style.WindowPadding = ImVec2(8.0f, 8.0f);
    style.FramePadding = ImVec2(8.0f, 4.0f);
    style.ItemSpacing = ImVec2(8.0f, 5.0f);
    style.ItemInnerSpacing = ImVec2(4.0f, 4.0f);
    style.IndentSpacing = 16.0f;
    style.ScrollbarSize = 14.0f;
    style.GrabMinSize = 32.0f;
}

