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


std::string TrimCsvField(const std::string& text) {
    std::size_t first = 0;
    while (first < text.size() && std::isspace(static_cast<unsigned char>(text[first]))) first++;
    std::size_t last = text.size();
    while (last > first && std::isspace(static_cast<unsigned char>(text[last - 1]))) last--;
    return text.substr(first, last - first);
}

// Adiciona um CSV à lista (ignora vazio e duplicado exato) e invalida estados derivados.
void AddCsvPath(HubUiState& state, const std::string& rawPath) {
    const std::string path = TrimCsvField(rawPath);
    if (path.empty()) return;
    if (std::find(state.csvPaths.begin(), state.csvPaths.end(), path) != state.csvPaths.end()) return;
    state.csvPaths.push_back(path);
    state.csvApplied = false;
    state.csvImportFailed = false;
    state.configSaved = false;
}

void RemoveCsvPathAt(HubUiState& state, std::size_t index) {
    if (index >= state.csvPaths.size()) return;
    state.csvPaths.erase(state.csvPaths.begin() + static_cast<std::ptrdiff_t>(index));
    state.csvApplied = false;
    state.csvImportFailed = false;
    state.configSaved = false;
}

#if defined(PS2X_HUB_LINKED_LIBS)
// Aplica a lista inteira, em ordem, ao analisador. importGhidraMap renomeia por endereço
// ou acrescenta a função — chamá-lo em sequência é cumulativo e o último arquivo vence
// em endereços repetidos (mesma regra do CSV mesclado no config, ver WriteMergedGhidraCsv).
bool ApplyCsvPathsToAnalyzer(const std::shared_ptr<ps2recomp::ElfAnalyzer>& analyzer,
                             const std::vector<std::string>& paths) {
    if (!analyzer || paths.empty()) return false;
    bool allOk = true;
    for (const std::string& path : paths) {
        if (!analyzer->importGhidraMap(path)) allOk = false;
    }
    return allOk;
}
#endif

#if defined(PS2X_HUB_LINKED_LIBS)
void StartAnalysis(HubUiState& state) {
    if (state.busy.exchange(true)) return;
    state.analysisStatus.store(static_cast<int>(AnalysisStatus::Running));
    {
        std::lock_guard<std::mutex> lock(state.mutex);
        state.analysisLogScan = state.logs.size();
    }
    state.analysisProgress.store(0.0f);
    const std::string path = state.elf.path;
    const std::vector<std::string> csvPaths = state.csvPaths;
    state.worker = std::async(std::launch::async, [&state, path, csvPaths]() {
        try {
            auto analyzer = std::make_shared<ps2recomp::ElfAnalyzer>(path);
            bool ok = analyzer->analyze();
            bool csvOk = true;
            if (ok && !csvPaths.empty()) {
                // Mapas do Ghidra aplicados junto da análise, ainda na thread, em ordem:
                // o analisador só é publicado depois, então a lista já nasce nomeada.
                csvOk = ApplyCsvPathsToAnalyzer(analyzer, csvPaths);
            }
            {
                std::lock_guard<std::mutex> lock(state.mutex);
                if (ok) {
                    state.analyzer = analyzer;
                    state.csvApplied = csvOk && !csvPaths.empty();
                    state.csvImportFailed = !csvOk && !csvPaths.empty();
                    state.analysisStatus.store(static_cast<int>(AnalysisStatus::Done));
                } else {
                    state.analysisStatus.store(static_cast<int>(AnalysisStatus::Failed));
                }
            }
        } catch (const std::exception& e) {
            {
                std::lock_guard<std::mutex> lock(state.mutex);
                state.logs.push_back(std::string("[Hub] exceção na análise: ") + e.what());
                state.logVersion.fetch_add(1);
            }
            state.analysisStatus.store(static_cast<int>(AnalysisStatus::Failed));
        } catch (...) {
            state.analysisStatus.store(static_cast<int>(AnalysisStatus::Failed));
        }
        state.busy.store(false);
    });
}
#endif

#if defined(PS2X_HUB_LINKED_LIBS)
// ConfigService (F3a): gera a base via analyzer (se ainda não existir), carrega a struct
// completa com ConfigManager, aplica os campos da UI + estratégias e salva de volta.
// Round-trip: patches/mmio/jump tables lidos são preservados no novo save (os comentários
// e a seção [performance] do TOML gerado se perdem — comportamento do próprio ConfigManager).
// Backup automático do config antes de sobrescrever (garantia interna, decisão do usuário):
// copia para backups/config-<YYYYMMDD-HHMMSS>.toml e mantém só os 5 mais recentes.
// Falha aqui NÃO bloqueia o salvamento — é rede de segurança, não porteira.
bool BackupConfigFile(const std::string& configPath) {
    namespace fs = std::filesystem;
    std::error_code ec;
    const fs::path src(configPath);
    if (!fs::exists(src, ec)) return true;

    fs::path dir = src.parent_path() / "backups";
    if (dir.empty()) dir = "backups";
    fs::create_directories(dir, ec);
    if (ec) return false;

    const std::time_t now = std::time(nullptr);
    std::tm tm{};
#if defined(_WIN32)
    localtime_s(&tm, &now);
#else
    localtime_r(&now, &tm);
#endif
    char stamp[32] = "";
    std::strftime(stamp, sizeof(stamp), "%Y%m%d-%H%M%S", &tm);

    const fs::path dest = dir / (std::string("config-") + stamp + ".toml");
    fs::copy_file(src, dest, fs::copy_options::overwrite_existing, ec);
    if (ec) return false;

    std::vector<fs::path> files;
    for (const auto& entry : fs::directory_iterator(dir, ec)) {
        if (entry.is_regular_file(ec) &&
            entry.path().filename().string().rfind("config-", 0) == 0) {
            files.push_back(entry.path());
        }
    }
    std::sort(files.begin(), files.end(), [](const fs::path& a, const fs::path& b) {
        return a.filename().string() < b.filename().string();
    });
    while (files.size() > 5) {
        fs::remove(files.front(), ec);
        files.erase(files.begin());
    }
    return true;
}

