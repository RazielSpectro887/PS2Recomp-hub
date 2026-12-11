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
#include "Shell.hpp"
#include "Steps.hpp"
#include "Jobs.hpp"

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


void DrawModeToggle(HubUiState& state) {
    auto& lang = ps2xhub::Lang();
    const ImVec4 accent = lang.IsAdvanced() ? ImVec4(0.0f, 0.65f, 0.80f, 1.0f)
                                            : ImVec4(0.20f, 0.50f, 0.85f, 1.0f);

    const bool simpleSelected = !lang.IsAdvanced();
    if (simpleSelected) ImGui::PushStyleColor(ImGuiCol_Button, accent);
    if (ImGui::Button(lang.Tr("mode_simple"))) {
        lang.SetMode(ps2xhub::UiMode::Simple);
        ApplyTheme();
    }
    if (simpleSelected) ImGui::PopStyleColor();
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", lang.Tr("mode_simple_tip"));

    ImGui::SameLine();
    const bool advancedSelected = lang.IsAdvanced();
    if (advancedSelected) ImGui::PushStyleColor(ImGuiCol_Button, accent);
    if (ImGui::Button(lang.Tr("mode_advanced"))) {
        lang.SetMode(ps2xhub::UiMode::Advanced);
        ApplyTheme();
        if (!lang.AdvancedTourSeen()) state.showAdvancedWelcome = true;
    }
    if (advancedSelected) ImGui::PopStyleColor();
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", lang.Tr("mode_advanced_tip"));
}

void DrawSidebar(HubUiState& state) {
    auto& lang = ps2xhub::Lang();
    const bool advanced = lang.IsAdvanced();
    const ImVec4 advAccent = lang.Theme() == ps2xhub::ThemeMode::Light
                                  ? ImVec4(0.0f, 0.45f, 0.65f, 1.0f)
                                  : ImVec4(0.0f, 0.85f, 1.0f, 1.0f);

    // Avancado se apresenta como outra cabine desde o primeiro olhar.
    if (advanced) {
        ImGui::TextColored(advAccent, "%s", lang.Tr("mode_advanced"));
        ImGui::Separator();
        ImGui::Spacing();
    }

    const bool analysisDone =
        state.analysisStatus.load() == static_cast<int>(AnalysisStatus::Done);
    const bool recompDone =
        state.recompStatus.load() == static_cast<int>(AnalysisStatus::Done);

    for (int step = 0; step < 5; ++step) {
        const bool done = (step == 0 && state.elf.valid) || (step == 1 && analysisDone) ||
                          (step == 3 && state.configSaved) || (step == 4 && recompDone);
        bool unlocked = analysisDone;
        if (step == 0) {
            unlocked = true;
        } else if (step == 1) {
            unlocked = state.elf.valid;
        } else if (step == 4) {
            unlocked = analysisDone && state.configSaved;
        }
        const bool current = state.currentStep == step;

        if (done) {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.35f, 0.95f, 0.45f, 1.0f));
        } else if (!unlocked) {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.45f, 0.45f, 0.45f, 1.0f));
        }

        char label[160];
        // Avancado mostra o estado no rotulo; Basico segue so com o texto do passo.
        const char* stateSuffix =
            !advanced ? "" : done ? "  [OK]" : unlocked ? "" : "  [--]";
        std::snprintf(label, sizeof(label), "%s%s", lang.Tr(kStepKeys[step]), stateSuffix);
        if (ImGui::Selectable(label, current, ImGuiSelectableFlags_AllowOverlap)) {
            if (unlocked) state.currentStep = step;
        }
        // Barra de acento a esquerda do passo atual (so Avancado).
        if (advanced && current) {
            const ImVec2 rectMin = ImGui::GetItemRectMin();
            const ImVec2 rectMax = ImGui::GetItemRectMax();
            ImGui::GetWindowDrawList()->AddRectFilled(
                ImVec2(rectMin.x, rectMin.y), ImVec2(rectMin.x + 4.0f, rectMax.y),
                ImGui::ColorConvertFloat4ToU32(advAccent));
        }
        if (done || !unlocked) ImGui::PopStyleColor();
        if (!unlocked && ImGui::IsItemHovered()) {
            ImGui::SetTooltip("%s", lang.Tr("locked_tip"));
        }
        if (current) ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 4.0f);
        ImGui::Spacing();
    }
}

