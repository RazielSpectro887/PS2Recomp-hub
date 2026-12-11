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
#include "Platform.hpp"
#include "Jobs.hpp"
#include "Steps.hpp"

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


#if defined(PS2X_HUB_LINKED_LIBS)
// Visao avancada do ELF (B): le secoes/simbolos/relocacoes UMA vez por arquivo
// selecionado, via ElfParser do original, e copia so valores (nada de ponteiros).
void LoadAdvancedElfInfo(HubUiState& state) {
    if (!state.elf.valid || state.advElfForPath == state.elf.path) return;
    state.advElfForPath = state.elf.path;
    state.advElfEntry = 0;
    state.advSections.clear();
    state.advSymbols.clear();
    state.advRelocs.clear();
    ps2recomp::ElfParser parser(state.elf.path);
    if (!parser.parse()) return;
    state.advElfEntry = parser.getEntryPoint();
    for (const auto& sec : parser.getSections()) {
        AdvSectionRow row;
        row.name = sec.name;
        row.address = sec.address;
        row.size = sec.size;
        row.isCode = sec.isCode;
        row.isData = sec.isData;
        row.isBSS = sec.isBSS;
        row.isReadOnly = sec.isReadOnly;
        state.advSections.push_back(std::move(row));
    }
    for (const auto& sym : parser.extractSymbols()) {
        AdvSymbolRow row;
        row.name = sym.name;
        row.address = sym.address;
        row.size = sym.size;
        row.isFunction = sym.isFunction;
        row.isImported = sym.isImported;
        row.isExported = sym.isExported;
        state.advSymbols.push_back(std::move(row));
    }
    for (const auto& rel : parser.getRelocations()) {
        AdvRelocRow row;
        row.offset = rel.offset;
        row.type = rel.type;
        row.symbolName = rel.symbolName;
        row.addend = rel.addend;
        state.advRelocs.push_back(std::move(row));
    }
}
#endif

void DrawStepPickGame(HubUiState& state) {
    auto& lang = ps2xhub::Lang();

    ImGui::TextColored(ImVec4(0.35f, 0.75f, 1.0f, 1.0f), "%s", lang.Tr("step_pick_game"));
    ImGui::Separator();
    ImGui::TextWrapped("%s", lang.Tr("pick_hint"));
    ImGui::Spacing();

#if defined(_WIN32)
    if (ImGui::Button(lang.Tr("pick_button"), ImVec2(340, 44))) {
        std::string picked;
        if (PickElfFile(picked)) ValidateElf(picked, state.elf);
    }
#else
    ImGui::SetNextItemWidth(520);
    if (ImGui::InputTextWithHint("##elfpath", "/caminho/do/jogo/SLUS_212.77", state.pathBuffer,
                                 sizeof(state.pathBuffer),
                                 ImGuiInputTextFlags_EnterReturnsTrue)) {
        ValidateElf(state.pathBuffer, state.elf);
    }
#endif

    ImGui::Spacing();
    if (!state.elf.attempted) {
        ImGui::TextDisabled("%s", lang.Tr("pick_none"));
    } else if (state.elf.valid) {
        ImGui::TextColored(ImVec4(0.35f, 0.95f, 0.45f, 1.0f), "%s", lang.Tr("pick_valid"));
        ImGui::Text("%s", state.elf.fileName.c_str());
        if (lang.IsAdvanced()) {
            ImGui::TextDisabled("%s %llu bytes", lang.Tr("pick_size"),
                                static_cast<unsigned long long>(state.elf.size));
            ImGui::TextDisabled("%s 0x%08x", lang.Tr("pick_magic"), state.elf.magic);
            ImGui::TextDisabled("%s", state.elf.path.c_str());
#if defined(PS2X_HUB_LINKED_LIBS)
            LoadAdvancedElfInfo(state);
            ImGui::Spacing();
            ImGui::Text("%s", lang.Tr("adv_elf_title"));
            ImGui::TextDisabled("%s 0x%08x", lang.Tr("adv_elf_entry"), state.advElfEntry);
            ImGui::Text(lang.Tr("adv_sections_title"), state.advSections.size());
            ImGui::BeginChild("AdvSections", ImVec2(0, 110), true);
            if (state.advSections.empty()) ImGui::TextDisabled("%s", lang.Tr("adv_none"));
            for (const auto& row : state.advSections) {
                std::string flags;
                if (row.isCode) flags += " CODE";
                if (row.isData) flags += " DATA";
                if (row.isBSS) flags += " BSS";
                if (row.isReadOnly) flags += " RO";
                ImGui::Text("  %s 0x%08x %u%s", row.name.c_str(), row.address, row.size,
                            flags.empty() ? " -" : flags.c_str());
            }
            ImGui::EndChild();
            ImGui::Text(lang.Tr("adv_symbols_title"), state.advSymbols.size());
            ImGui::BeginChild("AdvSymbols", ImVec2(0, 130), true);
            if (state.advSymbols.empty()) ImGui::TextDisabled("%s", lang.Tr("adv_none"));
            {
                ImGuiListClipper clipper;
                clipper.Begin(static_cast<int>(state.advSymbols.size()));
                while (clipper.Step()) {
                    for (int rowIdx = clipper.DisplayStart; rowIdx < clipper.DisplayEnd;
                         ++rowIdx) {
                        const auto& row =
                            state.advSymbols[static_cast<std::size_t>(rowIdx)];
                        std::string flags;
                        if (row.isFunction) flags += " FUNC";
                        if (row.isImported) flags += " IMPORT";
                        if (row.isExported) flags += " EXPORT";
                        ImGui::Text("  %s 0x%08x %u%s", row.name.c_str(), row.address,
                                    row.size, flags.c_str());
                    }
                }
            }
            ImGui::EndChild();
            ImGui::Text(lang.Tr("adv_relocs_title"), state.advRelocs.size());
            ImGui::BeginChild("AdvRelocs", ImVec2(0, 130), true);
            if (state.advRelocs.empty()) ImGui::TextDisabled("%s", lang.Tr("adv_none"));
            {
                ImGuiListClipper clipper;
                clipper.Begin(static_cast<int>(state.advRelocs.size()));
                while (clipper.Step()) {
                    for (int rowIdx = clipper.DisplayStart; rowIdx < clipper.DisplayEnd;
                         ++rowIdx) {
                        const auto& row =
                            state.advRelocs[static_cast<std::size_t>(rowIdx)];
                        ImGui::Text("  %s", lang.Tr("adv_reloc_line"), row.offset, row.type,
                                    row.symbolName.c_str(), row.addend);
                    }
                }
            }
            ImGui::EndChild();
#endif
        }
    } else {
        ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.40f, 1.0f), "%s", lang.Tr("pick_invalid"));
        if (!state.elf.fileName.empty()) ImGui::Text("%s", state.elf.fileName.c_str());
    }

