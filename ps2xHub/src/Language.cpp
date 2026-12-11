// PS2Recomp Hub — sistema de idiomas (pt-BR padrão/en)
// Copyright (C) 2026 RazielSpectro887. Licença GPL-3.0. Baseado no PS2Recomp (ran-j).
#include "Language.hpp"

#include <cstdio>
#include <cstdlib>
#include <fstream>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace ps2xhub {

LanguageManager& Lang() {
    static LanguageManager instance;
    return instance;
}

void LanguageManager::Init(const std::string& settingsPath) {
    m_settingsPath = settingsPath;

    // Tabela de strings: toda string visível do Hub passa por aqui.
    // Formato: chave -> { pt-BR, en }
    m_table = {
        {"menu_file", {"Arquivo", "File"}},
        {"menu_open_elf", {"Abrir ELF...", "Open ELF..."}},
        {"menu_save_config", {"Salvar configuração", "Save configuration"}},
        {"menu_exit", {"Sair", "Exit"}},
        {"menu_help", {"Ajuda", "Help"}},
        {"menu_about", {"Sobre o PS2Recomp Hub", "About PS2Recomp Hub"}},
        {"menu_language", {"Idioma", "Language"}},
        {"lang_ptbr", {"Português (Brasil)", "Portuguese (Brazil)"}},
        {"lang_en", {"English", "English"}},
        {"lang_ptpt", {"Português (Portugal)", "Portuguese (Portugal)"}},
        {"lang_es", {"Español", "Spanish"}},
        {"lang_zh", {"Chinês Simplificado (简体中文)", "Simplified Chinese (简体中文)"}},
        {"lang_ja", {"Japonês (日本語)", "Japanese (日本語)"}},
        {"m0_title", {"M0 — fundação", "M0 — foundation"}},
        {"m0_bullet1",
         {"Base PS2Recomp v0.4 pinada e compilando (4/5 alvos; testes 263/263).",
          "Pinned PS2Recomp v0.4 base compiling (4/5 targets; tests 263/263)."}},
        {"m0_bullet2",
         {"Interface nova: nenhuma função existente será removida.",
          "New interface: no existing function will be removed."}},
        {"m0_bullet3",
         {"Próximo passo: núcleo (abrir ELF, analisar, Explorer, logs).",
          "Next step: core (open ELF, analyze, Explorer, logs)."}},
        {"platform_line",
         {"plataforma: SDL2 + OpenGL3 + ImGui (docking pinado) | fps: %.1f",
          "platform: SDL2 + OpenGL3 + ImGui (pinned docking) | fps: %.1f"}},
        {"linked_libs",
         {"libs ligadas: ps2_recomp_lib + ps2_analyzer_lib | clamp=%s | símbolo=%d",
          "linked libs: ps2_recomp_lib + ps2_analyzer_lib | clamp=%s | symbol=%d"}},
        {"about_text",
         {"PS2Recomp Hub — a central desktop do PS2Recomp: todas as funções em uma janela.\n"
          "Tira a venda e mostra o caminho: onde estou, qual o próximo passo, o que aconteceu.",
          "PS2Recomp Hub — the desktop hub for PS2Recomp: every function, one window.\n"
          "It removes the blindfold and shows the path: where am I, what is next, what happened."}},
        {"mode_simple", {"Simples", "Simple"}},
        {"mode_advanced", {"Avançado", "Advanced"}},
        {"mode_simple_tip",
         {"Simples: só o caminho essencial, ideal para começar.",
          "Simple: only the essential path, ideal to start."}},
        {"mode_advanced_tip",
         {"Avançado: todos os controles, para entender mais e ajustar cada detalhe.",
          "Advanced: every control, to understand more and tune every detail."}},
        {"step_pick_game", {"1. Seu jogo", "1. Your game"}},
        {"step_analyze", {"2. Análise", "2. Analysis"}},
        {"step_functions", {"3. Funções", "3. Functions"}},
        {"step3_purpose_hint",
         {"Aqui você vê os detalhes de cada função e ajusta a estratégia dela (padrão, stub, "
          "pular ou forçar). A recompilação acontece no passo 5, para o projeto inteiro, "
          "conforme o config salvo no passo 4.",
          "Here you can view each function's details and adjust its strategy (default, stub, "
          "skip or force). Recompilation happens in step 5, for the whole project, using "
          "the config saved in step 4."}},
        {"step_adjust", {"4. Ajustes", "4. Settings"}},
        {"step_recompile", {"5. Recompilar", "5. Recompile"}},
        {"pick_hint",
         {"Escolha o arquivo principal do jogo (o ELF, geralmente SLUS_*.77). "
          "Você também pode arrastar o arquivo para esta janela.",
          "Choose the game's main file (the ELF, usually SLUS_*.77). "
          "You can also drag the file onto this window."}},
        {"pick_button", {"Escolher o arquivo do jogo (.elf)", "Choose the game file (.elf)"}},
        {"pick_none", {"Nenhum arquivo escolhido ainda.", "No file chosen yet."}},
        {"pick_valid", {"Arquivo ELF válido.", "Valid ELF file."}},
        {"pick_invalid", {"Este arquivo não é um ELF válido.", "This is not a valid ELF file."}},
        {"pick_size", {"Tamanho:", "Size:"}},
        {"pick_magic", {"Assinatura ELF:", "ELF signature:"}},
        {"continue_btn", {"Continuar para a análise", "Continue to analysis"}},
        {"continue_tip",
         {"Escolha um arquivo ELF válido para continuar.",
          "Choose a valid ELF file to continue."}},
        {"coming_soon",
         {"Esta etapa chega na próxima medida: %s.", "This step arrives in the next stage: %s"}},
        {"status_pick",
         {"Próximo passo: escolher o arquivo do jogo.", "Next step: choose the game file."}},
        {"status_ready", {"Jogo pronto para a análise.", "Game ready for analysis."}},
        {"locked_tip",
         {"Conclua o passo atual para liberar esta etapa.",
          "Finish the current step to unlock this stage."}},
        {"analyze_hint",
         {"Vamos ler o jogo e descobrir quantas funções ele tem. "
          "Isso roda em segundo plano; o resumo aparece aqui ao terminar.",
          "We will read the game and find out how many functions it has. "
          "This runs in the background; the summary appears here when done."}},
        {"analyze_btn", {"Analisar o jogo", "Analyze the game"}},
        {"analyze_running", {"Analisando...", "Analyzing..."}},
        {"analysis_done",
         {"Análise concluída: %zu funções encontradas.", "Analysis complete: %zu functions found."}},
        {"analysis_failed",
         {"A análise falhou. Veja o log para o motivo.", "Analysis failed. See the log for the reason."}},
        {"status_analyzing", {"Analisando o jogo...", "Analyzing the game..."}},
        {"status_analysis_done", {"Análise concluída.", "Analysis complete."}},
        {"about_credit",
         {"Criado por RazielSpectro887 · PS2Recomp Hub", "Created by RazielSpectro887 · PS2Recomp Hub"}},
        {"continue_functions", {"Ver as funções", "View the functions"}},
        {"functions_showing", {"%zu de %zu funções", "%zu of %zu functions"}},
        {"analysis_first",
         {"Analise o jogo primeiro no passo 2.", "Analyze the game first in step 2."}},
        {"search_functions", {"Buscar funções...", "Search functions..."}},
        {"strategy_label", {"Estratégia:", "Strategy:"}},
        {"strategy_default", {"Recompilar (padrão)", "Recompile (default)"}},
        {"strategy_stub", {"Usar substituto (stub)", "Use replacement (stub)"}},
        {"strategy_skip", {"Pular (skip)", "Skip"}},
        {"strategy_force", {"Forçar recompilar", "Force recompile"}},
        {"meta_address", {"Endereço:", "Address:"}},
        {"meta_size", {"Tamanho:", "Size:"}},
        {"meta_instructions", {"Instruções:", "Instructions:"}},
        {"tab_instructions", {"Instruções", "Instructions"}},
        {"advanced_calls",
         {"Chamadores: %zu · Chamadas: %zu", "Callers: %zu · Callees: %zu"}},
        {"adv_callers_title", {"Funções que chamam esta:", "Functions that call this:"}},
        {"adv_callees_title", {"Funções chamadas por esta:", "Functions called by this:"}},
        {"adv_none", {"(nenhuma)", "(none)"}},
        {"adv_flag_counts",
         {"Instruções — chamadas %zu · saltos/desvios %zu · MMI %zu · VU %zu · MMIO %zu · delay slot %zu",
          "Instructions — calls %zu · jumps/branches %zu · MMI %zu · VU %zu · MMIO %zu · delay slots %zu"}},
        {"adv_elf_title",
         {"Visão avançada do ELF (seções, símbolos, relocações)",
          "Advanced ELF view (sections, symbols, relocations)"}},
        {"adv_elf_entry", {"Entry point:", "Entry point:"}},
        {"adv_sections_title", {"Seções (%zu):", "Sections (%zu):"}},
        {"adv_symbols_title", {"Símbolos (%zu):", "Symbols (%zu):"}},
        {"adv_relocs_title", {"Relocações (%zu):", "Relocations (%zu):"}},
        {"adv_reloc_line",
         {"0x%08x · tipo %u · %s · %+d", "0x%08x · type %u · %s · %+d"}},
        {"col_function", {"Função", "Function"}},
        {"col_address", {"Endereço", "Address"}},
        {"col_size", {"Tamanho", "Size"}},
        {"adjust_hint",
         {"Revise onde o código será gerado e salve. As estratégias do passo 3 são aplicadas aqui.",
          "Review where the code will be generated and save. Step 3 strategies are applied here."}},
        {"output_folder", {"Pasta de saída:", "Output folder:"}},
        {"choose_folder", {"Escolher pasta", "Choose folder"}},
        {"ghidra_optional", {"Mapa do Ghidra (CSV, opcional):", "Ghidra map (CSV, optional):"}},
        {"choose_csv", {"Escolher CSV", "Choose CSV"}},
        {"single_file",
         {"Gerar um único arquivo de código", "Generate a single code file"}},
        {"advanced_patches_title", {"Correções avançadas:", "Advanced patches:"}},
        {"patch_syscalls_label",
         {"Corrigir chamadas de sistema (syscalls)", "Patch system calls (syscalls)"}},
        {"patch_cop0_label", {"Corrigir instruções COP0", "Patch COP0 instructions"}},
        {"patch_cache_label", {"Corrigir instruções CACHE", "Patch CACHE instructions"}},
        {"config_saved", {"Configuração salva em:", "Configuration saved to:"}},
        {"config_failed", {"Falha ao salvar a configuração.", "Failed to save the configuration."}},
        {"adjust_applied",
         {"%zu estratégias serão aplicadas.", "%zu strategies will be applied."}},
        {"recompile_hint",
         {"Agora o jogo vira código C++ nativo, função por função. "
          "Pode levar alguns minutos em jogos grandes.",
          "Now the game becomes native C++ code, function by function. "
          "It may take a few minutes on large games."}},
        {"recompile_now", {"Recompilar agora", "Recompile now"}},
        {"recompile_running", {"Recompilando...", "Recompiling..."}},
        {"recompile_done",
         {"Recompilação concluída: %zu arquivos gerados.", "Recompilation complete: %zu files generated."}},
        {"recompile_failed",
         {"A recompilação falhou. Veja o log para o motivo.",
          "Recompilation failed. See the log for the reason."}},
        {"save_first",
         {"Salve a configuração no passo 4 antes de recompilar.",
          "Save the configuration in step 4 before recompiling."}},
        {"open_output", {"Abrir pasta de saída", "Open output folder"}},
        {"prepare_run_btn", {"Preparar jogo para compilar", "Prepare game to build"}},
        {"prepare_running", {"Preparando arquivos...", "Preparing files..."}},
        {"prepare_done",
         {"Arquivos do jogo preparados: %zu .cpp + %zu cabeçalhos em %s",
          "Game files prepared: %zu .cpp + %zu headers in %s"}},
        {"prepare_no_root",
         {"Não encontrei a árvore de código do PS2Recomp (ps2xRuntime) a partir do "
          "executável. O Build & Run precisa dela — veja o log.",
          "Could not find the PS2Recomp source tree (ps2xRuntime) from the executable. "
          "Build & Run needs it — see the log."}},
        {"prepare_no_gen",
         {"Arquivos gerados não encontrados em %s. Recompile primeiro, depois prepare.",
          "Generated files not found in %s. Recompile first, then prepare."}},
        {"prepare_failed",
         {"Falha ao preparar os arquivos: %s", "Failed to prepare the files: %s"}},
        {"build_run_btn", {"Compilar o jogo", "Build game"}},
        {"build_running", {"Compilando o jogo...", "Building the game..."}},
        {"build_done", {"Jogo compilado: %s", "Game built: %s"}},
        {"build_configure_failed",
         {"Falha ao configurar com o CMake: %s", "CMake configure failed: %s"}},
        {"build_build_failed", {"Falha ao compilar: %s", "Build failed: %s"}},
        {"build_no_exe",
         {"Compilou, mas o executável não foi encontrado: %s",
          "Built, but executable not found: %s"}},
        {"build_spawn_failed",
         {"Não consegui iniciar o CMake: %s", "Could not start CMake: %s"}},
        {"adv_sum_elf", {"ELF:", "ELF:"}},
        {"adv_sum_functions", {"Funções:", "Functions:"}},
        {"adv_sum_config", {"Config:", "Config:"}},
        {"adv_sum_saved", {"guardada", "saved"}},
        {"adv_sum_pending", {"pendente", "pending"}},
        {"status_recompiling", {"Recompilando o jogo...", "Recompiling the game..."}},
        {"status_recomp_done", {"Recompilação concluída.", "Recompilation complete."}},
        {"settings_btn", {"Configurações", "Settings"}},
        {"theme_label", {"Tema:", "Theme:"}},
        {"theme_dark", {"Escuro", "Dark"}},
        {"theme_light", {"Claro", "Light"}},
        {"theme_custom", {"Personalizado", "Custom"}},
        {"accent_label", {"Cor do destaque", "Accent color"}},
        {"font_size_label", {"Tamanho da fonte", "Font size"}},
        {"ui_scale_label", {"Escala da interface", "UI scale"}},
        {"start_maximized", {"Abrir maximizado", "Start maximized"}},
        {"win_width_label", {"Largura inicial", "Initial width"}},
        {"win_height_label", {"Altura inicial", "Initial height"}},
        {"settings_close", {"Fechar", "Close"}},
        {"diagnostics_title", {"Diagnóstico do sistema", "System diagnostics"}},
        {"diagnostics_run", {"Rodar diagnóstico", "Run diagnostics"}},
        {"diagnostics_running", {"Rodando...", "Running..."}},
        {"diagnostics_result",
         {"Diagnóstico concluído: %d falhas (detalhes no log dos passos 2/5).",
          "Diagnostics complete: %d failures (details in the step 2/5 log)."}},
        {"diagnostics_unavailable",
         {"Diagnóstico indisponível neste build.", "Diagnostics unavailable in this build."}},
        {"tour_title", {"Modo Avançado", "Advanced mode"}},
        {"tour_intro",
         {"Bem-vindo ao modo Avançado. Nada do modo Simples foi removido — aqui o programa "
          "mostra também os controles detalhados, para você entender e ajustar cada parte:",
          "Welcome to Advanced mode. Nothing from Simple mode was removed — here the program "
          "also shows the detailed controls, so you can understand and tune each part:"}},
        {"tour_bullet_functions",
         {"Passo 3: escolha a estratégia de cada função (recompilar, substituir, pular, forçar).",
          "Step 3: choose each function's strategy (recompile, replace, skip, force)."}},
        {"tour_bullet_adjust",
         {"Passo 4: correções avançadas de instruções e o mapa de hardware (mmio) do config.",
          "Step 4: advanced instruction patches and the config hardware map (mmio)."}},
        {"tour_bullet_diag",
         {"Configurações: diagnóstico completo do sistema, nos dois modos.",
          "Settings: full system diagnostics, available in both modes."}},
        {"tour_bullet_help",
         {"Ajuda → Glossário: explicação curta de cada termo, quando quiser.",
          "Help → Glossary: a short explanation of each term, whenever you want."}},
        {"tour_got_it", {"Entendi", "Got it"}},
        {"glossary_menu", {"Glossário", "Glossary"}},
        {"strategy_tip",
         {"Substituir usa a implementação pronta do runtime; Pular não recompila esta função; "
          "Forçar recompila mesmo se a análise sugeriu pular.",
          "Replace uses the runtime's ready implementation; Skip does not recompile this "
          "function; Force recompiles even if analysis suggested skipping."}},
        {"patches_tip",
         {"Ajustes de instrução do config: mudam como syscalls, COP0 e CACHE são tratados "
          "na recompilação.",
          "Config instruction patches: they change how syscalls, COP0 and CACHE are handled "
          "during recompilation."}},
        {"diag_tip",
         {"Roda as 13 suítes de teste do PS2Recomp (263 testes) e mostra as falhas aqui.",
          "Runs PS2Recomp's 13 test suites (263 tests) and shows failures here."}},
        {"glossary_elf",
         {"ELF: o arquivo principal do jogo (ex.: SLUS_212.77), de onde tudo é recompilado.",
          "ELF: the game's main file (e.g. SLUS_212.77), from which everything is recompiled."}},
        {"glossary_stub",
         {"Stub (substituir): em vez de recompilar a função, o jogo chama a implementação "
          "pronta equivalente do runtime.",
          "Stub (replace): instead of recompiling the function, the game calls the runtime's "
          "ready equivalent implementation."}},
        {"glossary_skip",
         {"Skip (pular): a função não é recompilada; serve para isolar trechos durante o "
          "desenvolvimento.",
          "Skip: the function is not recompiled; useful to isolate parts while developing."}},
        {"glossary_patch",
         {"Patch: troca de uma instrução específica, por endereço, no config.",
          "Patch: replacement of one specific instruction, by address, in the config."}},
        {"glossary_mmio",
         {"MMIO: acesso a registradores de hardware mapeados em memória, detectado pelo analisador.",
          "MMIO: access to memory-mapped hardware registers, detected by the analyzer."}},
        {"glossary_jump",
         {"Jump table: tabela de destinos de saltos indiretos que o analisador detectou no jogo.",
          "Jump table: table of indirect jump targets detected by the analyzer in the game."}},
        {"glossary_csv",
         {"CSV do Ghidra: mapa de funções exportado do Ghidra que melhora os nomes na recompilação.",
          "Ghidra CSV: function map exported from Ghidra that improves names during recompilation."}},
        {"glossary_diag",
         {"Diagnóstico: suítes de teste que verificam analisador, recompilador e runtime.",
          "Diagnostics: test suites that check the analyzer, recompiler and runtime."}},
        {"adv_config_title", {"Configuração avançada", "Advanced configuration"}},
        {"patches_title", {"Patches de instrução", "Instruction patches"}},
        {"mmio_title", {"Mapa MMIO", "MMIO map"}},
        {"add_row", {"Adicionar", "Add"}},
        {"reload_disk", {"Recarregar do disco", "Reload from disk"}},
        {"save_tables", {"Salvar tabelas", "Save tables"}},
        {"toml_title", {"Editor TOML (cru)", "TOML editor (raw)"}},
        {"save_raw", {"Salvar texto", "Save text"}},
        {"copy_all", {"Copiar tudo", "Copy all"}},
        {"clear_logs", {"Limpar", "Clear"}},
        {"jump_table_line",
         {"0x%08x · registrador base %u · %zu entradas", "0x%08x · base register %u · %zu entries"}},
        {"save_log", {"Salvar log", "Save log"}},
        {"log_saved", {"Log salvo em:", "Log saved to:"}},
        {"jump_entry_line", {"índice %zu -> 0x%08x", "index %zu -> 0x%08x"}},
        {"toml_not_saved",
         {"Salve a configuração primeiro (botão acima) para editar o arquivo.",
          "Save the configuration first (button above) to edit the file."}},
        {"toml_unsaved", {"Alterações não salvas", "Unsaved changes"}},
        {"toml_valid", {"TOML válido.", "Valid TOML."}},
        {"toml_invalid", {"Erro de sintaxe no TOML: %s", "TOML syntax error: %s"}},
        {"toml_save_blocked",
         {"Corrija o erro de sintaxe para salvar.", "Fix the syntax error to save."}},
        {"col_value", {"Valor", "Value"}},
        {"col_instruction", {"Instrução", "Instruction"}},
        {"jump_tables_info",
         {"Jump tables detectadas: %zu", "Detected jump tables: %zu"}},
        {"jump_add_table", {"Adicionar tabela de salto", "Add jump table"}},
        {"jump_add_entry", {"Adicionar entrada", "Add entry"}},
        {"col_index", {"Índice", "Index"}},
        {"col_target", {"Destino", "Target"}},
        {"tab_details", {"Detalhes", "Details"}},
        {"tab_hex", {"Hex", "Hex"}},
        {"tab_code", {"Código gerado", "Generated code"}},
        {"preview_not_yet",
         {"Recompile no passo 5 para ver o código gerado desta função.",
          "Recompile in step 5 to see this function's generated code."}},
        {"preview_not_found",
         {"Arquivo gerado não encontrado para esta função.",
          "Generated file not found for this function."}},
        {"select_function_first",
         {"Selecione uma função na lista acima.", "Select a function in the list above."}},
        {"csv_import_btn", {"Aplicar ao analisador", "Apply to analyzer"}},
        {"csv_imported", {"CSV aplicado às funções.", "CSV applied to the functions."}},
        {"csv_import_failed",
         {"Falha ao aplicar o CSV. Veja o log.", "Failed to apply the CSV. See the log."}},
        {"csv_note",
         {"Ao salvar no passo 4: com 1 arquivo, o config guarda o caminho dele; com 2 ou "
          "mais, guarda o CSV mesclado hub_ghidra_merged.csv ao lado do config.",
          "When saving in step 4: with 1 file, the config keeps its path; with 2 or more, "
          "it keeps the merged CSV hub_ghidra_merged.csv next to the config."}},
        {"csv_none",
         {"Nenhum CSV escolhido (opcional).", "No CSV chosen (optional)."}},
        {"csv_not_found", {"Arquivo não encontrado.", "File not found."}},
        {"csv_add_btn", {"Adicionar à lista", "Add to list"}},
        {"csv_remove_tip", {"Remover da lista", "Remove from list"}},
        {"csv_list_count", {"%zu CSV(s) na lista:", "%zu CSV(s) in the list:"}},
        {"csv_priority_note",
         {"Aplicados na ordem da lista — em endereços repetidos, o último arquivo vence.",
          "Applied in list order — for repeated addresses, the last file wins."}},
    };

    PopulateEuropeanPortuguese();
    PopulateSpanish();
    PopulateChinese();
    PopulateJapanese();

    m_current = Language::PtBR;
    m_mode = UiMode::Simple;
    m_advancedTourSeen = false;
    m_theme = ThemeMode::Dark;
    m_fontSize = 18.0f;
    m_fontFile = "Font_1.ttf";
    m_uiScale = 1.0f;
    m_startMaximized = true;
    m_windowWidth = 1280;
    m_windowHeight = 800;
    m_accent = {0.20f, 0.50f, 0.85f, 1.0f};
    bool foundLanguage = false;
    if (m_settingsPath.empty()) {
        m_current = DetectOsLanguage();
        return;
    }

    std::ifstream file(m_settingsPath);
    if (!file) {
        m_current = DetectOsLanguage();
        return;
    }
    std::string line;
    while (std::getline(file, line)) {
        const auto startsWith = [&line](const char* prefix) {
            const std::string p = prefix;
            return line.rfind(p, 0) == 0 ? static_cast<int>(p.size()) : -1;
        };
        int n = 0;
        try {
            if ((n = startsWith("language=")) >= 0) {
                m_current = LanguageOfCode(line.substr(static_cast<std::size_t>(n)));
                foundLanguage = true;
            } else if ((n = startsWith("mode=")) >= 0) {
                m_mode = (line.substr(static_cast<std::size_t>(n)) == "advanced") ? UiMode::Advanced
                                                                                    : UiMode::Simple;
            } else if ((n = startsWith("advancedTour=")) >= 0) {
                m_advancedTourSeen = line.substr(static_cast<std::size_t>(n)) == "1";
            } else if ((n = startsWith("theme=")) >= 0) {
                const std::string v = line.substr(static_cast<std::size_t>(n));
                m_theme = (v == "light") ? ThemeMode::Light
                            : (v == "custom") ? ThemeMode::Custom
                                              : ThemeMode::Dark;
            } else if ((n = startsWith("fontSize=")) >= 0) {
                m_fontSize = std::stof(line.substr(static_cast<std::size_t>(n)));
            } else if ((n = startsWith("font=")) >= 0) {
                const std::string v = line.substr(static_cast<std::size_t>(n));
                if (v == "Font_1.ttf" || v == "Font_2.ttf") m_fontFile = v;
            } else if ((n = startsWith("uiScale=")) >= 0) {
                m_uiScale = std::stof(line.substr(static_cast<std::size_t>(n)));
            } else if ((n = startsWith("maximized=")) >= 0) {
                m_startMaximized = line.substr(static_cast<std::size_t>(n)) != "0";
            } else if ((n = startsWith("window=")) >= 0) {
                const std::string v = line.substr(static_cast<std::size_t>(n));
                const std::size_t x = v.find('x');
                if (x != std::string::npos) {
                    m_windowWidth = std::stoi(v.substr(0, x));
                    m_windowHeight = std::stoi(v.substr(x + 1));
                }
            } else if ((n = startsWith("accent=")) >= 0) {
                const std::string v = line.substr(static_cast<std::size_t>(n));
                float r = 0, g = 0, b = 0, a = 1;
                if (std::sscanf(v.c_str(), "%f,%f,%f,%f", &r, &g, &b, &a) == 4) {
                    m_accent = {r, g, b, a};
                }
            }
        } catch (...) {
            // Linha inválida no ini: mantém o padrão atual e segue.
        }
    }
    if (!foundLanguage) {
        m_current = DetectOsLanguage();
    }
}