// Mescla vários CSVs do Ghidra num só (regra explícita do ghidra_output, PLANO_03 v0.1.3):
// o upstream aceita um único arquivo no config, então com 2+ CSVs na lista geramos
// hub_ghidra_merged.csv ao lado do config, com dedup pelo endereço inicial — o último
// arquivo vence, mesma regra de ApplyCsvPathsToAnalyzer. Linhas vão verbatim (sem inventar
// dados); cabeçalho (Name,...) é descartado e reemitido uma vez; linhas sem os campos
// mínimos que o parser exige são ignoradas, como os dois importadores já fazem.
bool WriteMergedGhidraCsv(const std::vector<std::string>& paths, const std::string& destPath,
                          std::size_t& outRows, std::string& error) {
    std::vector<std::string> order;
    std::map<std::string, std::string> byStart;
    for (const std::string& path : paths) {
        std::ifstream file(path);
        if (!file) {
            error = "não consegui abrir " + path;
            return false;
        }
        std::string line;
        bool firstLine = true;
        while (std::getline(file, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (firstLine && line.find("Name") != std::string::npos) {
                firstLine = false;
                continue;
            }
            firstLine = false;
            if (TrimCsvField(line).empty()) continue;
            const std::size_t c1 = line.find(',');
            if (c1 == std::string::npos) continue;
            const std::size_t c2 = line.find(',', c1 + 1);
            if (c2 == std::string::npos) continue;
            std::string key = TrimCsvField(line.substr(c1 + 1, c2 - c1 - 1));
            for (char& ch : key) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
            if (key.empty()) continue;
            if (byStart.find(key) == byStart.end()) order.push_back(key);
            byStart[key] = line;
        }
    }
    std::ofstream out(destPath, std::ios::binary | std::ios::trunc);
    if (!out) {
        error = "não consegui escrever " + destPath;
        return false;
    }
    out << "Name,Start,End,Size\n";
    for (const std::string& key : order) out << byStart[key] << "\n";
    outRows = order.size();
    return static_cast<bool>(out);
}

// O que vai para ghidra_output: 0 CSVs -> ""; 1 -> o caminho dele (comportamento atual);
// 2+ -> hub_ghidra_merged.csv gerado ao lado do config. Falha na mescla aborta o salvamento
// (config incoerente é pior que config não salvo) e explica em configError.
std::string ResolveGhidraOutputForConfig(HubUiState& state, bool& ok) {
    ok = true;
    if (state.csvPaths.empty()) return "";
    if (state.csvPaths.size() == 1) return state.csvPaths.front();
    namespace fs = std::filesystem;
    const fs::path configPath(state.configPath);
    fs::path dest = configPath.parent_path() / "hub_ghidra_merged.csv";
    if (dest.parent_path().empty()) dest = "hub_ghidra_merged.csv";
    std::size_t rows = 0;
    std::string error;
    if (!WriteMergedGhidraCsv(state.csvPaths, dest.string(), rows, error)) {
        state.configError = "Falha ao mesclar os CSVs do Ghidra: " + error +
                            ". O config não foi salvo — corrija a lista e salve de novo.";
        ok = false;
        return "";
    }
    {
        std::lock_guard<std::mutex> lock(state.mutex);
        char buf[256];
        std::snprintf(buf, sizeof(buf),
                      "[Hub] ghidra_output: %zu CSVs mesclados -> hub_ghidra_merged.csv "
                      "(%zu linhas; em endereços repetidos, o último arquivo venceu).",
                      state.csvPaths.size(), rows);
        state.logs.push_back(buf);
        state.logVersion.fetch_add(1);
    }
    return dest.string();
}

// Recupera config.toml gravado com bytes CP1252 (caminhos com acento vindos dos
// seletores ANSI antigos): se o arquivo NAO e UTF-8 valido, converte CP1252->UTF-8
// preservando todo o conteudo. Arquivo ja valido nao e tocado.
bool HealConfigEncoding(const std::string& path) {
#if defined(_WIN32)
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (text.empty()) return false;
    const int size = static_cast<int>(text.size());
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), size, nullptr, 0) > 0) {
        return false;  // ja e UTF-8 valido; o erro de parse e outro
    }
    const int wlen = MultiByteToWideChar(1252, 0, text.data(), size, nullptr, 0);
    if (wlen <= 0) return false;
    std::vector<wchar_t> wide(static_cast<std::size_t>(wlen));
    if (MultiByteToWideChar(1252, 0, text.data(), size, wide.data(), wlen) <= 0) return false;
    const int ulen = WideCharToMultiByte(CP_UTF8, 0, wide.data(), wlen, nullptr, 0, nullptr, nullptr);
    if (ulen <= 0) return false;
    std::string utf8(static_cast<std::size_t>(ulen), '\0');
    if (WideCharToMultiByte(CP_UTF8, 0, wide.data(), wlen, utf8.data(), ulen, nullptr, nullptr) <= 0) {
        return false;
    }
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out << utf8;
    return static_cast<bool>(out);
#else
    (void)path;
    return false;
#endif
}