#if defined(PS2X_HUB_LINKED_LIBS)
    if (lang.IsAdvanced()) {
        ImGui::Spacing();
        ImGui::Separator();
        const std::string clamped =
            ps2recomp::PS2Recompiler::ClampFilenameLength("funcao_muito_longa_para_teste", ".cpp", 12);
        const bool reliable =
            ps2recomp::ElfAnalyzer::isReliableSymbolNameForHeuristics("sceCdRead");
        ImGui::TextDisabled(lang.Tr("linked_libs"), clamped.c_str(), reliable ? 1 : 0);
    }
#endif

    ImGui::Spacing();
    ImGui::Separator();
    if (!state.elf.valid) ImGui::BeginDisabled();
    if (ImGui::Button(lang.Tr("continue_btn"), ImVec2(280, 38))) {
        state.currentStep = 1;
    }
    if (!state.elf.valid) {
        ImGui::EndDisabled();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
            ImGui::SetTooltip("%s", lang.Tr("continue_tip"));
        }
    }
}


// Lista de CSVs do Ghidra (v0.1.3): um só widget, usado no Passo 2 (onde a análise
// acontece) e nas Configurações (onde se gerencia) — mesmo estado csvPaths nos dois
// lugares, pela regra de co-localização. Status por arquivo: vermelho quando não existe.
void DrawGhidraCsvControls(HubUiState& state, const char* inputId, bool showNote) {
    auto& lang = ps2xhub::Lang();
    ImGui::Text("%s", lang.Tr("ghidra_optional"));
    ImGui::SetNextItemWidth(520);
    ImGui::InputText(inputId, state.csvInputBuffer, sizeof(state.csvInputBuffer));
    ImGui::SameLine();
#if defined(_WIN32)
    if (ImGui::Button(lang.Tr("choose_csv"))) {
        std::string picked;
        if (PickFileGeneric("Arquivos CSV (*.csv)\0*.csv\0Todos os arquivos (*.*)\0*.*\0",
                            picked)) {
            AddCsvPath(state, picked);
            state.csvInputBuffer[0] = '\0';
        }
    }
    ImGui::SameLine();
#endif
    if (ImGui::Button(lang.Tr("csv_add_btn"))) {
        AddCsvPath(state, state.csvInputBuffer);
        state.csvInputBuffer[0] = '\0';
    }
    if (state.csvPaths.empty()) {
        ImGui::TextDisabled("%s", lang.Tr("csv_none"));
    } else {
        ImGui::Text("%s", lang.Tr("csv_list_count"), state.csvPaths.size());
        int removeIndex = -1;
        for (std::size_t i = 0; i < state.csvPaths.size(); ++i) {
            const std::string& path = state.csvPaths[i];
            std::error_code ec;
            const bool exists = std::filesystem::exists(path, ec);
            ImGui::PushID(static_cast<int>(i));
            if (exists) {
                ImGui::Text("  %zu. %s", i + 1, path.c_str());
            } else {
                ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.40f, 1.0f), "  %zu. %s (%s)", i + 1,
                                   path.c_str(), lang.Tr("csv_not_found"));
            }
            ImGui::SameLine();
            if (ImGui::Button("X")) removeIndex = static_cast<int>(i);
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", lang.Tr("csv_remove_tip"));
            ImGui::PopID();
        }
        if (removeIndex >= 0) {
            RemoveCsvPathAt(state, static_cast<std::size_t>(removeIndex));
        }
        ImGui::TextDisabled("%s", lang.Tr("csv_priority_note"));
    }
    if (showNote) {
        ImGui::TextDisabled("%s", lang.Tr("csv_note"));
    }
}