void DrawSettingsWindow(HubUiState& state) {
    if (!state.showSettings) return;
    auto& lang = ps2xhub::Lang();

    ImGui::SetNextWindowSize(ImVec2(560, 430), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin(lang.Tr("settings_btn"), &state.showSettings)) {
        ImGui::End();
        return;
    }

    ImGui::Text("%s", lang.Tr("menu_language"));
    const ps2xhub::Language kLanguages[6] = {ps2xhub::Language::PtBR, ps2xhub::Language::PtPT,
                                             ps2xhub::Language::En, ps2xhub::Language::Es,
                                             ps2xhub::Language::ZhCN, ps2xhub::Language::JaJP};
    const char* langOptions[6] = {"Português (Brasil)", "Português (Portugal)", "English",
                                  "Español", lang.Tr("lang_zh"), lang.Tr("lang_ja")};
    int langChoice = 0;
    for (int i = 0; i < 6; ++i) {
        if (lang.Current() == kLanguages[i]) langChoice = i;
    }
    ImGui::SetNextItemWidth(320);
    if (ImGui::Combo("##Language", &langChoice, langOptions, 6)) {
        lang.Set(kLanguages[langChoice]);
    }

    ImGui::Spacing();
    ImGui::Text("%s", lang.Tr("theme_label"));
    const char* themeOptions[3] = {lang.Tr("theme_dark"), lang.Tr("theme_light"),
                                   lang.Tr("theme_custom")};
    int themeChoice = lang.Theme() == ps2xhub::ThemeMode::Light
                          ? 1
                          : (lang.Theme() == ps2xhub::ThemeMode::Custom ? 2 : 0);
    ImGui::SetNextItemWidth(320);
    if (ImGui::Combo("##Theme", &themeChoice, themeOptions, 3)) {
        const ps2xhub::ThemeMode theme = themeChoice == 1 ? ps2xhub::ThemeMode::Light
                                           : (themeChoice == 2 ? ps2xhub::ThemeMode::Custom
                                                               : ps2xhub::ThemeMode::Dark);
        lang.SetTheme(theme);
        ApplyTheme();
    }
    if (lang.Theme() == ps2xhub::ThemeMode::Custom) {
        float* accent = lang.Accent().data();
        if (ImGui::ColorEdit4(lang.Tr("accent_label"), accent)) {
            lang.SaveAccent();
            ApplyTheme();
        }
    }

    ImGui::Spacing();
    float fontSize = lang.FontSize();
    ImGui::SetNextItemWidth(320);
    if (ImGui::SliderFloat(lang.Tr("font_size_label"), &fontSize, 14.0f, 28.0f, "%.0f")) {
        lang.SetFontSize(fontSize);
        state.fontRebuildPending = true;
    }

    const char* fontOptions[2] = {"Font_1.ttf", "Font_2.ttf"};
    int fontChoice = lang.FontFile() == "Font_2.ttf" ? 1 : 0;
    ImGui::SetNextItemWidth(320);
    if (ImGui::Combo("##FontFile", &fontChoice, fontOptions, 2)) {
        lang.SetFontFile(fontOptions[fontChoice]);
        state.fontRebuildPending = true;
    }

    float uiScale = lang.UiScale();
    ImGui::SetNextItemWidth(320);
    if (ImGui::SliderFloat(lang.Tr("ui_scale_label"), &uiScale, 0.8f, 1.5f, "%.2f")) {
        lang.SetUiScale(uiScale);
        ImGui::GetIO().FontGlobalScale = uiScale;
    }

    bool maximized = lang.StartMaximized();
    if (ImGui::Checkbox(lang.Tr("start_maximized"), &maximized)) {
        lang.SetStartMaximized(maximized);
    }

    if (lang.IsAdvanced()) {
        ImGui::Spacing();
        int winW = lang.WindowWidth();
        int winH = lang.WindowHeight();
        ImGui::SetNextItemWidth(320);
        bool sizeChanged = false;
        sizeChanged |= ImGui::SliderInt(lang.Tr("win_width_label"), &winW, 960, 2560);
        sizeChanged |= ImGui::SliderInt(lang.Tr("win_height_label"), &winH, 600, 1440);
        if (sizeChanged) lang.SetWindowSize(winW, winH);
    }

    // CSVs do Ghidra: lista completa nas Configurações (mesmo estado do Passo 2) e vale
    // para os dois modos. Com 2+ arquivos, o config salva o mesclado — ver csv_note.
    ImGui::Spacing();
    ImGui::Separator();
    DrawGhidraCsvControls(state, "##GhidraSettings", true);
#if defined(PS2X_HUB_LINKED_LIBS)
    {
        std::shared_ptr<ps2recomp::ElfAnalyzer> analyzer;
        {
            std::lock_guard<std::mutex> lock(state.mutex);
            analyzer = state.analyzer;
        }
        const bool canImport = analyzer && !state.csvPaths.empty() && !state.busy.load();
        if (!canImport) ImGui::BeginDisabled();
        if (ImGui::Button(lang.Tr("csv_import_btn"), ImVec2(220, 32))) {
            ApplyCsvToAnalyzer(state);
        }
        if (!canImport) ImGui::EndDisabled();
    }
#else
    ImGui::BeginDisabled();
    ImGui::Button(lang.Tr("csv_import_btn"), ImVec2(220, 32));
    ImGui::EndDisabled();
#endif
    if (state.csvApplied) {
        ImGui::TextColored(ImVec4(0.35f, 0.95f, 0.45f, 1.0f), "%s", lang.Tr("csv_imported"));
    } else if (state.csvImportFailed) {
        ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.40f, 1.0f), "%s", lang.Tr("csv_import_failed"));
    }

    // Diagnóstico visível nos dois modos: é bússola de quem está começando, não luxo do avançado.
    {
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Text("%s", lang.Tr("diagnostics_title"));
#if defined(PS2X_HUB_HAS_TESTS)
        const int diagStatus = state.diagStatus.load();
        const bool diagRunning = diagStatus == static_cast<int>(AnalysisStatus::Running);
        if (diagRunning) ImGui::BeginDisabled();
        if (ImGui::Button(diagRunning ? lang.Tr("diagnostics_running") : lang.Tr("diagnostics_run"),
                          ImVec2(220, 34))) {
            StartDiagnostics(state);
        }
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("%s", lang.Tr("diag_tip"));
        }
        if (diagRunning) ImGui::EndDisabled();
        if (diagStatus == static_cast<int>(AnalysisStatus::Done)) {
            ImGui::TextColored(ImVec4(0.35f, 0.95f, 0.45f, 1.0f), lang.Tr("diagnostics_result"),
                               state.diagFailed.load());
        } else if (diagStatus == static_cast<int>(AnalysisStatus::Failed)) {
            ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.40f, 1.0f), "%s",
                               lang.Tr("diagnostics_result"), state.diagFailed.load());
        }
        {
            std::vector<std::string> failures;
            {
                std::lock_guard<std::mutex> lock(state.mutex);
                failures = state.diagFailures;
            }
            for (const std::string& failure : failures) {
                ImGui::TextColored(ImVec4(1.0f, 0.60f, 0.35f, 1.0f), "- %s", failure.c_str());
            }
        }
