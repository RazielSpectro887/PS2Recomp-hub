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

namespace {

struct ElfInfo {
    std::string path;
    std::string fileName;
    std::uint64_t size = 0;
    std::uint32_t magic = 0;
    bool valid = false;
    bool attempted = false;
    std::vector<std::uint8_t> data;  // conteúdo do arquivo (para exibições simples)
};

enum class AnalysisStatus {
    Idle,
    Running,
    Done,
    Failed,
};

// Captura cout/cerr para o painel de logs (mesmo padrão provado no ps2xStudio).
class LogRedirector : public std::stringbuf {
public:
    LogRedirector(std::vector<std::string>& target, std::mutex& mtx, std::atomic<std::size_t>& ver)
        : m_logs(target), m_mutex(mtx), m_version(ver) {}

    int sync() override {
        std::lock_guard<std::mutex> lock(m_mutex);
        std::string line = str();
        // Remove sequências ANSI (cores do MiniTest) para o log ficar legível.
        std::string cleaned;
        cleaned.reserve(line.size());
        for (std::size_t i = 0; i < line.size(); ++i) {
            if (line[i] == '\x1b') {
                std::size_t j = i + 1;
                if (j < line.size() && line[j] == '[') {
                    ++j;
                    while (j < line.size() && !(line[j] >= '@' && line[j] <= '~')) ++j;
                    i = j;
                }
                continue;
            }
            cleaned.push_back(line[i]);
        }
        line.swap(cleaned);
        if (!line.empty() && line.back() == '\n') line.pop_back();
        if (!line.empty()) {
            m_logs.push_back(line);
            // Proteção de memória: recompilações grandes podem gerar dezenas de milhares
            // de linhas; mantemos só a janela recente.
            if (m_logs.size() > 10000) {
                m_logs.erase(m_logs.begin(), m_logs.begin() + 5000);
            }
            m_version.fetch_add(1);
        }
        str("");
        return 0;
    }

private:
    std::vector<std::string>& m_logs;
    std::mutex& m_mutex;
    std::atomic<std::size_t>& m_version;
};

enum class OverrideStatus {
    Default,
    Stub,
    Skip,
    Force,
};

struct AdvSectionRow {
    std::string name;
    std::uint32_t address = 0;
    std::uint32_t size = 0;
    bool isCode = false, isData = false, isBSS = false, isReadOnly = false;
};
struct AdvSymbolRow {
    std::string name;
    std::uint32_t address = 0;
    std::uint32_t size = 0;
    bool isFunction = false, isImported = false, isExported = false;
};
struct AdvRelocRow {
    std::uint32_t offset = 0;
    std::uint32_t type = 0;
    std::string symbolName;
    std::int32_t addend = 0;
};

struct PatchRow {
    char address[32] = "";
    char value[32] = "";
};

struct MmioRow {
    char instruction[32] = "";
    char mmio[32] = "";
};

struct JumpEntryRow {
    char index[16] = "";
    char target[32] = "";
};

struct JumpTableRow {
    char address[32] = "";
    char baseRegister[16] = "";
    std::vector<JumpEntryRow> entries;
};

struct HubUiState {
    int currentStep = 0;  // 0..4
    bool showAbout = true;
    ElfInfo elf;

    bool showSettings = false;
    bool showGlossary = false;
    bool showAdvancedWelcome = false;
    bool fontRebuildPending = false;

    // Lista de funções (F2b2)
    char search[128] = "";
    int selectedFuncIndex = -1;
    std::map<std::string, OverrideStatus> overrides;
    // Inspector avancado: cache nome-por-endereco (chamadores/chamados), refeita
    // apenas quando a selecao ou a quantidade de funcoes muda.
    int advMapForIndex = -1;
    std::size_t advMapForCount = 0;
    std::unordered_map<std::uint32_t, std::string> advNameByAddr;
    // Visao avancada do ELF (B): linhas copiadas do ElfParser, cacheadas por caminho.
    std::string advElfForPath;
    std::uint32_t advElfEntry = 0;
    std::vector<AdvSectionRow> advSections;
    std::vector<AdvSymbolRow> advSymbols;
    std::vector<AdvRelocRow> advRelocs;