void DrawStepAnalyze(HubUiState& state) {
    auto& lang = ps2xhub::Lang();
    const int status = state.analysisStatus.load();

    ImGui::TextColored(ImVec4(0.35f, 0.75f, 1.0f, 1.0f), "%s", lang.Tr("step_analyze"));
    ImGui::Separator();
    ImGui::TextWrapped("%s", lang.Tr("analyze_hint"));
    ImGui::Spacing();

    // CSVs do Ghidra também moram aqui: fazem parte da análise (mesma lista das Configurações).
    DrawGhidraCsvControls(state, "##GhidraStep2", false);
    ImGui::Spacing();

#if defined(PS2X_HUB_LINKED_LIBS)
    const bool canRun = state.elf.valid && !state.busy.load();
    if (!canRun) ImGui::BeginDisabled();
    const char* buttonLabel =
        state.busy.load() ? lang.Tr("analyze_running") : lang.Tr("analyze_btn");
    if (ImGui::Button(buttonLabel, ImVec2(280, 40))) {
        StartAnalysis(state);
    }
    if (!canRun) ImGui::EndDisabled();

    ImGui::Spacing();
    if (status == static_cast<int>(AnalysisStatus::Running)) {
        UpdateAnalysisProgress(state);
        const float frac = state.analysisProgress.load();
        char overlay[32];
        std::snprintf(overlay, sizeof(overlay), "%d%%",
                      static_cast<int>(frac * 100.0f + 0.5f));
        ImGui::ProgressBar(frac, ImVec2(320, 0), overlay);
    } else if (status == static_cast<int>(AnalysisStatus::Done)) {
        std::shared_ptr<ps2recomp::ElfAnalyzer> analyzer;
        {
            std::lock_guard<std::mutex> lock(state.mutex);
            analyzer = state.analyzer;
        }
        const std::size_t count = analyzer ? analyzer->getFunctions().size() : 0;
        ImGui::TextColored(ImVec4(0.35f, 0.95f, 0.45f, 1.0f), lang.Tr("analysis_done"), count);
        ImGui::Spacing();
        if (!state.csvPaths.empty()) {
            if (ImGui::Button(lang.Tr("csv_import_btn"), ImVec2(280, 34))) {
                ApplyCsvToAnalyzer(state);
            }
            if (state.csvApplied) {
                ImGui::TextColored(ImVec4(0.35f, 0.95f, 0.45f, 1.0f), "%s", lang.Tr("csv_imported"));
            } else if (state.csvImportFailed) {
                ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.40f, 1.0f), "%s",
                                   lang.Tr("csv_import_failed"));
            }
            ImGui::Spacing();
        }
        if (ImGui::Button(lang.Tr("continue_functions"), ImVec2(280, 38))) {
            state.currentStep = 2;
        }
    } else if (status == static_cast<int>(AnalysisStatus::Failed)) {
        ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.40f, 1.0f), "%s", lang.Tr("analysis_failed"));
    }
#else
    ImGui::TextDisabled("%s", lang.Tr("analysis_failed"));
#endif

    ImGui::Spacing();
    ImGui::Separator();
    DrawLogs(state);
}

void DrawLogs(HubUiState& state, float height) {
    auto& lang = ps2xhub::Lang();
    // Log técnico (captura de cout/cerr): últimas linhas, sempre acessível p/ diagnóstico.
    std::vector<std::string> lines;
    {
        std::lock_guard<std::mutex> lock(state.mutex);
        const std::size_t maxLines = 200;
        const std::size_t begin = state.logs.size() > maxLines ? state.logs.size() - maxLines : 0;
        lines.assign(state.logs.begin() + static_cast<long>(begin), state.logs.end());
    }
    if (ImGui::Button(lang.Tr("copy_all"))) {
        std::string all;
        for (const std::string& line : lines) {
            all += line;
            all += "\n";
        }
        ImGui::SetClipboardText(all.c_str());
    }
    ImGui::SameLine();
    if (ImGui::Button(lang.Tr("clear_logs"))) {
        std::lock_guard<std::mutex> lock(state.mutex);
        state.logs.clear();
        state.logVersion.fetch_add(1);
        state.logSaved = false;
    }
    ImGui::SameLine();
    if (ImGui::Button(lang.Tr("save_log"))) {
        std::ofstream out(state.exeDir + "hub_log.txt");
        if (out) {
            for (const std::string& line : lines) {
                out << line << "\n";
            }
            state.logSaved = true;
        }
    }
    if (state.logSaved) {
        ImGui::TextDisabled("%s hub_log.txt", lang.Tr("log_saved"));
    }
    ImGui::BeginChild("Logs", ImVec2(0, height), true);
    for (const std::string& line : lines) {
        ImGui::TextUnformatted(line.c_str());
    }
    if (!lines.empty() && ImGui::GetScrollMaxY() > 0) {
        ImGui::SetScrollHereY(1.0f);
    }
    ImGui::EndChild();
}

void DrawStepRecompile(HubUiState& state) {
    auto& lang = ps2xhub::Lang();
    const int recompStatus = state.recompStatus.load();

    ImGui::TextColored(ImVec4(0.35f, 0.75f, 1.0f, 1.0f), "%s", lang.Tr("step_recompile"));
    ImGui::Separator();
    ImGui::TextWrapped("%s", lang.Tr("recompile_hint"));
    ImGui::Spacing();

#if defined(PS2X_HUB_LINKED_LIBS)
    if (!state.configSaved) {
        ImGui::TextDisabled("%s", lang.Tr("save_first"));
    } else if (state.busy.load()) {
        ImGui::BeginDisabled();
        ImGui::Button(lang.Tr("recompile_running"), ImVec2(280, 40));
        ImGui::EndDisabled();
        UpdateRecompProgress(state);
        const float frac = state.recompProgress.load();
        char overlay[32];
        std::snprintf(overlay, sizeof(overlay), "%d%%",
                      static_cast<int>(frac * 100.0f + 0.5f));
        ImGui::ProgressBar(frac, ImVec2(320, 0), overlay);
    } else {
        if (ImGui::Button(lang.Tr("recompile_now"), ImVec2(280, 40))) {
            StartRecompilation(state);
        }
    }

    ImGui::Spacing();
    if (recompStatus == static_cast<int>(AnalysisStatus::Done)) {
        ImGui::TextColored(ImVec4(0.35f, 0.95f, 0.45f, 1.0f), lang.Tr("recompile_done"),
                           state.recompFileCount.load());
#if defined(_WIN32)
        ImGui::Spacing();
        if (ImGui::Button(lang.Tr("open_output"), ImVec2(240, 36))) {
            ShellExecuteA(nullptr, "open", state.outputBuffer, nullptr, nullptr, SW_SHOWNORMAL);
        }
#endif
        ImGui::Spacing();
        {
            const int prep = state.prepStatus.load();
            if (prep == static_cast<int>(AnalysisStatus::Running)) {
                ImGui::BeginDisabled();
                ImGui::Button(lang.Tr("prepare_running"), ImVec2(280, 40));
                ImGui::EndDisabled();
                const float t = static_cast<float>(SDL_GetTicks()) / 1000.0f;
                ImGui::ProgressBar(0.5f + 0.5f * std::sin(t * 2.0f), ImVec2(320, 0));
            } else if (ImGui::Button(lang.Tr("prepare_run_btn"), ImVec2(280, 40))) {
                StartPrepareRun(state);
            }
            if (prep == static_cast<int>(AnalysisStatus::Done) && state.runPrepared.load()) {
                ImGui::TextColored(ImVec4(0.35f, 0.95f, 0.45f, 1.0f),
                                   lang.Tr("prepare_done"), state.runPrepCppCount.load(),
                                   state.runPrepHeaderCount.load(),
                                   state.runSourceRoot.c_str());
            } else if (prep == static_cast<int>(AnalysisStatus::Failed) &&
                       state.runPrepareErrorKey[0] != '\0') {
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.45f, 0.40f, 1.0f));
                ImGui::TextWrapped(lang.Tr(state.runPrepareErrorKey),
                                   state.runPrepareErrorDetail.c_str());
                ImGui::PopStyleColor();
            }
        }