Language LanguageManager::DetectOsLanguage() {
#if defined(_WIN32)
    const LANGID langId = GetUserDefaultUILanguage();
    const WORD primary = PRIMARYLANGID(langId);
    const WORD sub = SUBLANGID(langId);
    switch (primary) {
        case 0x09:  // inglês
            return Language::En;
        case 0x0A:  // espanhol
            return Language::Es;
        case 0x11:  // japonês
            return Language::JaJP;
        case 0x04:  // chinês (simplificado ou tradicional -> simplificado por enquanto)
            return Language::ZhCN;
        case 0x16:  // português: distingue Brasil (0x0816) de Portugal (0x0416)
            return sub == 0x0416 ? Language::PtPT : Language::PtBR;
        case 0x12:  // coreano: ainda sem tabela -> inglês como fallback global
            return Language::En;
        default:
            return Language::En;
    }
#else
    const char* env = std::getenv("LANGUAGE");
    if (!env || !*env) env = std::getenv("LC_ALL");
    if (!env || !*env) env = std::getenv("LANG");
    if (env) {
        const std::string value = env;
        if (value.rfind("pt_PT", 0) == 0) return Language::PtPT;
        if (value.rfind("pt", 0) == 0) return Language::PtBR;
        if (value.rfind("es", 0) == 0) return Language::Es;
        if (value.rfind("ja", 0) == 0) return Language::JaJP;
        if (value.rfind("zh", 0) == 0) return Language::ZhCN;
        if (value.rfind("en", 0) == 0) return Language::En;
    }
    return Language::PtBR;
#endif
}