#else
        ImGui::TextDisabled("%s", lang.Tr("diagnostics_unavailable"));
#endif
    }

    ImGui::Spacing();
    ImGui::Separator();
    if (ImGui::Button(lang.Tr("settings_close"), ImVec2(140, 32))) {
        state.showSettings = false;
    }

    ImGui::End();
}

void DrawAdvancedWelcome(HubUiState& state) {
    if (!state.showAdvancedWelcome) return;
    auto& lang = ps2xhub::Lang();

    ImGui::SetNextWindowSize(ImVec2(600, 380), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin(lang.Tr("tour_title"), &state.showAdvancedWelcome)) {
        ImGui::End();
        return;
    }
    ImGui::TextWrapped("%s", lang.Tr("tour_intro"));
    ImGui::Spacing();
    ImGui::BulletText("%s", lang.Tr("tour_bullet_functions"));
    ImGui::BulletText("%s", lang.Tr("tour_bullet_adjust"));
    ImGui::BulletText("%s", lang.Tr("tour_bullet_diag"));
    ImGui::BulletText("%s", lang.Tr("tour_bullet_help"));
    ImGui::Spacing();
    ImGui::Separator();
    if (ImGui::Button(lang.Tr("tour_got_it"), ImVec2(160, 34))) {
        state.showAdvancedWelcome = false;
        lang.MarkAdvancedTourSeen();
    }
    ImGui::End();
}

void DrawGlossaryWindow(HubUiState& state) {
    if (!state.showGlossary) return;
    auto& lang = ps2xhub::Lang();

    ImGui::SetNextWindowSize(ImVec2(640, 480), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin(lang.Tr("glossary_menu"), &state.showGlossary)) {
        ImGui::End();
        return;
    }
    const char* keys[] = {"glossary_elf",     "glossary_stub",  "glossary_skip",
                          "glossary_patch",   "glossary_mmio",  "glossary_jump",
                          "glossary_csv",     "glossary_diag"};
    for (const char* key : keys) {
        ImGui::TextWrapped("%s", lang.Tr(key));
        ImGui::Spacing();
    }
    ImGui::End();
}