#if defined(_WIN32)
        ImGui::Spacing();
        {
            const int buildSt = state.buildStatus.load();
            if (buildSt == static_cast<int>(AnalysisStatus::Running)) {
                ImGui::BeginDisabled();
                ImGui::Button(lang.Tr("build_running"), ImVec2(280, 40));
                ImGui::EndDisabled();
                const float frac = state.buildProgress.load();
                char overlay[32];
                std::snprintf(overlay, sizeof(overlay), "%d%%",
                              static_cast<int>(frac * 100.0f + 0.5f));
                ImGui::ProgressBar(frac, ImVec2(320, 0), overlay);
            } else if (state.runPrepared.load()) {
                if (ImGui::Button(lang.Tr("build_run_btn"), ImVec2(280, 40))) {
                    StartBuildRun(state);
                }
            }
            if (buildSt == static_cast<int>(AnalysisStatus::Done) && state.runBuilt.load()) {
                ImGui::TextColored(ImVec4(0.35f, 0.95f, 0.45f, 1.0f), lang.Tr("build_done"),
                                   state.runBuiltExe.c_str());
            } else if (buildSt == static_cast<int>(AnalysisStatus::Failed) &&
                       state.runBuildErrorKey[0] != '\0') {
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.45f, 0.40f, 1.0f));
                ImGui::TextWrapped(lang.Tr(state.runBuildErrorKey),
                                   state.runBuildErrorDetail.c_str());
                ImGui::PopStyleColor();
            }
        }
#endif
    } else if (recompStatus == static_cast<int>(AnalysisStatus::Failed)) {
        ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.40f, 1.0f), "%s", lang.Tr("recompile_failed"));
    }
#else
    ImGui::TextDisabled("%s", lang.Tr("recompile_failed"));
#endif

    ImGui::Spacing();
    ImGui::Separator();
    DrawLogs(state);
}

ImVec4 OverrideColor(OverrideStatus status) {
    switch (status) {
        case OverrideStatus::Stub:
            return ImVec4(1.0f, 0.45f, 0.40f, 1.0f);
        case OverrideStatus::Skip:
            return ImVec4(0.55f, 0.55f, 0.55f, 1.0f);
        case OverrideStatus::Force:
            return ImVec4(0.40f, 1.0f, 0.45f, 1.0f);
        default:
            return ImGui::GetStyle().Colors[ImGuiCol_Text];
    }
}

#if defined(PS2X_HUB_LINKED_LIBS)
std::string FormatHexDump(std::uint32_t start, const std::vector<std::uint8_t>& bytes) {
    std::string out;
    char buf[16];
    for (std::size_t off = 0; off < bytes.size(); off += 16) {
        std::snprintf(buf, sizeof(buf), "%08x  ", start + static_cast<std::uint32_t>(off));
        out += buf;
        const std::size_t row = std::min<std::size_t>(16, bytes.size() - off);
        for (std::size_t i = 0; i < 16; ++i) {
            if (i < row) {
                std::snprintf(buf, sizeof(buf), "%02x ", bytes[off + i]);
                out += buf;
            } else {
                out += "   ";
            }
        }
        out += " ";
        for (std::size_t i = 0; i < row; ++i) {
            const std::uint8_t c = bytes[off + i];
            out += (c >= 32 && c < 127) ? static_cast<char>(c) : '.';
        }
        out += "\n";
    }
    return out;
}

// Bytes da função por seção do ELF (endereço virtual -> dados da seção), com fallback
// para a imagem bruta do arquivo quando nenhuma seção cobre o intervalo.
std::vector<std::uint8_t> LoadFunctionBytes(const HubUiState& state,
                                            const ps2recomp::Function& func) {
    std::vector<std::uint8_t> out;
    ps2recomp::ElfParser parser(state.elf.path);
    if (parser.parse()) {
        const std::uint64_t wantEnd = func.end;
        for (const auto& sec : parser.getSections()) {
            if (!sec.data) continue;
            const std::uint64_t secStart = sec.address;
            const std::uint64_t secEnd = secStart + sec.size;
            const std::uint64_t begin = std::max<std::uint64_t>(func.start, secStart);
            const std::uint64_t end = std::min<std::uint64_t>(wantEnd, secEnd);
            if (begin < end) {
                const auto* src = sec.data + (begin - secStart);
                out.insert(out.end(), src, src + (end - begin));
            }
        }
        if (!out.empty()) return out;
    }
    if (func.start < state.elf.data.size()) {
        const std::size_t begin = func.start;
        const std::size_t end =
            std::min<std::size_t>(func.end, state.elf.data.size());
        if (end > begin) out.assign(state.elf.data.begin() + static_cast<long>(begin),
                                    state.elf.data.begin() + static_cast<long>(end));
    }
    return out;
}
#endif