bool SaveHubConfig(HubUiState& state) {
    state.configSaved = false;
    state.configError.clear();
    try {
        std::error_code ec;
        if (!std::filesystem::exists(state.configPath, ec)) {
            std::shared_ptr<ps2recomp::ElfAnalyzer> analyzer;
            {
                std::lock_guard<std::mutex> lock(state.mutex);
                analyzer = state.analyzer;
            }
            if (!analyzer || !analyzer->generateToml(state.configPath)) {
                state.configError = "generateToml failed";
                return false;
            }
        }

        ps2recomp::ConfigManager manager(state.configPath);
        ps2recomp::RecompilerConfig config;
        try {
            config = manager.loadConfig();
        } catch (const std::exception&) {
            if (!HealConfigEncoding(state.configPath)) throw;
            config = manager.loadConfig();
        }

        config.inputPath = state.elf.path;
        config.outputPath = state.outputBuffer;
        bool ghidraOk = true;
        config.ghidraMapPath = ResolveGhidraOutputForConfig(state, ghidraOk);
        if (!ghidraOk) return false;
        config.singleFileOutput = state.singleFile;
        config.patchSyscalls = state.patchSyscalls;
        config.patchCop0 = state.patchCop0;
        config.patchCache = state.patchCache;

        const auto baseName = [](const std::string& entry) {
            const std::size_t at = entry.find('@');
            return at == std::string::npos ? entry : entry.substr(0, at);
        };
        const auto stripOverridden = [&](std::vector<std::string>& list) {
            list.erase(std::remove_if(list.begin(), list.end(), [&](const std::string& entry) {
                           return state.overrides.count(baseName(entry)) > 0;
                       }),
                       list.end());
        };
        stripOverridden(config.stubImplementations);
        stripOverridden(config.skipFunctions);

        for (const auto& [name, status] : state.overrides) {
            if (status == OverrideStatus::Stub) {
                if (std::find(config.stubImplementations.begin(), config.stubImplementations.end(),
                              name) == config.stubImplementations.end()) {
                    config.stubImplementations.push_back(name);
                }
            } else if (status == OverrideStatus::Skip) {
                if (std::find(config.skipFunctions.begin(), config.skipFunctions.end(), name) ==
                    config.skipFunctions.end()) {
                    config.skipFunctions.push_back(name);
                }
            }
        }

        BackupConfigFile(state.configPath);
        manager.saveConfig(config);
        state.configSaved = true;
        return true;
    } catch (const std::exception& e) {
        state.configError = e.what();
        return false;
    }
}
#endif

#if defined(PS2X_HUB_LINKED_LIBS)
// Recompilação (F3b): roda PS2Recompiler em thread com o config já salvo.
// Ao concluir, conta os .cpp gerados na pasta de saída (na própria thread).
#if defined(PS2X_HUB_LINKED_LIBS)
bool LoadConfigTables(HubUiState& state) {
    try {
        ps2recomp::ConfigManager manager(state.configPath);
        const ps2recomp::RecompilerConfig config = manager.loadConfig();
        state.patchRows.clear();
        for (const auto& [addr, value] : config.patches) {
            PatchRow row;
            std::snprintf(row.address, sizeof(row.address), "0x%08x", addr);
            std::snprintf(row.value, sizeof(row.value), "%s", value.c_str());
            state.patchRows.push_back(row);
        }
        state.mmioRows.clear();
        for (const auto& [inst, mmio] : config.mmioByInstructionAddress) {
            MmioRow row;
            std::snprintf(row.instruction, sizeof(row.instruction), "0x%08x", inst);
            std::snprintf(row.mmio, sizeof(row.mmio), "0x%08x", mmio);
            state.mmioRows.push_back(row);
        }
        state.jumpTableCount = config.jumpTables.size();
        state.jumpTableSummaries.clear();
        state.jumpTableEntries.clear();
        state.jumpRows.clear();
        for (const auto& table : config.jumpTables) {
            char buf[160];
            std::snprintf(buf, sizeof(buf), ps2xhub::Lang().Tr("jump_table_line"), table.address,
                          table.baseRegister, table.entries.size());
            state.jumpTableSummaries.push_back(buf);

            JumpTableRow row;
            std::snprintf(row.address, sizeof(row.address), "0x%08x", table.address);
            std::snprintf(row.baseRegister, sizeof(row.baseRegister), "%u", table.baseRegister);
            for (const auto& entry : table.entries) {
                char ebuf[160];
                std::snprintf(ebuf, sizeof(ebuf), ps2xhub::Lang().Tr("jump_entry_line"),
                              static_cast<std::size_t>(entry.index), entry.target);
                state.jumpTableEntries.push_back(ebuf);

                JumpEntryRow erow;
                std::snprintf(erow.index, sizeof(erow.index), "%zu",
                              static_cast<std::size_t>(entry.index));
                std::snprintf(erow.target, sizeof(erow.target), "0x%08x", entry.target);
                row.entries.push_back(erow);
            }
            state.jumpRows.push_back(std::move(row));
        }
        state.tablesLoaded = true;
        return true;
    } catch (const std::exception& e) {
        state.configError = e.what();
        return false;
    }
}

