# Mapa de funções do Hub — onde mora cada coisa

Levantado em 11/12/2026 das assinaturas reais de `ps2xHub/src/main.cpp` (3.376 linhas)
e `Language.cpp` (1.360 linhas). A linha é o **início** da definição; o intervalo vai até
a função seguinte. A coluna "Destino" é a divisão do `PLANO_04_ORGANIZACAO.md` —
hoje todas moram em `main.cpp`/`Language.cpp`.

> **Atualização 11/12/2026:** a divisão foi executada (Org-2..Org-7 do PLANO_04):
> "Destino" virou a localização atual em `ps2xHub/src/`. As linhas acima são o retrato
> pré-split (ninguém re-escreve linha de mapa a cada medida — para achar a função,
> buscar o nome no módulo dela).

## `HubState.hpp` (tipos — Org-2)

| Item | Hoje | Linhas |
|---|---|---|
| `ElfInfo` | main.cpp | 72 |
| `AnalysisStatus` (enum) | main.cpp | 82 |
| `LogRedirector` | main.cpp | 90 |
| `OverrideStatus` (enum) | main.cpp | 134 |
| `AdvSectionRow` / `AdvSymbolRow` / `AdvRelocRow` | main.cpp | 141 / 147 / 153 |
| `PatchRow` / `MmioRow` / `JumpEntryRow` / `JumpTableRow` | main.cpp | 160 / 165 / 170 / 175 |
| `HubUiState` | main.cpp | 181–291 |

## `Theme.cpp` (Org-3)

| Função | Hoje | Linha |
|---|---|---|
| `ApplyTheme` | main.cpp | 2645 |

## `Platform.cpp` (Org-4)

| Função | Hoje | Linha |
|---|---|---|
| `WideToUtf8` | main.cpp | 1360 |
| `Utf8ToWideText` | main.cpp | 929 |
| `FileExistsWide` | main.cpp | 939 |
| `QuoteCommandArg` | main.cpp | 944 |
| `FindCMakeExe` | main.cpp | 966 |
| `PickFileGeneric` | main.cpp | 1370 |
| `PickElfFile` | main.cpp | 1401 |
| `PickFolder` | main.cpp | 1406 |
| `LowerAscii` | main.cpp | 2041 |

## `Jobs.cpp` (Org-5) — threads, config, CSV, Build & Run

| Função | Hoje | Linha |
|---|---|---|
| `TrimCsvField` | main.cpp | 293 |
| `AddCsvPath` | main.cpp | 302 |
| `RemoveCsvPathAt` | main.cpp | 312 |
| `ApplyCsvPathsToAnalyzer` | main.cpp | 324 |
| `StartAnalysis` | main.cpp | 336 |
| `BackupConfigFile` | main.cpp | 390 |
| `WriteMergedGhidraCsv` | main.cpp | 438 |
| `ResolveGhidraOutputForConfig` | main.cpp | 483 |
| `HealConfigEncoding` | main.cpp | 515 |
| `SaveHubConfig` | main.cpp | 545 |
| `LoadConfigTables` | main.cpp | 623 |
| `SaveConfigTables` | main.cpp | 676 |
| `ValidateTomlBuffer` | main.cpp | 730 |
| `LoadTomlEditor` | main.cpp | 745 |
| `SaveTomlRaw` | main.cpp | 759 |
| `FindRuntimeSourceRoot` | main.cpp | 783 |
| `StartPrepareRun` | main.cpp | 802 |
| `RunProcessCapture` | main.cpp | 995 |
| `StartBuildRun` | main.cpp | 1069 |
| `StartRecompilation` | main.cpp | 1181 |
| `UpdateAnalysisProgress` | main.cpp | 1744 |
| `UpdateRecompProgress` | main.cpp | 1901 |
| `StartDiagnostics` | main.cpp | 1237 |
| `ApplyCsvToAnalyzer` | main.cpp | 1313 |
| `ValidateElf` | main.cpp | 1329 |

## `Steps.cpp` (Org-6) — as 5 telas

| Função | Hoje | Linha |
|---|---|---|
| `LoadAdvancedElfInfo` | main.cpp | 1518 |
| `DrawStepPickGame` (Passo 1) | main.cpp | 1560 |
| `DrawGhidraCsvControls` (widget Passo 2 + Settings) | main.cpp | 1687 |
| `DrawStepAnalyze` (Passo 2) | main.cpp | 1782 |
| `DrawLogs` (painel Passo 2/5) | main.cpp | 1849 |
| `DrawStepRecompile` (Passo 5 + Preparar + Compilar) | main.cpp | 1936 |
| `OverrideColor` | main.cpp | 2047 |
| `FormatHexDump` | main.cpp | 2061 |
| `DrawStepFunctions` (Passo 3) | main.cpp | 2118 |
| `DrawStepAdjust` (Passo 4) | main.cpp | 2378 |
| `DrawStepPlaceholder` | main.cpp | 2637 |

## `Shell.cpp` (Org-6) — janela, sidebar, configurações

| Função | Hoje | Linha |
|---|---|---|
| `DrawModeToggle` | main.cpp | 1426 |
| `DrawSidebar` | main.cpp | 1452 |
| `DrawSettingsWindow` | main.cpp | 2773 |
| `DrawAdvancedWelcome` | main.cpp | 2938 |
| `DrawGlossaryWindow` | main.cpp | 2962 |
| `DrawAdvancedSummary` (faixa-resumo do Avançado) | main.cpp | 2983 |
| `DrawMainWindow` | main.cpp | 3037 |

## Fica em `main.cpp`

| Função | Hoje | Linha |
|---|---|---|
| `LoadHubFonts` | main.cpp | 3191 |
| `main` (loop SDL/OpenGL) | main.cpp | 3224 |

## `Language.cpp` (Org-7) — núcleo + tabelas por idioma

| Função | Linhas | Destino |
|---|---|---|
| `PopulateEuropeanPortuguese` | 23 | Tabela pt-PT |
| `PopulateSpanish` | 92 | Tabela es |
| `PopulateChinese` | 335 | Tabela zh-CN |
| `PopulateJapanese` | 547 | Tabela ja |
| `Init` (tabela pt-BR/en + leitura de settings) | 765 | Núcleo |
| `DetectOsLanguage` | 1186 | Núcleo |
| `Lookup` / `Tr` | 1224 / 1285 | Núcleo |
| `CodeOf` / `LanguageOfCode` | 1258 / 1276 | Núcleo |
| `Set` / `SetMode` / `SetTheme` / `SetFontSize` / `SetFontFile` / `SetUiScale` / `SetStartMaximized` / `SetWindowSize` / `SaveAccent` / `MarkAdvancedTourSeen` | 1291–1356 | Núcleo |
| `Save` | 1341* | Núcleo |

\* `Save` no fim do arquivo; intervalos são aproximações até a função seguinte.

## Fora do Hub (upstream — não organizar, não tocar)

`ps2xAnalyzer/` (5 fontes), `ps2xRecomp/` (15), `ps2xRuntime/` (108),
`ps2xStudio/` (9), `ps2xTest/` (16): já organizados pelo projeto original.
`docs/` (11), `scripts/` (3) e `assets/` (6) idem.