void DrawStepFunctions(HubUiState& state) {
    auto& lang = ps2xhub::Lang();

    ImGui::TextColored(ImVec4(0.35f, 0.75f, 1.0f, 1.0f), "%s", lang.Tr("step_functions"));
    ImGui::Separator();
    ImGui::TextWrapped("%s", lang.Tr("step3_purpose_hint"));
    ImGui::Spacing();

#if defined(PS2X_HUB_LINKED_LIBS)
    std::shared_ptr<ps2recomp::ElfAnalyzer> analyzer;
    {
        std::lock_guard<std::mutex> lock(state.mutex);
        analyzer = state.analyzer;
    }
    if (!analyzer) {
        ImGui::TextDisabled("%s", lang.Tr("analysis_first"));
        return;
    }

    const auto& funcs = analyzer->getFunctions();

    ImGui::SetNextItemWidth(-1);
    ImGui::InputTextWithHint("##Search", lang.Tr("search_functions"), state.search,
                             sizeof(state.search));

    const std::string needle = LowerAscii(state.search);
    std::vector<int> filtered;
    filtered.reserve(funcs.size());
    for (int i = 0; i < static_cast<int>(funcs.size()); ++i) {
        if (needle.empty() || LowerAscii(funcs[i].name).find(needle) != std::string::npos) {
            filtered.push_back(i);
        }
    }
    ImGui::TextDisabled(lang.Tr("functions_showing"), filtered.size(), funcs.size());

    ImGui::TextColored(OverrideColor(OverrideStatus::Default), "%s", lang.Tr("strategy_default"));
    ImGui::SameLine();
    ImGui::TextColored(OverrideColor(OverrideStatus::Stub), "%s", lang.Tr("strategy_stub"));
    ImGui::SameLine();
    ImGui::TextColored(OverrideColor(OverrideStatus::Skip), "%s", lang.Tr("strategy_skip"));
    ImGui::SameLine();
    ImGui::TextColored(OverrideColor(OverrideStatus::Force), "%s", lang.Tr("strategy_force"));
    ImGui::Spacing();

    ImGui::BeginChild("FuncList", ImVec2(0, 320), true);
    if (ImGui::BeginTable("Funcs", 3,
                          ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY |
                              ImGuiTableFlags_BordersInnerH)) {
        ImGui::TableSetupColumn(lang.Tr("col_function"));
        ImGui::TableSetupColumn(lang.Tr("col_address"));
        ImGui::TableSetupColumn(lang.Tr("col_size"));
        ImGui::TableHeadersRow();

        ImGuiListClipper clipper;
        clipper.Begin(static_cast<int>(filtered.size()));
        while (clipper.Step()) {
            for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row) {
                const int idx = filtered[static_cast<std::size_t>(row)];
                const auto& func = funcs[static_cast<std::size_t>(idx)];

                OverrideStatus status = OverrideStatus::Default;
                const auto it = state.overrides.find(func.name);
                if (it != state.overrides.end()) status = it->second;

                ImGui::PushStyleColor(ImGuiCol_Text, OverrideColor(status));
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                const bool selected = state.selectedFuncIndex == idx;
                if (ImGui::Selectable(func.name.c_str(), selected)) {
                    state.selectedFuncIndex = idx;
                }
                ImGui::TableSetColumnIndex(1);
                ImGui::Text("0x%08x", func.start);
                ImGui::TableSetColumnIndex(2);
                ImGui::Text("%u", func.end - func.start);
                ImGui::PopStyleColor();
            }
        }
        ImGui::EndTable();
    }
    ImGui::EndChild();

    ImGui::Spacing();
    ImGui::Separator();
    if (state.selectedFuncIndex >= 0 &&
        state.selectedFuncIndex < static_cast<int>(funcs.size())) {
        const auto& func = funcs[static_cast<std::size_t>(state.selectedFuncIndex)];

        if (ImGui::BeginTabBar("InspectorTabs")) {
            if (ImGui::BeginTabItem(lang.Tr("tab_details"))) {
                OverrideStatus current = OverrideStatus::Default;
                const auto found = state.overrides.find(func.name);
                if (found != state.overrides.end()) current = found->second;

                const char* options[4] = {lang.Tr("strategy_default"), lang.Tr("strategy_stub"),
                                          lang.Tr("strategy_skip"), lang.Tr("strategy_force")};
                int choice = static_cast<int>(current);
                ImGui::TextDisabled("%s", lang.Tr("strategy_label"));
                ImGui::SetNextItemWidth(320);
                if (ImGui::Combo("##Strategy", &choice, options, 4)) {
                    state.overrides[func.name] = static_cast<OverrideStatus>(choice);
                }
                if (ImGui::IsItemHovered()) {
                    ImGui::SetTooltip("%s", lang.Tr("strategy_tip"));
                }
                ImGui::Spacing();
                ImGui::Text("%s 0x%08x", lang.Tr("meta_address"), func.start);
                ImGui::Text("%s %u bytes", lang.Tr("meta_size"), func.end - func.start);
                ImGui::Text("%s %zu", lang.Tr("meta_instructions"), func.instructions.size());
                if (lang.IsAdvanced()) {
                    ImGui::TextDisabled(lang.Tr("advanced_calls"), func.callers.size(),
                                        func.callees.size());
                    if (state.advMapForIndex != state.selectedFuncIndex ||
                        state.advMapForCount != funcs.size()) {
                        state.advNameByAddr.clear();
                        state.advNameByAddr.reserve(funcs.size() * 2);
                        for (const auto& entry : funcs) {
                            state.advNameByAddr.emplace(entry.start, entry.name);
                        }
                        state.advMapForIndex = state.selectedFuncIndex;
                        state.advMapForCount = funcs.size();
                    }
                    auto drawAddrList = [&](const char* childId, const char* titleKey,
                                            const std::vector<std::uint32_t>& addrs) {
                        ImGui::Text("%s", lang.Tr(titleKey));
                        ImGui::BeginChild(childId, ImVec2(0, 110), true);
                        if (addrs.empty()) {
                            ImGui::TextDisabled("%s", lang.Tr("adv_none"));
                        } else {
                            for (const std::uint32_t addr : addrs) {
                                const auto foundName = state.advNameByAddr.find(addr);
                                if (foundName != state.advNameByAddr.end()) {
                                    ImGui::Text("  %s 0x%08x", foundName->second.c_str(), addr);
                                } else {
                                    ImGui::Text("  0x%08x", addr);
                                }
                            }
                        }
                        ImGui::EndChild();
                    };
                    drawAddrList("AdvCallers", "adv_callers_title", func.callers);
                    drawAddrList("AdvCallees", "adv_callees_title", func.callees);
                    std::size_t nCall = 0, nJump = 0, nMmi = 0, nVu = 0, nMmio = 0, nDelay = 0;
                    for (const auto& inst : func.instructions) {
                        if (inst.isCall) ++nCall;
                        if (inst.isJump || inst.isBranch) ++nJump;
                        if (inst.isMMI) ++nMmi;
                        if (inst.isVU) ++nVu;
                        if (inst.isMmio) ++nMmio;
                        if (inst.hasDelaySlot) ++nDelay;
                    }
                    ImGui::TextDisabled(lang.Tr("adv_flag_counts"), nCall, nJump, nMmi, nVu,
                                        nMmio, nDelay);
                }
                ImGui::EndTabItem();
            }

            if (lang.IsAdvanced() && ImGui::BeginTabItem(lang.Tr("tab_instructions"))) {
                ImGui::BeginChild("InstList", ImVec2(0, 230), true);
                ImGuiListClipper clipper;
                clipper.Begin(static_cast<int>(func.instructions.size()));
                while (clipper.Step()) {
                    for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row) {
                        const auto& inst =
                            func.instructions[static_cast<std::size_t>(row)];
                        std::string flags;
                        if (inst.isCall) flags += " CALL";
                        if (inst.isJump) flags += " JMP";
                        if (inst.isBranch) flags += " BR";
                        if (inst.isReturn) flags += " RET";
                        if (inst.isMMI) flags += " MMI";
                        if (inst.isVU) flags += " VU";
                        if (inst.isMmio) flags += " MMIO";
                        if (inst.hasDelaySlot) flags += " DS";
                        ImGui::Text("0x%08x  %s%s", inst.address,
                                    inst.disassembly.c_str(), flags.c_str());
                    }
                }
                ImGui::EndChild();
                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem(lang.Tr("tab_hex"))) {
                if (state.hexForIndex != state.selectedFuncIndex) {
                    const std::vector<std::uint8_t> bytes = LoadFunctionBytes(state, func);
                    state.hexText = FormatHexDump(func.start, bytes);
                    state.hexForIndex = state.selectedFuncIndex;
                }
                ImGui::BeginChild("HexView", ImVec2(0, 230), true);
                ImGui::TextUnformatted(state.hexText.c_str());
                ImGui::EndChild();
                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem(lang.Tr("tab_code"))) {
                const bool recompDone =
                    state.recompStatus.load() == static_cast<int>(AnalysisStatus::Done);
                if (!recompDone) {
                    ImGui::TextDisabled("%s", lang.Tr("preview_not_yet"));
                } else {
                    const std::size_t scanCount = state.recompFileCount.load();
                    if (state.genFilesForCount != scanCount) {
                        state.generatedFiles.clear();
                        std::error_code ec;
                        for (const auto& entry :
                             std::filesystem::directory_iterator(state.outputBuffer, ec)) {
                            if (entry.is_regular_file(ec) &&
                                entry.path().extension() == ".cpp") {
                                state.generatedFiles.push_back(entry.path().string());
                            }
                        }
                        state.genFilesForCount = scanCount;
                        state.previewForIndex = -1;
                    }

                    if (state.previewForIndex != state.selectedFuncIndex) {
                        state.previewBuf.clear();
                        state.previewNotFound = true;
                        char hexbuf[16];
                        std::snprintf(hexbuf, sizeof(hexbuf), "%x", func.start);
                        const std::string suffixA = std::string("_0x") + hexbuf + ".cpp";
                        const std::string suffixB = std::string("func_") + hexbuf + ".cpp";
                        for (const std::string& file : state.generatedFiles) {
                            const std::string lower = LowerAscii(file);
                            if (lower.ends_with(suffixA) || lower.ends_with(suffixB)) {
                                std::ifstream in(file, std::ios::binary);
                                const std::string text((std::istreambuf_iterator<char>(in)),
                                                       std::istreambuf_iterator<char>());
                                state.previewBuf.assign(text.begin(), text.end());
                                state.previewBuf.push_back('\0');
                                state.previewNotFound = false;
                                break;
                            }
                        }
                        state.previewForIndex = state.selectedFuncIndex;
                    }

                    if (state.previewNotFound) {
                        ImGui::TextDisabled("%s", lang.Tr("preview_not_found"));
                    } else {
                        if (ImGui::Button(lang.Tr("copy_all"))) {
                            ImGui::SetClipboardText(state.previewBuf.data());
                        }
                        ImGui::InputTextMultiline("##Preview", state.previewBuf.data(),
                                                  state.previewBuf.size(), ImVec2(-1, 230),
                                                  ImGuiInputTextFlags_ReadOnly);
                    }
                }
                ImGui::EndTabItem();
            }
            ImGui::EndTabBar();
        }
    } else {
        ImGui::TextDisabled("%s", lang.Tr("select_function_first"));
    }