bool SaveConfigTables(HubUiState& state) {
    try {
        ps2recomp::ConfigManager manager(state.configPath);
        ps2recomp::RecompilerConfig config = manager.loadConfig();
        config.patches.clear();
        for (const PatchRow& row : state.patchRows) {
            if (row.address[0] == '\0') continue;
            const std::uint32_t addr = static_cast<std::uint32_t>(std::stoul(row.address, nullptr, 0));
            config.patches[addr] = row.value;
        }
        config.mmioByInstructionAddress.clear();
        for (const MmioRow& row : state.mmioRows) {
            if (row.instruction[0] == '\0') continue;
            const std::uint32_t inst =
                static_cast<std::uint32_t>(std::stoul(row.instruction, nullptr, 0));
            const std::uint32_t mmio = static_cast<std::uint32_t>(std::stoul(row.mmio, nullptr, 0));
            config.mmioByInstructionAddress[inst] = mmio;
        }
        config.jumpTables.clear();
        for (const JumpTableRow& row : state.jumpRows) {
            if (row.address[0] == '\0') continue;
            ps2recomp::JumpTable table;
            table.address = static_cast<std::uint32_t>(std::stoul(row.address, nullptr, 0));
            table.baseRegister =
                row.baseRegister[0] != '\0'
                    ? static_cast<std::uint32_t>(std::stoul(row.baseRegister, nullptr, 0))
                    : 0;
            for (const JumpEntryRow& erow : row.entries) {
                if (erow.target[0] == '\0') continue;
                ps2recomp::JumpTableEntry entry;
                entry.index = erow.index[0] != '\0'
                                  ? static_cast<std::uint32_t>(std::stoul(erow.index, nullptr, 0))
                                  : 0;
                entry.target = static_cast<std::uint32_t>(std::stoul(erow.target, nullptr, 0));
                table.entries.push_back(entry);
            }
            config.jumpTables.push_back(std::move(table));
        }
        BackupConfigFile(state.configPath);
        manager.saveConfig(config);
        state.configSaved = true;
        state.configError.clear();
        return true;
    } catch (const std::exception& e) {
        state.configError = e.what();
        return false;
    }
}
#endif

#if defined(PS2X_HUB_LINKED_LIBS)
// Validação de sintaxe do editor TOML (v0.1.4): mesmo parser do ConfigManager
// (toml11, exposto PUBLIC pela ps2_recomp_lib). tomlError vazia = válido; o
// detalhe guarda só a primeira linha do erro do parser (posição do problema).
void ValidateTomlBuffer(HubUiState& state) {
    state.tomlError.clear();
    if (state.tomlBuf.empty()) return;
    try {
        std::istringstream input(state.tomlBuf.data());
        toml::parse(input);
    } catch (const std::exception& e) {
        std::string message = e.what();
        const std::size_t newline = message.find('\n');
        if (newline != std::string::npos) message.erase(newline);
        state.tomlError = message;
    }
}
#endif

bool LoadTomlEditor(HubUiState& state) {
    std::ifstream file(state.configPath, std::ios::binary);
    if (!file) return false;
    const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    state.tomlBuf.assign(text.begin(), text.end());
    state.tomlBuf.push_back('\0');
    state.tomlLoaded = true;
    state.tomlDirty = false;
#if defined(PS2X_HUB_LINKED_LIBS)
    ValidateTomlBuffer(state);
#endif
    return true;
}

bool SaveTomlRaw(HubUiState& state) {
#if defined(PS2X_HUB_LINKED_LIBS)
    // Nunca grava sintaxe inválida: valida antes de backup/escrita e explica o erro.
    ValidateTomlBuffer(state);
    if (!state.tomlError.empty()) {
        state.configError = state.tomlError;
        return false;
    }
#endif
    BackupConfigFile(state.configPath);
    std::ofstream file(state.configPath, std::ios::binary | std::ios::trunc);
    if (!file) return false;
    file << state.tomlBuf.data();
    state.tomlDirty = false;
    state.configSaved = true;
    state.configError.clear();
    return true;
}

// Build & Run (v0.1.5, medida 1): localiza a arvore de codigo do PS2Recomp a
// partir da pasta do executavel (o runtime mora em ps2xRuntime/ na raiz dela) e
// copia os arquivos gerados para onde o ps2EntryRunner os espera — fluxo que o
// proprio upstream documenta no .gitignore: .cpp em src/runner/, cabecalhos em
// include/. Nenhuma compilacao aqui ainda; erro vira texto explicado na tela.
std::string FindRuntimeSourceRoot(const std::string& startPath) {
    namespace fs = std::filesystem;
    std::error_code ec;
    fs::path dir(startPath);
    if (fs::is_regular_file(dir, ec)) dir = dir.parent_path();
    for (int level = 0; level < 8 && !dir.empty(); ++level) {
        const fs::path runtimeDir = dir / "ps2xRuntime";
        if (fs::exists(runtimeDir / "CMakeLists.txt", ec) &&
            (fs::exists(runtimeDir / "src" / "main.cpp", ec) ||
             fs::exists(runtimeDir / "src" / "runner" / "main.cpp", ec))) {
            return dir.string();
        }
        const fs::path parent = dir.parent_path();
        if (parent == dir) break;
        dir = parent;
    }
    return "";
}