const char* LanguageManager::Lookup(const char* key, Language language) const {
    const auto overlay = [&](const std::map<std::string, std::string>& map) -> const char* {
        const auto it = map.find(key);
        return (it != map.end() && !it->second.empty()) ? it->second.c_str() : nullptr;
    };
    switch (language) {
        case Language::PtPT:
            if (const char* text = overlay(m_ptPT)) return text;
            break;
        case Language::Es:
            if (const char* text = overlay(m_es)) return text;
            break;
        case Language::ZhCN:
            if (const char* text = overlay(m_zhCN)) return text;
            break;
        case Language::JaJP:
            if (const char* text = overlay(m_ja)) return text;
            break;
        case Language::En: {
            const auto it = m_table.find(key);
            if (it != m_table.end() && it->second[1] && it->second[1][0] != '\0') {
                return it->second[1];
            }
            break;
        }
        case Language::PtBR:
            break;
    }
    const auto it = m_table.find(key);
    if (it == m_table.end()) return nullptr;
    const char* text = it->second[0];
    return (text && text[0] != '\0') ? text : nullptr;
}

const char* LanguageManager::CodeOf(Language language) {
    switch (language) {
        case Language::PtPT:
            return "pt-PT";
        case Language::En:
            return "en";
        case Language::Es:
            return "es";
        case Language::ZhCN:
            return "zh-CN";
        case Language::JaJP:
            return "ja";
        case Language::PtBR:
        default:
            return "pt-BR";
    }
}