// Faixa-resumo do Avancado: estado do projeto sempre visivel, em qualquer passo.
// So le estado que ja existe (ELF, analise, config) — nao inventa dado nenhum.
void DrawAdvancedSummary(HubUiState& state) {
    auto& lang = ps2xhub::Lang();
    const ImVec4 advAccent = lang.Theme() == ps2xhub::ThemeMode::Light
                                  ? ImVec4(0.0f, 0.45f, 0.65f, 1.0f)
                                  : ImVec4(0.0f, 0.85f, 1.0f, 1.0f);

    std::size_t funcCount = 0;
    bool hasFuncs = false;
#if defined(PS2X_HUB_LINKED_LIBS)
    {
        std::shared_ptr<ps2recomp::ElfAnalyzer> analyzer;
        {
            std::lock_guard<std::mutex> lock(state.mutex);
            analyzer = state.analyzer;
        }
        if (analyzer) {
            funcCount = analyzer->getFunctions().size();
            hasFuncs = true;
        }
    }
#endif

    ImGui::BeginChild("AdvSummary", ImVec2(0, 32), true);
    ImGui::TextColored(advAccent, "%s", lang.Tr("mode_advanced"));
    ImGui::SameLine();
    ImGui::TextDisabled("|");
    ImGui::SameLine();
    ImGui::Text("%s", lang.Tr("adv_sum_elf"));
    ImGui::SameLine();
    ImGui::Text("%s", state.elf.valid ? state.elf.fileName.c_str() : "-");
    ImGui::SameLine();
    ImGui::TextDisabled("|");
    ImGui::SameLine();
    ImGui::Text("%s", lang.Tr("adv_sum_functions"));
    ImGui::SameLine();
    if (hasFuncs) {
        ImGui::Text("%zu", funcCount);
    } else {
        ImGui::Text("-");
    }
    ImGui::SameLine();
    ImGui::TextDisabled("|");
    ImGui::SameLine();
    ImGui::Text("%s", lang.Tr("adv_sum_config"));
    ImGui::SameLine();
    if (state.configSaved) {
        ImGui::TextColored(ImVec4(0.35f, 0.95f, 0.45f, 1.0f), "%s", lang.Tr("adv_sum_saved"));
    } else {
        ImGui::TextDisabled("%s", lang.Tr("adv_sum_pending"));
    }
    ImGui::EndChild();
    ImGui::Spacing();
}