#else
    ImGui::TextDisabled("%s", lang.Tr("analysis_first"));
#endif
}

void DrawStepAdjust(HubUiState& state) {
    auto& lang = ps2xhub::Lang();

    ImGui::TextColored(ImVec4(0.35f, 0.75f, 1.0f, 1.0f), "%s", lang.Tr("step_adjust"));
    ImGui::Separator();
    ImGui::TextWrapped("%s", lang.Tr("adjust_hint"));
    ImGui::Spacing();

    ImGui::Text("%s", lang.Tr("output_folder"));
    ImGui::SetNextItemWidth(520);
    ImGui::InputText("##Output", state.outputBuffer, sizeof(state.outputBuffer));
    ImGui::SameLine();
#if defined(_WIN32)
    if (ImGui::Button(lang.Tr("choose_folder"))) {
        std::string picked;
        if (PickFolder(picked)) {
            std::snprintf(state.outputBuffer, sizeof(state.outputBuffer), "%s", picked.c_str());
            state.configSaved = false;
        }
    }
#endif

    ImGui::Spacing();
    ImGui::Text("%s", lang.Tr("ghidra_optional"));
    if (!state.csvPaths.empty()) {
        ImGui::Text("%s", lang.Tr("csv_list_count"), state.csvPaths.size());
        for (const std::string& path : state.csvPaths) {
            ImGui::Text("  %s", path.c_str());
        }
    } else {
        ImGui::TextDisabled("%s", lang.Tr("csv_none"));
    }
    if (ImGui::Button(lang.Tr("settings_btn"))) {
        state.showSettings = true;
    }

    ImGui::Spacing();
    ImGui::Checkbox(lang.Tr("single_file"), &state.singleFile);

    if (lang.IsAdvanced()) {
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Text("%s", lang.Tr("advanced_patches_title"));
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("%s", lang.Tr("patches_tip"));
        }
        ImGui::Checkbox(lang.Tr("patch_syscalls_label"), &state.patchSyscalls);
        ImGui::Checkbox(lang.Tr("patch_cop0_label"), &state.patchCop0);
        ImGui::Checkbox(lang.Tr("patch_cache_label"), &state.patchCache);
    }