    // Hex + preview (F4e), cacheados por seleção.
    int hexForIndex = -1;
    std::string hexText;
    std::vector<std::string> generatedFiles;
    std::size_t genFilesForCount = static_cast<std::size_t>(-1);
    int previewForIndex = -1;
    bool previewNotFound = false;
    std::vector<char> previewBuf;

    // Ajustes + config (F3a)
    char outputBuffer[1024] = "output";
    // CSVs do Ghidra (v0.1.3): lista ordenada — o último vence em endereços repetidos.
    // O campo de texto/commit é só rascunho de entrada; a lista é o estado compartilhado
    // entre o Passo 2 e as Configurações (funções que se complementam moram no mesmo lugar).
    std::vector<std::string> csvPaths;
    char csvInputBuffer[1024] = "";
    bool csvApplied = false;
    bool csvImportFailed = false;
    bool singleFile = false;
    bool patchSyscalls = false;
    bool patchCop0 = true;
    bool patchCache = true;
    std::string configPath;
    bool configSaved = false;
    std::string configError;

    // Configuração avançada (F4c): tabelas editáveis + editor TOML cru.
    std::vector<PatchRow> patchRows;
    std::vector<MmioRow> mmioRows;
    std::size_t jumpTableCount = 0;
    std::vector<std::string> jumpTableSummaries;
    std::vector<std::string> jumpTableEntries;
    std::vector<JumpTableRow> jumpRows;
    std::string exeDir;
    bool logSaved = false;
    bool tablesLoaded = false;
    std::vector<char> tomlBuf;
    bool tomlLoaded = false;
    bool tomlDirty = false;
    std::string tomlError;  // v0.1.4: vazia = sintaxe válida (validado a cada edição)

    // Recompilação (F3b)
    std::atomic<int> recompStatus{static_cast<int>(AnalysisStatus::Idle)};
    std::atomic<std::size_t> recompFileCount{0};
    std::atomic<float> recompProgress{0.0f};  // 0..0.98 enquanto recompila (fases do log)
    std::size_t recompLogScan = 0;  // UI thread: proxima linha do log a avaliar

    // Build & Run (v0.1.5): preparo copia os gerados p/ a arvore do runtime.
    std::atomic<int> prepStatus{static_cast<int>(AnalysisStatus::Idle)};
    std::atomic<bool> runPrepared{false};
    std::atomic<std::size_t> runPrepCppCount{0};
    std::atomic<std::size_t> runPrepHeaderCount{0};
    std::string runSourceRoot;
    const char* runPrepareErrorKey = "";
    std::string runPrepareErrorDetail;
    // Build & Run M2: compilacao do runner em subprocesso (log vai pro painel).
    std::atomic<int> buildStatus{static_cast<int>(AnalysisStatus::Idle)};
    std::atomic<float> buildProgress{0.0f};
    std::atomic<bool> runBuilt{false};
    std::string runBuiltExe;
    const char* runBuildErrorKey = "";
    std::string runBuildErrorDetail;

    // Diagnostics (F4b)
    std::atomic<int> diagStatus{static_cast<int>(AnalysisStatus::Idle)};
    std::atomic<int> diagFailed{0};
    std::vector<std::string> diagFailures;  // nomes dos testes que falharam (protegido por mutex)

    // Análise (F2b1): job único em thread; UI nunca chama a lib no frame.
    std::atomic<bool> busy{false};
    std::atomic<int> analysisStatus{static_cast<int>(AnalysisStatus::Idle)};
    std::atomic<float> analysisProgress{0.0f};  // 0..0.98 enquanto Running (fases do log)
    std::size_t analysisLogScan = 0;  // UI thread: proxima linha do log a avaliar
    std::mutex mutex;
    std::vector<std::string> logs;
    std::atomic<std::size_t> logVersion{0};
    std::future<void> worker;
#if defined(PS2X_HUB_LINKED_LIBS)
    std::shared_ptr<ps2recomp::ElfAnalyzer> analyzer;
#endif

#if !defined(_WIN32)
    char pathBuffer[1024] = "";
#endif
};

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
// Build & Run M2 (v0.1.5): configura e compila o ps2EntryRunner em subprocesso,
// com a saida inteira no painel de logs. So apresentacao/orquestracao: quem
// compila e o CMake/MSVC do fluxo original, com os mesmos flags do build-dist.
std::wstring Utf8ToWideText(const std::string& text) {
    if (text.empty()) return L"";
    const int len = MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()),
                                        nullptr, 0);
    if (len <= 0) return L"";
    std::wstring wide(static_cast<std::size_t>(len), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), wide.data(), len);
    return wide;
}