void DrawMainWindow(HubUiState& state, float fps) {
    auto& lang = ps2xhub::Lang();
    ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos);
    ImGui::SetNextWindowSize(viewport->WorkSize);

    ImGuiWindowFlags flags = ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove |
                             ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoTitleBar |
                             ImGuiWindowFlags_MenuBar;

    if (!ImGui::Begin("PS2Recomp Hub", nullptr, flags)) {
        ImGui::End();
        return;
    }

    if (ImGui::BeginMenuBar()) {
        if (ImGui::BeginMenu(lang.Tr("menu_file"))) {
            ImGui::MenuItem(lang.Tr("menu_open_elf"), "Ctrl+O", false, false);
            ImGui::MenuItem(lang.Tr("menu_save_config"), "Ctrl+S", false, false);
            ImGui::Separator();
            ImGui::MenuItem(lang.Tr("menu_exit"), "Alt+F4", false, false);
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu(lang.Tr("menu_language"))) {
            // Nomes dos idiomas são fixos na forma nativa em qualquer idioma selecionado.
            struct LangOption {
                ps2xhub::Language language;
                const char* nativeName;
            };
            const LangOption options[] = {
                {ps2xhub::Language::PtBR, "Português (Brasil)"},
                {ps2xhub::Language::PtPT, "Português (Portugal)"},
                {ps2xhub::Language::En, "English"},
                {ps2xhub::Language::Es, "Español"},
                {ps2xhub::Language::ZhCN, "简体中文"},
                {ps2xhub::Language::JaJP, "日本語"},
            };
            for (const LangOption& option : options) {
                // Chinês mostra o indicativo traduzido + nativo (como em pt: "Chinês Simplificado
                // (简体中文)"); os demais nomes são fixos na forma nativa.
                const char* label =
                    (option.language == ps2xhub::Language::ZhCN ||
                     option.language == ps2xhub::Language::JaJP)
                        ? lang.Tr(option.language == ps2xhub::Language::ZhCN ? "lang_zh" : "lang_ja")
                        : option.nativeName;
                if (ImGui::MenuItem(label, nullptr, lang.Current() == option.language)) {
                    lang.Set(option.language);
                }
            }
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu(lang.Tr("menu_help"))) {
            ImGui::MenuItem(lang.Tr("menu_about"), nullptr, &state.showAbout);
            ImGui::MenuItem(lang.Tr("glossary_menu"), nullptr, &state.showGlossary);
            ImGui::EndMenu();
        }

        // Configurações e toggle de modo: sempre visíveis no canto direito da barra de menus.
        const float toggleWidth = 210.0f;
        const float settingsWidth = ImGui::CalcTextSize(lang.Tr("settings_btn")).x + 16.0f;
        ImGui::SetCursorPosX(ImGui::GetWindowWidth() - toggleWidth - settingsWidth - 16.0f);
        if (ImGui::Button(lang.Tr("settings_btn"))) {
            state.showSettings = true;
        }
        ImGui::SetCursorPosX(ImGui::GetWindowWidth() - toggleWidth - 8.0f);
        DrawModeToggle(state);
        ImGui::EndMenuBar();
    }

    const float footerHeight = 30.0f;
    const ImVec2 avail = ImGui::GetContentRegionAvail();
    const float bodyHeight = avail.y - footerHeight - 4.0f;

    const float sidebarW = std::clamp(avail.x * 0.22f, 180.0f, 260.0f);
    ImGui::BeginChild("Sidebar", ImVec2(sidebarW, bodyHeight), true);
    DrawSidebar(state);
    ImGui::EndChild();

    ImGui::SameLine();

    ImGui::BeginChild("Content", ImVec2(0, bodyHeight), true);
    if (lang.IsAdvanced()) {
        DrawAdvancedSummary(state);
    }
    if (state.currentStep == 0) {
        DrawStepPickGame(state);
    } else if (state.currentStep == 1) {
        DrawStepAnalyze(state);
    } else if (state.currentStep == 2) {
        DrawStepFunctions(state);
    } else if (state.currentStep == 3) {
        DrawStepAdjust(state);
    } else if (state.currentStep == 4) {
        DrawStepRecompile(state);
    } else {
        DrawStepPlaceholder(state, state.currentStep);
    }

    if (state.showAbout) {
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::TextWrapped("%s", lang.Tr("about_text"));
        ImGui::TextDisabled("PS2Recomp Hub v%s · base PS2Recomp %s", ps2xhub::kHubVersion,
                            ps2xhub::kBaseVersion);
        ImGui::TextColored(ImVec4(0.35f, 0.75f, 1.0f, 1.0f), "%s", lang.Tr("about_credit"));
    }
    ImGui::EndChild();

    DrawSettingsWindow(state);
    DrawAdvancedWelcome(state);
    DrawGlossaryWindow(state);

    ImGui::BeginChild("StatusBar", ImVec2(0, footerHeight), true);
    const int statusCode = state.analysisStatus.load();
    const int recompCode = state.recompStatus.load();
    const char* statusText = lang.Tr("status_pick");
    if (recompCode == static_cast<int>(AnalysisStatus::Running)) {
        statusText = lang.Tr("status_recompiling");
    } else if (recompCode == static_cast<int>(AnalysisStatus::Done)) {
        statusText = lang.Tr("status_recomp_done");
    } else if (statusCode == static_cast<int>(AnalysisStatus::Running)) {
        statusText = lang.Tr("status_analyzing");
    } else if (statusCode == static_cast<int>(AnalysisStatus::Done)) {
        statusText = lang.Tr("status_analysis_done");
    } else if (state.elf.valid) {
        statusText = lang.Tr("status_ready");
    }
    ImGui::TextUnformatted(statusText);
    ImGui::SameLine();
    const char* credit = lang.Tr("about_credit");
    char versionText[64];
    std::snprintf(versionText, sizeof(versionText), "v%s", ps2xhub::kHubVersion);
    const float versionWidth = ImGui::CalcTextSize(versionText).x;
    const float creditWidth = ImGui::CalcTextSize(credit).x;
    // FPS é instrumentação de bancada: só no modo Avançado (decisão do usuário).
    const float fpsWidth = lang.IsAdvanced() ? 110.0f : 0.0f;
    ImGui::SetCursorPosX(ImGui::GetWindowWidth() - creditWidth - versionWidth - fpsWidth - 24.0f);
    ImGui::TextDisabled("%s", credit);
    ImGui::SameLine();
    ImGui::TextDisabled("%s", versionText);
    if (lang.IsAdvanced()) {
        ImGui::SameLine();
        ImGui::SetCursorPosX(ImGui::GetWindowWidth() - fpsWidth);
        ImGui::TextDisabled("%.1f fps", fps);
    }
    ImGui::EndChild();

    ImGui::End();
}