#if defined(PS2X_HUB_LINKED_LIBS)
    if (lang.IsAdvanced()) {
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Text("%s", lang.Tr("adv_config_title"));

        std::error_code ec;
        const bool configExists = std::filesystem::exists(state.configPath, ec);
        if (!state.tablesLoaded && configExists) {
            LoadConfigTables(state);
            state.tablesLoaded = true;
        }

        ImGui::Text("%s", lang.Tr("patches_title"));
        int removePatch = -1;
        for (int i = 0; i < static_cast<int>(state.patchRows.size()); ++i) {
            PatchRow& row = state.patchRows[static_cast<std::size_t>(i)];
            ImGui::PushID(i);
            ImGui::SetNextItemWidth(150);
            ImGui::InputText("##Addr", row.address, sizeof(row.address));
            ImGui::SameLine();
            ImGui::SetNextItemWidth(150);
            ImGui::InputText("##Val", row.value, sizeof(row.value));
            ImGui::SameLine();
            if (ImGui::Button("X")) removePatch = i;
            ImGui::PopID();
        }
        if (removePatch >= 0) {
            state.patchRows.erase(state.patchRows.begin() + removePatch);
        }
        if (ImGui::Button(lang.Tr("add_row"))) {
            state.patchRows.push_back(PatchRow{});
        }

        ImGui::Spacing();
        ImGui::Text("%s", lang.Tr("mmio_title"));
        int removeMmio = -1;
        for (int i = 0; i < static_cast<int>(state.mmioRows.size()); ++i) {
            MmioRow& row = state.mmioRows[static_cast<std::size_t>(i)];
            ImGui::PushID(1000 + i);
            ImGui::SetNextItemWidth(150);
            ImGui::InputText("##Inst", row.instruction, sizeof(row.instruction));
            ImGui::SameLine();
            ImGui::SetNextItemWidth(150);
            ImGui::InputText("##Mmio", row.mmio, sizeof(row.mmio));
            ImGui::SameLine();
            if (ImGui::Button("X")) removeMmio = i;
            ImGui::PopID();
        }
        if (removeMmio >= 0) {
            state.mmioRows.erase(state.mmioRows.begin() + removeMmio);
        }
        if (ImGui::Button(lang.Tr("add_row##Mmio"))) {
            state.mmioRows.push_back(MmioRow{});
        }

        ImGui::TextDisabled(lang.Tr("jump_tables_info"), state.jumpRows.size());
        {
            bool changed = false;
            int removeTable = -1;
            int removeEntryTable = -1;
            int removeEntryIndex = -1;

            for (int t = 0; t < static_cast<int>(state.jumpRows.size()); ++t) {
                JumpTableRow& table = state.jumpRows[static_cast<std::size_t>(t)];
                ImGui::PushID(2000 + t);

                changed |= ImGui::InputText("##JumpAddr", table.address, sizeof(table.address));
                ImGui::SameLine();
                ImGui::SetNextItemWidth(90);
                changed |= ImGui::InputText("##JumpBase", table.baseRegister,
                                            sizeof(table.baseRegister));
                ImGui::SameLine();
                if (ImGui::Button("X")) removeTable = t;

                for (int e = 0; e < static_cast<int>(table.entries.size()); ++e) {
                    JumpEntryRow& entry = table.entries[static_cast<std::size_t>(e)];
                    ImGui::PushID(3000 + e);
                    ImGui::SetNextItemWidth(80);
                    changed |= ImGui::InputText("##JumpIdx", entry.index, sizeof(entry.index));
                    ImGui::SameLine();
                    ImGui::TextUnformatted("->");
                    ImGui::SameLine();
                    ImGui::SetNextItemWidth(150);
                    changed |= ImGui::InputText("##JumpTarget", entry.target, sizeof(entry.target));
                    ImGui::SameLine();
                    if (ImGui::Button("X")) {
                        removeEntryTable = t;
                        removeEntryIndex = e;
                    }
                    ImGui::PopID();
                }
                if (ImGui::Button(lang.Tr("jump_add_entry"))) {
                    JumpEntryRow entry;
                    std::snprintf(entry.index, sizeof(entry.index), "%zu", table.entries.size());
                    table.entries.push_back(entry);
                    changed = true;
                }
                ImGui::PopID();
                ImGui::Spacing();
            }

            if (removeEntryTable >= 0 && removeEntryIndex >= 0) {
                auto& entries =
                    state.jumpRows[static_cast<std::size_t>(removeEntryTable)].entries;
                entries.erase(entries.begin() + removeEntryIndex);
                changed = true;
            }
            if (removeTable >= 0) {
                state.jumpRows.erase(state.jumpRows.begin() + removeTable);
                changed = true;
            }
            if (ImGui::Button(lang.Tr("jump_add_table"))) {
                state.jumpRows.push_back(JumpTableRow{});
                changed = true;
            }
            if (changed) state.configSaved = false;
        }
        ImGui::Spacing();
        if (ImGui::Button(lang.Tr("reload_disk"))) {
            LoadConfigTables(state);
        }
        ImGui::SameLine();
        if (ImGui::Button(lang.Tr("save_tables"))) {
            SaveConfigTables(state);
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Text("%s", lang.Tr("toml_title"));
        if (!configExists) {
            ImGui::TextDisabled("%s", lang.Tr("toml_not_saved"));
        } else {
            if (!state.tomlLoaded) LoadTomlEditor(state);
            if (ImGui::Button(lang.Tr("reload_disk##Toml"))) {
                LoadTomlEditor(state);
            }
            ImGui::SameLine();
            const bool tomlCanSave = state.tomlError.empty();
            if (!tomlCanSave) ImGui::BeginDisabled();
            if (ImGui::Button(lang.Tr("save_raw"))) {
                if (SaveTomlRaw(state)) LoadConfigTables(state);
            }
            if (!tomlCanSave) {
                ImGui::EndDisabled();
                if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
                    ImGui::SetTooltip("%s", lang.Tr("toml_save_blocked"));
                }
            }
            ImGui::SameLine();
            if (ImGui::Button(lang.Tr("copy_all"))) {
                ImGui::SetClipboardText(state.tomlBuf.data());
            }
            if (state.tomlDirty) {
                ImGui::TextColored(ImVec4(1.0f, 0.80f, 0.35f, 1.0f), "%s", lang.Tr("toml_unsaved"));
            }
            const bool edited = ImGui::InputTextMultiline(
                "##TomlEditor", state.tomlBuf.data(), state.tomlBuf.size(), ImVec2(-1, 260));
            if (edited) {
                state.tomlDirty = true;
                state.configSaved = false;
                ValidateTomlBuffer(state);
            }
            if (state.tomlError.empty()) {
                ImGui::TextColored(ImVec4(0.45f, 0.85f, 0.50f, 1.0f), "%s",
                                   lang.Tr("toml_valid"));
            } else {
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.45f, 0.40f, 1.0f));
                ImGui::TextWrapped("%s", lang.Tr("toml_invalid"), state.tomlError.c_str());
                ImGui::PopStyleColor();
            }
        }
    }
