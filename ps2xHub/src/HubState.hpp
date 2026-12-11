#pragma once
// PS2Recomp Hub — estado compartilhado da interface (tipos).
// Copyright (C) 2026 RazielSpectro887. Licença GPL-3.0. Baseado no PS2Recomp (ran-j).
#include <atomic>
#include <cstdint>
#include <future>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#if defined(PS2X_HUB_LINKED_LIBS)
#include "ps2recomp/elf_analyzer.h"
#endif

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

