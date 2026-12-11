#pragma once
// PS2Recomp Hub — jobs em thread, config/TOML, CSV e Build & Run.
#include "HubState.hpp"
#include <string>

std::string TrimCsvField(const std::string& text);
void AddCsvPath(HubUiState& state, const std::string& rawPath);
void RemoveCsvPathAt(HubUiState& state, std::size_t index);
bool ApplyCsvPathsToAnalyzer(const std::shared_ptr<ps2recomp::ElfAnalyzer>& analyzer, const std::vector<std::string>& paths);
void StartAnalysis(HubUiState& state);
bool BackupConfigFile(const std::string& configPath);
bool WriteMergedGhidraCsv(const std::vector<std::string>& paths, const std::string& destPath, std::size_t& outRows, std::string& error);
std::string ResolveGhidraOutputForConfig(HubUiState& state, bool& ok);
bool HealConfigEncoding(const std::string& path);
bool SaveHubConfig(HubUiState& state);
bool LoadConfigTables(HubUiState& state);
bool SaveConfigTables(HubUiState& state);
void ValidateTomlBuffer(HubUiState& state);
bool LoadTomlEditor(HubUiState& state);
bool SaveTomlRaw(HubUiState& state);
std::string FindRuntimeSourceRoot(const std::string& startPath);
void StartPrepareRun(HubUiState& state);
void StartRecompilation(HubUiState& state);
void StartDiagnostics(HubUiState& state);
bool ApplyCsvToAnalyzer(HubUiState& state);
bool ValidateElf(const std::string& path, ElfInfo& info);
void UpdateAnalysisProgress(HubUiState& state);
void UpdateRecompProgress(HubUiState& state);

#if defined(_WIN32)
int RunProcessCapture(const std::string& commandLine, const std::string& workDir, HubUiState& state);
void StartBuildRun(HubUiState& state);
#endif