bool FileExistsWide(const std::wstring& path) {
    const DWORD attrs = GetFileAttributesW(path.c_str());
    return attrs != INVALID_FILE_ATTRIBUTES && !(attrs & FILE_ATTRIBUTE_DIRECTORY);
}

std::string QuoteCommandArg(const std::string& arg) {
    std::string out = "\"";
    std::size_t backslashes = 0;
    for (const char c : arg) {
        if (c == '\\') {
            ++backslashes;
            continue;
        }
        if (c == '"') {
            out.append(backslashes * 2 + 1, '\\');
            out.push_back(c);
        } else {
            out.append(backslashes, '\\');
            out.push_back(c);
        }
        backslashes = 0;
    }
    out.append(backslashes * 2, '\\');
    out.push_back('"');
    return out;
}

std::string FindCMakeExe() {
    if (const char* envPath = std::getenv("CMAKE_EXE")) {
        if (*envPath != '\0' && FileExistsWide(Utf8ToWideText(envPath))) return envPath;
    }
    static const char* kRoots[] = {
        "C:\\Program Files\\Microsoft Visual Studio\\2022\\BuildTools",
        "C:\\Program Files\\Microsoft Visual Studio\\2022\\Community",
        "C:\\Program Files\\Microsoft Visual Studio\\2022\\Professional",
        "C:\\Program Files\\Microsoft Visual Studio\\2022\\Enterprise",
        "C:\\Program Files (x86)\\Microsoft Visual Studio\\2022\\BuildTools",
        "C:\\Program Files\\CMake\\bin",
    };
    static const char* kSuffix[] = {
        "\\Common7\\IDE\\CommonExtensions\\Microsoft\\CMake\\CMake\\bin\\cmake.exe",
        "\\Common7\\IDE\\CommonExtensions\\Microsoft\\CMake\\CMake\\bin\\cmake.exe",
        "\\Common7\\IDE\\CommonExtensions\\Microsoft\\CMake\\CMake\\bin\\cmake.exe",
        "\\Common7\\IDE\\CommonExtensions\\Microsoft\\CMake\\CMake\\bin\\cmake.exe",
        "\\Common7\\IDE\\CommonExtensions\\Microsoft\\CMake\\CMake\\bin\\cmake.exe",
        "\\cmake.exe",
    };
    for (std::size_t i = 0; i < sizeof(kRoots) / sizeof(kRoots[0]); ++i) {
        const std::string candidate = std::string(kRoots[i]) + kSuffix[i];
        if (FileExistsWide(Utf8ToWideText(candidate))) return candidate;
    }
    return "cmake.exe";  // CreateProcess ainda procura no PATH
}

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

#if defined(_WIN32)
// Caminhos no Hub sao UTF-8 (formato do TOML). Os seletores ANSI devolviam CP1252,
// que o ConfigManager gravava cru no TOML — arquivo invalido p/ pastas com acento.
std::string WideToUtf8(const wchar_t* wide) {
    if (!wide || wide[0] == L'\0') return "";
    const int len = WideCharToMultiByte(CP_UTF8, 0, wide, -1, nullptr, 0, nullptr, nullptr);
    if (len <= 0) return "";
    std::string utf8(static_cast<std::size_t>(len), '\0');
    WideCharToMultiByte(CP_UTF8, 0, wide, -1, utf8.data(), len, nullptr, nullptr);
    utf8.resize(static_cast<std::size_t>(len - 1));
    return utf8;
}

bool PickFileGeneric(const char* filter, std::string& outPath) {
    // Filtro narrow (separado por \0, terminado por \0\0) -> wide, preservando os v's.
    std::size_t filterLen = 0;
    while (true) {
        if (filter[filterLen] == '\0') {
            if (filter[filterLen + 1] == '\0') {
                filterLen += 2;
                break;
            }
        }
        ++filterLen;
    }
    std::vector<wchar_t> wideFilter(filterLen + 1, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, filter, static_cast<int>(filterLen), wideFilter.data(),
                        static_cast<int>(wideFilter.size()));
    wchar_t buffer[MAX_PATH] = L"";
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = GetActiveWindow();
    ofn.lpstrTitle = L"PS2Recomp Hub";
    ofn.lpstrFilter = wideFilter.data();
    ofn.lpstrFile = buffer;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY;
    if (GetOpenFileNameW(&ofn) != FALSE) {
        outPath = WideToUtf8(buffer);
        return !outPath.empty();
    }
    return false;
}