void StartPrepareRun(HubUiState& state) {
    if (state.busy.exchange(true)) return;
    state.prepStatus.store(static_cast<int>(AnalysisStatus::Running));
    state.runPrepared.store(false);
    state.buildStatus.store(static_cast<int>(AnalysisStatus::Idle));
    state.runBuilt.store(false);
    state.runPrepareErrorKey = "";
    state.runPrepareErrorDetail.clear();
    const std::string outputSnap = state.outputBuffer;
    const std::string exeDirSnap = state.exeDir;
    const std::string configSnap = state.configPath;
    state.worker = std::async(std::launch::async, [&state, outputSnap, exeDirSnap, configSnap]() {
        auto failWith = [&](const char* key, const std::string& detail) {
            {
                std::lock_guard<std::mutex> lock(state.mutex);
                state.logs.push_back(std::string("[Hub] Build&Run prep falhou: ") + detail);
                state.logVersion.fetch_add(1);
            }
            state.runPrepareErrorKey = key;
            state.runPrepareErrorDetail = detail;
            state.prepStatus.store(static_cast<int>(AnalysisStatus::Failed));
        };
        try {
            namespace fs = std::filesystem;
            std::error_code ec;
            const std::string startPath = !exeDirSnap.empty()
                                              ? exeDirSnap
                                              : fs::path(configSnap).parent_path().string();
            const std::string root = FindRuntimeSourceRoot(startPath);
            if (root.empty()) {
                failWith("prepare_no_root", startPath);
                state.busy.store(false);
                return;
            }
            fs::path genDir(outputSnap);
            if (genDir.is_relative()) {
                genDir = fs::path(startPath) / genDir;
            }
            genDir = genDir.lexically_normal();
            const fs::path registerSrc = genDir / "register_functions.cpp";
            const fs::path funcHeaderSrc = genDir / "ps2_recompiled_functions.h";
            if (!fs::exists(registerSrc, ec) || !fs::exists(funcHeaderSrc, ec)) {
                failWith("prepare_no_gen", genDir.string());
                state.busy.store(false);
                return;
            }
            std::vector<fs::path> cppFiles;
            for (const auto& entry : fs::directory_iterator(genDir, ec)) {
                if (entry.is_regular_file(ec) && entry.path().extension() == ".cpp") {
                    cppFiles.push_back(entry.path());
                }
            }
            std::vector<fs::path> headerFiles;
            for (const char* name : {"ps2_recompiled_functions.h", "ps2_recompiled_stubs.h"}) {
                const fs::path candidate = genDir / name;
                if (fs::exists(candidate, ec)) headerFiles.push_back(candidate);
            }
            const fs::path destRunner = fs::path(root) / "ps2xRuntime" / "src" / "runner";
            const fs::path destInclude = fs::path(root) / "ps2xRuntime" / "include";
            fs::create_directories(destRunner, ec);
            fs::create_directories(destInclude, ec);
            if (ec) {
                failWith("prepare_failed", ec.message());
                state.busy.store(false);
                return;
            }
            // Limpa gerados anteriores (modo combinado ou por funcao) p/ nao misturar
            // builds; main.cpp do runner, se existir, e preservado.
            for (const auto& entry : fs::directory_iterator(destRunner, ec)) {
                if (!entry.is_regular_file(ec) || entry.path().extension() != ".cpp") continue;
                const std::string name = entry.path().filename().string();
                if (name == "main.cpp") continue;
                if (name == "ps2_recompiled_functions.cpp" || name == "register_functions.cpp" ||
                    name.find("_0x") != std::string::npos) {
                    fs::remove(entry.path(), ec);
                }
            }
            std::size_t copiedCpp = 0;
            for (const fs::path& src : cppFiles) {
                fs::copy_file(src, destRunner / src.filename(),
                              fs::copy_options::overwrite_existing, ec);
                if (ec) {
                    failWith("prepare_failed", src.string() + ": " + ec.message());
                    state.busy.store(false);
                    return;
                }
                ++copiedCpp;
            }
            std::size_t copiedHeaders = 0;
            for (const fs::path& src : headerFiles) {
                fs::copy_file(src, destInclude / src.filename(),
                              fs::copy_options::overwrite_existing, ec);
                if (ec) {
                    failWith("prepare_failed", src.string() + ": " + ec.message());
                    state.busy.store(false);
                    return;
                }
                ++copiedHeaders;
            }
            {
                std::lock_guard<std::mutex> lock(state.mutex);
                char buf[512];
                std::snprintf(buf, sizeof(buf),
                              "[Hub] Build&Run prep: %zu .cpp + %zu cabecalhos -> %s",
                              copiedCpp, copiedHeaders,
                              (fs::path(root) / "ps2xRuntime").string().c_str());
                state.logs.push_back(buf);
                state.logVersion.fetch_add(1);
            }
            state.runPrepCppCount.store(copiedCpp);
            state.runPrepHeaderCount.store(copiedHeaders);
            state.runSourceRoot = root;
            state.runPrepared.store(true);
            state.prepStatus.store(static_cast<int>(AnalysisStatus::Done));
        } catch (const std::exception& e) {
            failWith("prepare_failed", e.what());
        } catch (...) {
            failWith("prepare_failed", "unknown error");
        }
        state.busy.store(false);
    });
}

#if defined(_WIN32)
// Roda um comando capturando stdout+stderr linha a linha para o painel de logs.
// Retorna o codigo de saida, -1 = pipe falhou, -2 = nao conseguiu iniciar.
int RunProcessCapture(const std::string& commandLine, const std::string& workDir,
                      HubUiState& state) {
    SECURITY_ATTRIBUTES sa{};
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;
    HANDLE readPipe = nullptr;
    HANDLE writePipe = nullptr;
    if (!CreatePipe(&readPipe, &writePipe, &sa, 0)) return -1;
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdOutput = writePipe;
    si.hStdError = writePipe;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    PROCESS_INFORMATION pi{};
    std::wstring cmdWide = Utf8ToWideText(commandLine);
    const std::wstring dirWide = Utf8ToWideText(workDir);
    const BOOL created = CreateProcessW(nullptr, cmdWide.data(), nullptr, nullptr, TRUE,
                                        CREATE_NO_WINDOW, nullptr,
                                        dirWide.empty() ? nullptr : dirWide.c_str(), &si, &pi);
    const DWORD spawnError = created ? ERROR_SUCCESS : GetLastError();
    CloseHandle(writePipe);
    if (!created) {
        CloseHandle(readPipe);
        char buf[128];
        std::snprintf(buf, sizeof(buf), "CreateProcess erro %lu", spawnError);
        {
            std::lock_guard<std::mutex> lock(state.mutex);
            state.logs.push_back(std::string("[build] ") + buf);
            state.logVersion.fetch_add(1);
        }
        return -2;
    }
    auto pushLine = [&state](const std::string& rawLine) {
        std::string line = rawLine;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.find("Configuring done") != std::string::npos) {
            if (state.buildProgress.load() < 0.30f) state.buildProgress.store(0.30f);
        }
        if (line.find("-- Build files have been written") != std::string::npos) {
            if (state.buildProgress.load() < 0.35f) state.buildProgress.store(0.35f);
        }
        if (line.find("ps2EntryRunner.vcxproj ->") != std::string::npos) {
            state.buildProgress.store(0.95f);
        }
        {
            std::lock_guard<std::mutex> lock(state.mutex);
            state.logs.push_back("[build] " + line);
            state.logVersion.fetch_add(1);
        }
    };
    std::string leftover;
    char chunk[4096];
    DWORD readCount = 0;
    while (ReadFile(readPipe, chunk, sizeof(chunk), &readCount, nullptr) && readCount > 0) {
        leftover.append(chunk, static_cast<std::size_t>(readCount));
        std::size_t pos = 0;
        std::size_t newline = 0;
        while ((newline = leftover.find('\n', pos)) != std::string::npos) {
            pushLine(leftover.substr(pos, newline - pos));
            pos = newline + 1;
        }
        leftover.erase(0, pos);
    }
    if (!leftover.empty()) pushLine(leftover);
    CloseHandle(readPipe);
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD exitCode = 0;
    GetExitCodeProcess(pi.hProcess, &exitCode);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return static_cast<int>(exitCode);
}