#endif

    std::size_t applied = 0;
    for (const auto& [name, status] : state.overrides) {
        (void)name;
        if (status != OverrideStatus::Default) ++applied;
    }
    ImGui::Spacing();
    ImGui::TextDisabled(lang.Tr("adjust_applied"), applied);

    ImGui::Spacing();
    ImGui::Separator();
#if defined(PS2X_HUB_LINKED_LIBS)
    if (ImGui::Button(lang.Tr("menu_save_config"), ImVec2(280, 40))) {
        SaveHubConfig(state);
    }
#else
    ImGui::BeginDisabled();
    ImGui::Button(lang.Tr("menu_save_config"), ImVec2(280, 40));
    ImGui::EndDisabled();
#endif

    if (state.configSaved) {
        ImGui::Spacing();
        ImGui::TextColored(ImVec4(0.35f, 0.95f, 0.45f, 1.0f), "%s %s",
                           lang.Tr("config_saved"), state.configPath.c_str());
    } else if (!state.configError.empty()) {
        ImGui::Spacing();
        ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.40f, 1.0f), "%s", lang.Tr("config_failed"));
        if (lang.IsAdvanced()) {
            ImGui::TextDisabled("%s", state.configError.c_str());
        }
    }
}

void DrawStepPlaceholder(const HubUiState& state, int step) {
    auto& lang = ps2xhub::Lang();
    ImGui::TextColored(ImVec4(0.35f, 0.75f, 1.0f, 1.0f), "%s", lang.Tr(kStepKeys[step]));
    ImGui::Separator();
    ImGui::TextWrapped(lang.Tr("coming_soon"), lang.Tr(kStepKeys[step]));
    (void)state;
}

