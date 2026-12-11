#pragma once
// PS2Recomp Hub — janela principal, sidebar e configuracoes.
#include "HubState.hpp"

void DrawModeToggle(HubUiState& state);
void DrawSidebar(HubUiState& state);
void DrawSettingsWindow(HubUiState& state);
void DrawAdvancedWelcome(HubUiState& state);
void DrawGlossaryWindow(HubUiState& state);
void DrawAdvancedSummary(HubUiState& state);
void DrawMainWindow(HubUiState& state, float fps);