void StartBuildRun(HubUiState& state) {
    if (!state.runPrepared.load()) return;
    if (state.busy.exchange(true)) return;
    state.buildStatus.store(static_cast<int>(AnalysisStatus::Running));
    state.buildProgress.store(0.02f);
    state.runBuilt.store(false);
    state.runBuildErrorKey = "";
    state.runBuildErrorDetail.clear();
    std::string root = state.runSourceRoot;
    if (root.empty()) root = FindRuntimeSourceRoot(state.exeDir);
    state.worker = std::async(std::launch::async, [&state, root]() {
        auto failWith = [&](const char* key, const std::string& detail) {
            state.runBuildErrorKey = key;
            state.runBuildErrorDetail = detail;
            state.buildStatus.store(static_cast<int>(AnalysisStatus::Failed));
        };
        try {
            namespace fs = std::filesystem;
            std::error_code ec;
            const fs::path rootPath(root);
            const fs::path buildDir = rootPath / "build_run";
            const std::string cmake = FindCMakeExe();
            auto joinArgs = [&cmake](std::initializer_list<std::string> args) {
                std::string command = QuoteCommandArg(cmake);
                for (const std::string& arg : args) {
                    command += " " + QuoteCommandArg(arg);
                }
                return command;
            };
            {
                std::lock_guard<std::mutex> lock(state.mutex);
                state.logs.push_back("[Hub] Build&Run: configurando com CMake em " +
                                     buildDir.string() + " ...");
                state.logVersion.fetch_add(1);
            }
            std::string elfioArg;
            const fs::path elfioSrc =
                rootPath / "build_base" / "_deps-src" / "elfio";
            if (fs::exists(elfioSrc, ec)) {
                elfioArg = "-DFETCHCONTENT_SOURCE_DIR_ELFIO=" + elfioSrc.string();
            }
            const std::string configureCmd =
                elfioArg.empty()
                    ? joinArgs({"-S", rootPath.string(), "-B", buildDir.string(), "-G",
                                "Visual Studio 17 2022", "-A", "x64",
                                "-DCMAKE_POLICY_VERSION_MINIMUM=3.5",
                                "-DCMAKE_POLICY_DEFAULT_CMP0091=NEW",
                                "-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded",
                                "-DLIBDWARF_CRT=MT", "-DPS2X_BUILD_STUDIO=OFF",
                                "-DPS2X_BUILD_RUNTIME=ON", "-DPS2X_BUILD_TEST=OFF",
                                "-DPS2X_BUILD_HUB=OFF"})
                    : joinArgs({"-S", rootPath.string(), "-B", buildDir.string(), "-G",
                                "Visual Studio 17 2022", "-A", "x64",
                                "-DCMAKE_POLICY_VERSION_MINIMUM=3.5",
                                "-DCMAKE_POLICY_DEFAULT_CMP0091=NEW",
                                "-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded",
                                "-DLIBDWARF_CRT=MT", "-DPS2X_BUILD_STUDIO=OFF",
                                "-DPS2X_BUILD_RUNTIME=ON", "-DPS2X_BUILD_TEST=OFF",
                                "-DPS2X_BUILD_HUB=OFF", elfioArg});
            int code = RunProcessCapture(configureCmd, root, state);
            if (code == -2) {
                failWith("build_spawn_failed", cmake);
                state.busy.store(false);
                return;
            }
            if (code != 0) {
                failWith("build_configure_failed", "CMake exit " + std::to_string(code));
                state.busy.store(false);
                return;
            }
            if (state.buildProgress.load() < 0.35f) state.buildProgress.store(0.35f);
            {
                std::lock_guard<std::mutex> lock(state.mutex);
                state.logs.push_back(
                    "[Hub] Build&Run: compilando ps2EntryRunner (1 job, pode demorar)...");
                state.logVersion.fetch_add(1);
            }
            const std::string buildCmd =
                joinArgs({"--build", buildDir.string(), "--config", "Release",
                              "--target", "ps2EntryRunner", "--parallel", "1"});
            code = RunProcessCapture(buildCmd, root, state);
            if (code == -2) {
                failWith("build_spawn_failed", cmake);
                state.busy.store(false);
                return;
            }
            if (code != 0) {
                failWith("build_build_failed", "CMake exit " + std::to_string(code));
                state.busy.store(false);
                return;
            }
            const fs::path exePath =
                buildDir / "ps2xRuntime" / "Release" / "ps2EntryRunner.exe";
            if (!fs::exists(exePath, ec)) {
                failWith("build_no_exe", exePath.string());
                state.busy.store(false);
                return;
            }
            state.runBuiltExe = exePath.string();
            state.runBuilt.store(true);
            state.buildProgress.store(0.98f);
            state.buildStatus.store(static_cast<int>(AnalysisStatus::Done));
        } catch (const std::exception& e) {
            failWith("build_build_failed", e.what());
        } catch (...) {
            failWith("build_build_failed", "unknown error");
        }
        state.busy.store(false);
    });
}
#endif