Language LanguageManager::LanguageOfCode(const std::string& code) {
    if (code == "pt-PT") return Language::PtPT;
    if (code == "en") return Language::En;
    if (code == "es") return Language::Es;
    if (code == "zh-CN") return Language::ZhCN;
    if (code == "ja" || code == "ja-JP") return Language::JaJP;
    return Language::PtBR;
}

const char* LanguageManager::Tr(const char* key) const {
    if (const char* text = Lookup(key, m_current)) return text;
    if (const char* text = Lookup(key, Language::PtBR)) return text;
    return key;  // último recurso: a própria chave (nunca tela em branco)
}

void LanguageManager::Set(Language language) {
    m_current = language;
    Save();
}

void LanguageManager::SetMode(UiMode mode) {
    m_mode = mode;
    Save();
}

void LanguageManager::MarkAdvancedTourSeen() {
    m_advancedTourSeen = true;
    Save();
}

void LanguageManager::SetTheme(ThemeMode theme) {
    m_theme = theme;
    Save();
}

void LanguageManager::SetFontSize(float size) {
    m_fontSize = size;
    Save();
}

void LanguageManager::SetFontFile(const std::string& fileName) {
    m_fontFile = (fileName == "Font_2.ttf") ? "Font_2.ttf" : "Font_1.ttf";
    Save();
}

