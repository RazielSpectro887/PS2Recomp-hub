#pragma once
// PS2Recomp Hub — as 5 telas do fluxo.
#include "HubState.hpp"
#include <string>
#include <vector>
#include "imgui.h"

#if defined(PS2X_HUB_LINKED_LIBS)
void LoadAdvancedElfInfo(HubUiState& state);
#endif
void DrawStepPickGame(HubUiState& state);
void DrawGhidraCsvControls(HubUiState& state, const char* inputId, bool showNote);
void DrawStepAnalyze(HubUiState& state);
void DrawLogs(HubUiState& state, float height = 190.0f);
void DrawStepRecompile(HubUiState& state);
ImVec4 OverrideColor(OverrideStatus status);
std::string FormatHexDump(std::uint32_t start, const std::vector<std::uint8_t>& bytes);
void DrawStepFunctions(HubUiState& state);
void DrawStepAdjust(HubUiState& state);
void DrawStepPlaceholder(const HubUiState& state, int step);