void StartRecompilation(HubUiState& state) {
    if (state.busy.exchange(true)) return;
    state.recompStatus.store(static_cast<int>(AnalysisStatus::Running));
    state.recompFileCount.store(0);
    {
        std::lock_guard<std::mutex> lock(state.mutex);
        state.recompLogScan = state.logs.size();
    }
    state.recompProgress.store(0.0f);
    state.prepStatus.store(static_cast<int>(AnalysisStatus::Idle));
    state.runPrepared.store(false);
    state.buildStatus.store(static_cast<int>(AnalysisStatus::Idle));
    state.runBuilt.store(false);
    const std::string configPath = state.configPath;
    const std::string outputPath = state.outputBuffer;
    state.worker = std::async(std::launch::async, [&state, configPath, outputPath]() {
        try {
            ps2recomp::PS2Recompiler recompiler(configPath);
            bool ok = false;
            if (recompiler.initialize() && recompiler.recompile()) {
                recompiler.generateOutput();
                ok = true;
            }
            if (ok) {
                std::size_t count = 0;
                std::error_code ec;
                for (const auto& entry :
                     std::filesystem::recursive_directory_iterator(outputPath, ec)) {
                    if (entry.is_regular_file(ec) && entry.path().extension() == ".cpp") {
                        ++count;
                    }
                }
                state.recompFileCount.store(count);
                state.recompStatus.store(static_cast<int>(AnalysisStatus::Done));
            } else {
                state.recompStatus.store(static_cast<int>(AnalysisStatus::Failed));
            }
        } catch (const std::exception& e) {
            {
                std::lock_guard<std::mutex> lock(state.mutex);
                state.logs.push_back(std::string("[Hub] exceção na recompilação: ") + e.what());
                state.logVersion.fetch_add(1);
            }
            state.recompStatus.store(static_cast<int>(AnalysisStatus::Failed));
        } catch (...) {
            state.recompStatus.store(static_cast<int>(AnalysisStatus::Failed));
        }
        state.busy.store(false);
    });
}
#endif

#if defined(PS2X_HUB_HAS_TESTS)
// Diagnostics (F4b): registra as 13 suítes (o Studio registra só 2) e roda na thread.
// MiniTest usa um mapa estático por nome de suíte: registrar de novo sobrescreve a mesma
// chave, então rodar várias vezes é seguro.
void StartDiagnostics(HubUiState& state) {
    if (state.busy.exchange(true)) return;
    state.diagStatus.store(static_cast<int>(AnalysisStatus::Running));
    state.worker = std::async(std::launch::async, [&state]() {
        int failed = -1;
        std::size_t logStart = 0;
        {
            std::lock_guard<std::mutex> lock(state.mutex);
            logStart = state.logs.size();
            state.diagFailures.clear();
        }
        try {
            register_code_generator_tests();
            register_r5900_decoder_tests();
            register_elf_analyzer_tests();
            register_pad_input_tests();
            register_ps2_runtime_io_tests();
            register_ps2_runtime_kernel_tests();
            register_ps2_runtime_interrupt_tests();
            register_ps2_memory_tests();
            register_ps2_gs_tests();
            register_ps2_sif_rpc_tests();
            register_ps2_sif_dma_tests();
            register_ps2_recompiler_tests();
            register_ps2_runtime_expansion_tests();
            failed = MiniTest::Run();
        } catch (const std::exception& e) {
            std::lock_guard<std::mutex> lock(state.mutex);
            state.logs.push_back(std::string("[Hub] exceção no diagnóstico: ") + e.what());
            state.logVersion.fetch_add(1);
        } catch (...) {
        }
        // Captura os nomes dos testes que falharam nesta rodada (linhas [Run]/[Failed]
            // do MiniTest, já sem ANSI) para exibir no painel de configurações.
            std::lock_guard<std::mutex> lock(state.mutex);
            std::string currentTest;
            for (std::size_t i = logStart; i < state.logs.size(); ++i) {
                const std::string& line = state.logs[i];
                const std::size_t runPos = line.find("[Run]:");
                if (runPos != std::string::npos) {
                    currentTest = line.substr(runPos + 6);
                    const std::size_t failedPos = currentTest.find("[Failed]");
                    const std::size_t passedPos = currentTest.find("[Passed]");
                    const std::size_t cut = failedPos != std::string::npos
                                                ? failedPos
                                                : (passedPos != std::string::npos ? passedPos
                                                                                : std::string::npos);
                    if (cut != std::string::npos) currentTest = currentTest.substr(0, cut);
                    while (!currentTest.empty() &&
                           (currentTest.back() == ' ' || currentTest.back() == '\t')) {
                        currentTest.pop_back();
                    }
                }
                if (line.find("[Failed]") != std::string::npos && !currentTest.empty()) {
                    std::string entry = currentTest;
                    if (i + 1 < state.logs.size()) {
                        const std::string& reason = state.logs[i + 1];
                        const std::size_t dash = reason.find('-');
                        if (dash != std::string::npos && dash < 12) {
                            entry += " — " + reason.substr(dash + 1);
                        }
                    }
                    state.diagFailures.push_back(entry);
                }
            }
        state.diagFailed.store(failed);
        state.diagStatus.store(failed < 0 ? static_cast<int>(AnalysisStatus::Failed)
                                          : static_cast<int>(AnalysisStatus::Done));
        state.busy.store(false);
    });
}
#endif