void LanguageManager::SetUiScale(float scale) {
    m_uiScale = scale;
    Save();
}

void LanguageManager::SetStartMaximized(bool value) {
    m_startMaximized = value;
    Save();
}

void LanguageManager::SetWindowSize(int width, int height) {
    m_windowWidth = width;
    m_windowHeight = height;
    Save();
}

void LanguageManager::SaveAccent() {
    Save();
}

void LanguageManager::Save() const {
    if (m_settingsPath.empty()) return;
    std::ofstream file(m_settingsPath);
    if (!file) return;
    file << "language=" << CodeOf(m_current) << "\n";
    file << "mode=" << (m_mode == UiMode::Advanced ? "advanced" : "simple") << "\n";
    file << "advancedTour=" << (m_advancedTourSeen ? 1 : 0) << "\n";
    file << "theme="
         << (m_theme == ThemeMode::Light ? "light" : (m_theme == ThemeMode::Custom ? "custom" : "dark"))
         << "\n";
    file << "fontSize=" << m_fontSize << "\n";
    file << "font=" << m_fontFile << "\n";
    file << "uiScale=" << m_uiScale << "\n";
    file << "maximized=" << (m_startMaximized ? 1 : 0) << "\n";
    file << "window=" << m_windowWidth << "x" << m_windowHeight << "\n";
    file << "accent=" << m_accent[0] << "," << m_accent[1] << "," << m_accent[2] << ","
         << m_accent[3] << "\n";
}

}  // namespace ps2xhub