bool PickElfFile(std::string& outPath) {
    return PickFileGeneric(
        "Arquivos ELF (*.elf;*.77)\0*.elf;*.77\0Todos os arquivos (*.*)\0*.*\0", outPath);
}

bool PickFolder(std::string& outPath) {
    BROWSEINFOW bi{};
    bi.hwndOwner = GetActiveWindow();
    bi.lpszTitle = L"PS2Recomp Hub";
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    LPITEMIDLIST pidl = SHBrowseForFolderW(&bi);
    if (!pidl) return false;
    wchar_t buffer[MAX_PATH] = L"";
    const bool ok = SHGetPathFromIDListW(pidl, buffer) != FALSE;
    CoTaskMemFree(pidl);
    if (ok) outPath = WideToUtf8(buffer);
    return ok && !outPath.empty();
}
#endif

const char* kStepKeys[5] = {"step_pick_game", "step_analyze", "step_functions", "step_adjust",
                            "step_recompile"};

void ApplyTheme();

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

void DrawLogs(HubUiState& state, float height = 190.0f);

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

std::string LowerAscii(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return text;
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

}  // namespace

namespace {

void LoadHubFonts(ImGuiIO& io, const std::string& basePath) {
    ImFont* primary = nullptr;
    if (!basePath.empty()) {
        primary = io.Fonts->AddFontFromFileTTF((basePath + ps2xhub::Lang().FontFile()).c_str(),
                                               ps2xhub::Lang().FontSize());
    }
    if (!primary) io.Fonts->AddFontDefault();

    // Mescla fonte CJK do sistema (Microsoft YaHei/SimSun) para os glifos do chinês.
    // Sem isto, o chinês viraria caixas vazias — tradução sem glifo é teatro.
    static const ImWchar kCjkRanges[] = {0x4E00, 0x9FFF, 0x3400, 0x4DBF, 0x3000, 0x30FF,
                                         0xFF00, 0xFFEF, 0xFF65, 0xFF9F, 0};
    const char* candidatesJa[] = {"C:\\Windows\\Fonts\\YuGothR.ttc",
                                  "C:\\Windows\\Fonts\\msyh.ttc", "C:\\Windows\\Fonts\\simsun.ttc"};
    const char* candidatesZh[] = {"C:\\Windows\\Fonts\\msyh.ttc", "C:\\Windows\\Fonts\\simsun.ttc",
                                  "C:\\Windows\\Fonts\\YuGothR.ttc"};
    const bool japanese = ps2xhub::Lang().Current() == ps2xhub::Language::JaJP;
    const char* const* candidates = japanese ? candidatesJa : candidatesZh;
    for (int ci = 0; ci < 3; ++ci) {
        const char* path = candidates[ci];
        std::error_code ec;
        if (!std::filesystem::exists(path, ec)) continue;
        ImFontConfig cfg{};
        cfg.MergeMode = true;
        cfg.PixelSnapH = true;
        if (io.Fonts->AddFontFromFileTTF(path, ps2xhub::Lang().FontSize(), &cfg, kCjkRanges)) {
            break;
        }
    }
}

}  // namespace

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        std::fprintf(stderr, "SDL_Init falhou: %s\n", SDL_GetError());
        return 1;
    }

    std::string basePath;
    if (char* base = SDL_GetBasePath()) {
        basePath = base;
        SDL_free(base);
    }
    ps2xhub::Lang().Init(basePath + "hub_settings.ini");

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

    // Tamanho inicial (das preferências) limitado ao monitor atual.
    int initialW = ps2xhub::Lang().WindowWidth();
    int initialH = ps2xhub::Lang().WindowHeight();
    SDL_DisplayMode displayMode{};
    if (SDL_GetCurrentDisplayMode(0, &displayMode) == 0) {
        if (displayMode.w > 0 && initialW > displayMode.w) initialW = displayMode.w;
        if (displayMode.h > 0 && initialH > displayMode.h) initialH = displayMode.h;
    }

    SDL_WindowFlags windowFlags = static_cast<SDL_WindowFlags>(
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    if (ps2xhub::Lang().StartMaximized()) {
        windowFlags = static_cast<SDL_WindowFlags>(windowFlags | SDL_WINDOW_MAXIMIZED);
    }

    SDL_Window* window = SDL_CreateWindow(
        "PS2Recomp Hub", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        initialW, initialH, windowFlags);
    if (window) {
        // Nunca menor que isto: o layout respira em qualquer monitor.
        SDL_SetWindowMinimumSize(window, 960, 600);
    }
#if defined(_WIN32)
    if (window) {
        // Icone proprio na janela/barra de tarefas (recurso 1 de ps2xHub.rc).
        SDL_SysWMinfo wmInfo{};
        SDL_VERSION(&wmInfo.version);
        if (SDL_GetWindowWMInfo(window, &wmInfo)) {
            HICON hubIcon = static_cast<HICON>(
                LoadImageW(nullptr, MAKEINTRESOURCEW(1), IMAGE_ICON, 0, 0, LR_SHARED));
            if (hubIcon) {
                SendMessageW(wmInfo.info.win.window, WM_SETICON, ICON_SMALL,
                             reinterpret_cast<LPARAM>(hubIcon));
                SendMessageW(wmInfo.info.win.window, WM_SETICON, ICON_BIG,
                             reinterpret_cast<LPARAM>(hubIcon));
            }
        }
    }
#endif
    if (!window) {
        std::fprintf(stderr, "SDL_CreateWindow falhou: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_GLContext glContext = SDL_GL_CreateContext(window);
    if (!glContext) {
        std::fprintf(stderr, "SDL_GL_CreateContext falhou: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    SDL_GL_MakeCurrent(window, glContext);
    SDL_GL_SetSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    io.IniFilename = nullptr;

    LoadHubFonts(io, basePath);
    io.FontGlobalScale = ps2xhub::Lang().UiScale();

    ApplyTheme();

    ImGui_ImplSDL2_InitForOpenGL(window, glContext);
    ImGui_ImplOpenGL3_Init("#version 130");

    HubUiState state;
    state.exeDir = basePath;
    state.showAdvancedWelcome =
        ps2xhub::Lang().IsAdvanced() && !ps2xhub::Lang().AdvancedTourSeen();
    state.configPath = basePath + "config.toml";
    if (!basePath.empty()) {
        std::snprintf(state.outputBuffer, sizeof(state.outputBuffer), "%soutput", basePath.c_str());
    }

    // Captura cout/cerr (logs das libs) para o painel — instalado antes do loop.
    auto redirector = std::make_unique<LogRedirector>(state.logs, state.mutex, state.logVersion);
    std::streambuf* oldCout = std::cout.rdbuf(redirector.get());
    std::streambuf* oldCerr = std::cerr.rdbuf(redirector.get());

    bool done = false;

    while (!done) {
        SDL_Event event;
        while (SDL_PollEvent(&event) != 0) {
            ImGui_ImplSDL2_ProcessEvent(&event);
            if (event.type == SDL_QUIT) done = true;
            if (event.type == SDL_DROPFILE && event.drop.file != nullptr) {
                ValidateElf(event.drop.file, state.elf);
                SDL_free(event.drop.file);
            }
        }

        // Reconstrução de fonte adiada: nunca mexer no atlas dentro do frame.
        if (state.fontRebuildPending) {
            state.fontRebuildPending = false;
            io.Fonts->Clear();
            LoadHubFonts(io, basePath);
            io.Fonts->Build();
        }

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();

        DrawMainWindow(state, io.Framerate);

        ImGui::Render();
        glViewport(0, 0, static_cast<int>(io.DisplaySize.x), static_cast<int>(io.DisplaySize.y));
        glClearColor(0.08f, 0.08f, 0.08f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        SDL_GL_SwapWindow(window);
    }

    if (state.worker.valid()) {
        state.worker.wait();
    }
    std::cout.rdbuf(oldCout);
    std::cerr.rdbuf(oldCerr);
    redirector.reset();

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();
    SDL_GL_DeleteContext(glContext);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