#if defined(PS2X_HUB_LINKED_LIBS)
// Aplica a lista de CSVs ao analisador atual (chamado na thread da UI a partir das
// Configurações ou do Passo 2, como o Studio já fazia; nunca durante um job em thread).
bool ApplyCsvToAnalyzer(HubUiState& state) {
    std::shared_ptr<ps2recomp::ElfAnalyzer> analyzer;
    std::vector<std::string> paths;
    {
        std::lock_guard<std::mutex> lock(state.mutex);
        analyzer = state.analyzer;
        paths = state.csvPaths;
    }
    if (!analyzer || paths.empty()) return false;
    const bool ok = ApplyCsvPathsToAnalyzer(analyzer, paths);
    state.csvApplied = ok;
    state.csvImportFailed = !ok;
    return ok;
}
#endif

bool ValidateElf(const std::string& path, ElfInfo& info) {
    info = ElfInfo{};
    info.path = path;
    info.attempted = true;

    const std::size_t slash = path.find_last_of("/\\");
    info.fileName = (slash == std::string::npos) ? path : path.substr(slash + 1);

    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file) return false;
    const std::streamoff size = file.tellg();
    info.size = size > 0 ? static_cast<std::uint64_t>(size) : 0;
    file.seekg(0);
    unsigned char magic[4] = {0, 0, 0, 0};
    file.read(reinterpret_cast<char*>(magic), 4);
    info.magic = static_cast<std::uint32_t>(magic[0]) |
                 (static_cast<std::uint32_t>(magic[1]) << 8) |
                 (static_cast<std::uint32_t>(magic[2]) << 16) |
                 (static_cast<std::uint32_t>(magic[3]) << 24);
    info.valid = magic[0] == 0x7f && magic[1] == 'E' && magic[2] == 'L' && magic[3] == 'F';
    if (info.valid) {
        file.clear();
        file.seekg(0);
        info.data.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
    }
    return info.valid;
}

// Barra de progresso da analise: o ElfAnalyzer nao expoe callback, mas imprime
// no log o inicio de cada fase interna. A UI acompanha as linhas novas do log e
// sobe a fracao conforme cada fase aparece — somente para frente, sem inventar
// andamento dentro de uma fase longa. Teto de 98% enquanto Running (o restante e
// a publicacao do resultado, quando o status vira Done).
void UpdateAnalysisProgress(HubUiState& state) {
    static const struct {
        const char* marker;
        float frac;
    } kPhases[] = {
        {"Analyzing ELF file:", 0.02f},
        {"Extracted ", 0.08f},
        {"Analyzing data usage patterns...", 0.15f},
        {"Identifying potential patches...", 0.30f},
        {"Analyzing control flow of functions...", 0.42f},
        {"Detecting jump tables...", 0.62f},
        {"Analyzing performance-critical paths...", 0.70f},
        {"Identifying recursive functions...", 0.76f},
        {"Analyzing register usage patterns...", 0.82f},
        {"Analyzing function signatures...", 0.89f},
        {"Optimizing patches...", 0.94f},
        {"Analysis completed", 0.98f},
    };
    std::vector<std::string> fresh;
    {
        std::lock_guard<std::mutex> lock(state.mutex);
        if (state.analysisLogScan > state.logs.size()) state.analysisLogScan = state.logs.size();
        for (std::size_t i = state.analysisLogScan; i < state.logs.size(); ++i) {
            fresh.push_back(state.logs[i]);
        }
        state.analysisLogScan = state.logs.size();
    }
    float frac = state.analysisProgress.load();
    for (const std::string& line : fresh) {
        for (const auto& phase : kPhases) {
            if (line.find(phase.marker) != std::string::npos && phase.frac > frac) {
                frac = phase.frac;
            }
        }
    }
    state.analysisProgress.store(frac);
}

// Barra de progresso da recompilacao: SOMENTE fases, pelos marcadores que o
// proprio PS2Recompiler imprime no log (decisao do usuario: contar funcoes uma
// a uma seria fragil — a duracao varia muito por funcao e a janela de log de
// 10 mil linhas gira em jogos grandes, perdendo contagens no meio do caminho).
void UpdateRecompProgress(HubUiState& state) {
    std::vector<std::string> fresh;
    {
        std::lock_guard<std::mutex> lock(state.mutex);
        if (state.recompLogScan > state.logs.size()) state.recompLogScan = state.logs.size();
        for (std::size_t i = state.recompLogScan; i < state.logs.size(); ++i) {
            fresh.push_back(state.logs[i]);
        }
        state.recompLogScan = state.logs.size();
    }
    float frac = state.recompProgress.load();
    auto raiseTo = [&](float value) {
        if (value > frac) frac = value;
    };
    for (const std::string& line : fresh) {
        if (line.find("Parsing toml file:") != std::string::npos) raiseTo(0.02f);
        if (line.find("Extracted ") != std::string::npos) raiseTo(0.05f);
        if (line.find("Recompiling ") != std::string::npos) raiseTo(0.10f);
        if (line.find("Recompilation completed successfully.") != std::string::npos) {
            raiseTo(0.70f);
        }
        if (line.find("Generated function header file:") != std::string::npos) {
            raiseTo(0.75f);
        }
        if (line.find("Wrote ") != std::string::npos) raiseTo(0.88f);
        if (line.find("Generated function registration file:") != std::string::npos) {
            raiseTo(0.93f);
        }
        if (line.find("Generated generating header file:") != std::string::npos) {
            raiseTo(0.97f);
        }
    }
    state.recompProgress.store(frac);
}

