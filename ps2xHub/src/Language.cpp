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

void LanguageManager::PopulateEuropeanPortuguese() {
    // Só as diferenças lexicais pt-PT; o resto cai para o pt-BR da tabela (compreensível dos dois lados).
    m_ptPT = {
        {"menu_save_config", "Guardar configuração"},
        {"settings_btn", "Definições"},
        {"pick_hint",
         "Escolha o ficheiro principal do jogo (o ELF, geralmente SLUS_*.77). "
         "Também pode arrastar o ficheiro para esta janela."},
        {"pick_button", "Escolher o ficheiro do jogo (.elf)"},
        {"pick_none", "Nenhum ficheiro escolhido ainda."},
        {"pick_invalid", "Este ficheiro não é um ELF válido."},
        {"coming_soon", "Esta etapa chega no próximo passo: %s."},
        {"search_functions", "Pesquisar funções..."},
        {"adjust_hint",
         "Veja onde o código vai ser gerado e guarde. As estratégias do passo 3 são aplicadas aqui."},
        {"config_saved", "Configuração guardada em:"},
        {"config_failed", "Falha ao guardar a configuração."},
        {"adjust_applied", "%zu estratégias vão ser aplicadas."},
        {"save_tables", "Guardar tabelas"},
        {"save_raw", "Guardar texto"},
        {"save_log", "Guardar registo"},
        {"log_saved", "Registo guardado em:"},
        {"csv_note",
         "Ao guardar no passo 4: com 1 ficheiro, a configuração guarda o caminho dele; com "
         "2 ou mais, guarda o CSV mesclado hub_ghidra_merged.csv ao lado da configuração."},
        {"csv_priority_note",
         "Aplicados na ordem da lista — em endereços repetidos, o último ficheiro vence."},
        {"toml_valid", "TOML válido."},
        {"toml_invalid", "Erro de sintaxe no TOML: %s"},
        {"toml_save_blocked", "Corrija o erro de sintaxe para guardar."},
        {"adv_callers_title", "Funções que chamam esta:"},
        {"adv_callees_title", "Funções chamadas por esta:"},
        {"adv_none", "(nenhuma)"},
        {"adv_flag_counts",
         "Instruções — chamadas %zu · saltos/desvios %zu · MMI %zu · VU %zu · MMIO %zu · delay slot %zu"},
        {"tab_instructions", "Instruções"},
        {"adv_elf_title", "Vista avançada do ELF (secções, símbolos, relocações)"},
        {"adv_elf_entry", "Ponto de entrada:"},
        {"adv_sections_title", "Secções (%zu):"},
        {"adv_symbols_title", "Símbolos (%zu):"},
        {"adv_relocs_title", "Relocações (%zu):"},
        {"adv_reloc_line", "0x%08x · tipo %u · %s · %+d"},
        {"prepare_run_btn", "Preparar jogo para compilar"},
        {"prepare_running", "A preparar ficheiros..."},
        {"prepare_done", "Ficheiros do jogo preparados: %zu .cpp + %zu cabeçalhos em %s"},
        {"prepare_no_root",
         "Não encontrei a árvore de código do PS2Recomp (ps2xRuntime) a partir do "
         "executável. O Build & Run precisa dela — veja o registo."},
        {"prepare_no_gen", "Ficheiros gerados não encontrados em %s. Recompile primeiro, depois prepare."},
        {"prepare_failed", "Falha ao preparar os ficheiros: %s"},
        {"build_run_btn", "Compilar o jogo"},
        {"build_running", "A compilar o jogo..."},
        {"build_done", "Jogo compilado: %s"},
        {"build_configure_failed", "Falha ao configurar com o CMake: %s"},
        {"build_build_failed", "Falha ao compilar: %s"},
        {"build_no_exe", "Compilou, mas o executável não foi encontrado: %s"},
        {"build_spawn_failed", "Não consegui iniciar o CMake: %s"},
        {"adv_sum_elf", "ELF:"},
        {"adv_sum_functions", "Funções:"},
        {"adv_sum_config", "Config:"},
        {"adv_sum_saved", "guardada"},
        {"adv_sum_pending", "pendente"},
        {"step3_purpose_hint",
         "Aqui você vê os detalhes de cada função e ajusta a estratégia dela (padrão, stub, "
         "excluir ou forçar). A recompilação acontece no passo 5, para o projeto inteiro, "
         "conforme a configuração guardada no passo 4."},
    };
}

void LanguageManager::PopulateSpanish() {
    m_es = {
        {"menu_file", "Archivo"},
        {"menu_open_elf", "Abrir ELF..."},
        {"menu_save_config", "Guardar configuración"},
        {"menu_exit", "Salir"},
        {"menu_help", "Ayuda"},
        {"menu_about", "Acerca de PS2Recomp Hub"},
        {"menu_language", "Idioma"},
        {"lang_ptbr", "Portugués (Brasil)"},
        {"lang_ptpt", "Portugués (Portugal)"},
        {"lang_en", "English"},
        {"lang_es", "Español"},
        {"lang_zh", "Chino Simplificado (简体中文)"},
        {"lang_ja", "Japonés (日本語)"},
        {"m0_title", "M0 — fundamento"},
        {"m0_bullet1", "Base de PS2Recomp v0.4 fijada y compilando (4/5 objetivos; pruebas 263/263)."},
        {"m0_bullet2", "Nueva interfaz: ninguna función existente será eliminada."},
        {"m0_bullet3", "Siguiente paso: núcleo (abrir ELF, analizar, Explorador, registros)."},
        {"platform_line", "plataforma: SDL2 + OpenGL3 + ImGui (docking fijado) | fps: %.1f"},
        {"linked_libs", "libs enlazadas: ps2_recomp_lib + ps2_analyzer_lib | clamp=%s | símbolo=%d"},
        {"about_text",
         "PS2Recomp Hub — el centro de escritorio de PS2Recomp: todas las funciones en una ventana.\n"
         "Quita la venda y muestra el camino: dónde estoy, cuál es el siguiente paso, qué ha pasado."},
        {"mode_simple", "Simple"},
        {"mode_advanced", "Avanzado"},
        {"mode_simple_tip", "Simple: solo el camino esencial, ideal para empezar."},
        {"mode_advanced_tip", "Avanzado: todos los controles, para entender más y ajustar cada detalle."},
        {"step_pick_game", "1. Tu juego"},
        {"step_analyze", "2. Análisis"},
        {"step_functions", "3. Funciones"},
        {"step3_purpose_hint",
         "Aquí ves los detalles de cada función y ajustas su estrategia (predeterminada, stub, "
         "omitir o forzar). La recompilación ocurre en el paso 5, para todo el proyecto, "
         "según la configuración guardada en el paso 4."},
        {"step_adjust", "4. Ajustes"},
        {"step_recompile", "5. Recompilar"},
        {"pick_hint",
         "Elige el archivo principal del juego (el ELF, normalmente SLUS_*.77). "
         "También puedes arrastrar el archivo a esta ventana."},
        {"pick_button", "Elegir el archivo del juego (.elf)"},
        {"pick_none", "Ningún archivo elegido todavía."},
        {"pick_valid", "Archivo ELF válido."},
        {"pick_invalid", "Este archivo no es un ELF válido."},
        {"pick_size", "Tamaño:"},
        {"pick_magic", "Firma ELF:"},
        {"continue_btn", "Continuar al análisis"},
        {"continue_tip", "Elige un archivo ELF válido para continuar."},
        {"coming_soon", "Esta etapa llega en el siguiente paso: %s."},
        {"status_pick", "Siguiente paso: elegir el archivo del juego."},
        {"status_ready", "Juego listo para el análisis."},
        {"locked_tip", "Termina el paso actual para desbloquear esta etapa."},
        {"analyze_hint",
         "Vamos a leer el juego y descubrir cuántas funciones tiene. "
         "Esto se ejecuta en segundo plano; el resumen aparecerá aquí al terminar."},
        {"analyze_btn", "Analizar el juego"},
        {"analyze_running", "Analizando..."},
        {"analysis_done", "Análisis completado: %zu funciones encontradas."},
        {"analysis_failed", "El análisis ha fallado. Consulta el registro para ver el motivo."},
        {"status_analyzing", "Analizando el juego..."},
        {"status_analysis_done", "Análisis completado."},
        {"about_credit", "Creado por RazielSpectro887 · PS2Recomp Hub"},
        {"continue_functions", "Ver las funciones"},
        {"functions_showing", "%zu de %zu funciones"},
        {"analysis_first", "Analiza primero el juego en el paso 2."},
        {"search_functions", "Buscar funciones..."},
        {"strategy_label", "Estrategia:"},
        {"strategy_default", "Recompilar (predeterminado)"},
        {"strategy_stub", "Usar sustituto (stub)"},
        {"strategy_skip", "Omitir (skip)"},
        {"strategy_force", "Forzar recompilación"},
        {"meta_address", "Dirección:"},
        {"meta_size", "Tamaño:"},
        {"meta_instructions", "Instrucciones:"},
        {"tab_instructions", "Instrucciones"},
        {"advanced_calls", "Llamadores: %zu · Llamadas: %zu"},
        {"adv_callers_title", "Funciones que llaman a esta:"},
        {"adv_callees_title", "Funciones llamadas por esta:"},
        {"adv_none", "(ninguna)"},
        {"adv_flag_counts",
         "Instrucciones — llamadas %zu · saltos/desvíos %zu · MMI %zu · VU %zu · MMIO %zu · delay slot %zu"},
        {"adv_elf_title", "Vista avanzada del ELF (secciones, símbolos, reubicaciones)"},
        {"adv_elf_entry", "Punto de entrada:"},
        {"adv_sections_title", "Secciones (%zu):"},
        {"adv_symbols_title", "Símbolos (%zu):"},
        {"adv_relocs_title", "Reubicaciones (%zu):"},
        {"adv_reloc_line", "0x%08x · tipo %u · %s · %+d"},
        {"col_function", "Función"},
        {"col_address", "Dirección"},
        {"col_size", "Tamaño"},
        {"adjust_hint",
         "Revisa dónde se generará el código y guarda. Aquí se aplican las estrategias del paso 3."},
        {"output_folder", "Carpeta de salida:"},
        {"choose_folder", "Elegir carpeta"},
        {"ghidra_optional", "Mapa de Ghidra (CSV, opcional):"},
        {"choose_csv", "Elegir CSV"},
        {"single_file", "Generar un único archivo de código"},
        {"advanced_patches_title", "Correcciones avanzadas:"},
        {"patch_syscalls_label", "Corregir llamadas al sistema (syscalls)"},
        {"patch_cop0_label", "Corregir instrucciones COP0"},
        {"patch_cache_label", "Corregir instrucciones CACHE"},
        {"config_saved", "Configuración guardada en:"},
        {"config_failed", "Error al guardar la configuración."},
        {"adjust_applied", "Se aplicarán %zu estrategias."},
        {"recompile_hint",
         "Ahora el juego se convierte en código C++ nativo, función por función. "
         "Puede tardar unos minutos en juegos grandes."},
        {"recompile_now", "Recompilar ahora"},
        {"recompile_running", "Recompilando..."},
        {"recompile_done", "Recompilación completada: %zu archivos generados."},
        {"recompile_failed", "La recompilación ha fallado. Consulta el registro para ver el motivo."},
        {"save_first", "Guarda la configuración en el paso 4 antes de recompilar."},
        {"open_output", "Abrir carpeta de salida"},
        {"prepare_run_btn", "Preparar el juego para compilar"},
        {"prepare_running", "Preparando archivos..."},
        {"prepare_done", "Archivos del juego preparados: %zu .cpp + %zu encabezados en %s"},
        {"prepare_no_root",
         "No encontré el árbol de código de PS2Recomp (ps2xRuntime) desde el ejecutable. "
         "Build & Run lo necesita: consulta el registro."},
        {"prepare_no_gen",
         "Archivos generados no encontrados en %s. Recompila primero y luego prepara."},
        {"prepare_failed", "Error al preparar los archivos: %s"},
        {"build_run_btn", "Compilar el juego"},
        {"build_running", "Compilando el juego..."},
        {"build_done", "Juego compilado: %s"},
        {"build_configure_failed", "Error al configurar con CMake: %s"},
        {"build_build_failed", "Error al compilar: %s"},
        {"build_no_exe", "Compiló, pero no se encontró el ejecutable: %s"},
        {"build_spawn_failed", "No pude iniciar CMake: %s"},
        {"adv_sum_elf", "ELF:"},
        {"adv_sum_functions", "Funciones:"},
        {"adv_sum_config", "Config.:"},
        {"adv_sum_saved", "guardada"},
        {"adv_sum_pending", "pendiente"},
        {"status_recompiling", "Recompilando el juego..."},
        {"status_recomp_done", "Recompilación completada."},
        {"settings_btn", "Configuración"},
        {"theme_label", "Tema:"},
        {"theme_dark", "Oscuro"},
        {"theme_light", "Claro"},
        {"theme_custom", "Personalizado"},
        {"accent_label", "Color de acento"},
        {"font_size_label", "Tamaño de fuente"},
        {"ui_scale_label", "Escala de la interfaz"},
        {"start_maximized", "Abrir maximizado"},
        {"win_width_label", "Ancho inicial"},
        {"win_height_label", "Altura inicial"},
        {"settings_close", "Cerrar"},
        {"diagnostics_title", "Diagnóstico del sistema"},
        {"diagnostics_run", "Ejecutar diagnóstico"},
        {"diagnostics_running", "Ejecutando..."},
        {"diagnostics_result",
         "Diagnóstico completado: %d fallos (detalles en el registro de los pasos 2/5)."},
        {"diagnostics_unavailable", "Diagnóstico no disponible en esta compilación."},
        {"tour_title", "Modo Avanzado"},
        {"tour_intro",
         "Bienvenido al modo Avanzado. No se ha eliminado nada del modo Simple: aquí el "
         "programa también muestra los controles detallados, para que entiendas y ajustes cada parte:"},
        {"tour_bullet_functions",
         "Paso 3: elige la estrategia de cada función (recompilar, sustituir, omitir, forzar)."},
        {"tour_bullet_adjust",
         "Paso 4: correcciones avanzadas de instrucciones y el mapa de hardware (mmio) de la configuración."},
        {"tour_bullet_diag",
         "Configuración: diagnóstico completo del sistema, en ambos modos."},
        {"tour_bullet_help",
         "Ayuda → Glosario: explicación breve de cada término, cuando quieras."},
        {"tour_got_it", "Entendido"},
        {"glossary_menu", "Glosario"},
        {"strategy_tip",
         "Sustituir usa la implementación lista del runtime; Omitir no recompila esta función; "
         "Forzar recompila aunque el análisis sugirió omitirla."},
        {"patches_tip",
         "Ajustes de instrucciones de la configuración: cambian cómo se tratan las syscalls, "
         "COP0 y CACHE durante la recompilación."},
        {"diag_tip",
         "Ejecuta las 13 suites de pruebas de PS2Recomp (263 pruebas) y muestra los fallos aquí."},
        {"glossary_elf",
         "ELF: el archivo principal del juego (ej.: SLUS_212.77), del que se recompila todo."},
        {"glossary_stub",
         "Stub (sustituir): en lugar de recompilar la función, el juego llama a la "
         "implementación equivalente lista del runtime."},
        {"glossary_skip",
         "Skip (omitir): la función no se recompila; sirve para aislar partes durante el desarrollo."},
        {"glossary_patch",
         "Patch: sustitución de una instrucción concreta, por dirección, en la configuración."},
        {"glossary_mmio",
         "MMIO: acceso a registros de hardware mapeados en memoria, detectado por el analizador."},
        {"glossary_jump",
         "Jump table: tabla de destinos de saltos indirectos que el analizador detectó en el juego."},
        {"glossary_csv",
         "CSV de Ghidra: mapa de funciones exportado desde Ghidra que mejora los nombres durante la recompilación."},
        {"glossary_diag",
         "Diagnóstico: suites de pruebas que verifican el analizador, el recompilador y el runtime."},
        {"adv_config_title", "Configuración avanzada"},
        {"patches_title", "Patches de instrucciones"},
        {"mmio_title", "Mapa MMIO"},
        {"add_row", "Añadir"},
        {"reload_disk", "Recargar desde el disco"},
        {"save_tables", "Guardar tablas"},
        {"toml_title", "Editor TOML (sin formato)"},
        {"save_raw", "Guardar texto"},
        {"copy_all", "Copiar todo"},
        {"clear_logs", "Limpiar"},
        {"jump_table_line", "0x%08x · registro base %u · %zu entradas"},
        {"save_log", "Guardar registro"},
        {"log_saved", "Registro guardado en:"},
        {"jump_entry_line", "índice %zu -> 0x%08x"},
        {"toml_not_saved",
         "Guarda primero la configuración (botón arriba) para editar el archivo."},
        {"toml_unsaved", "Cambios sin guardar"},
        {"toml_valid", "TOML válido."},
        {"toml_invalid", "Error de sintaxis en el TOML: %s"},
        {"toml_save_blocked", "Corrige el error de sintaxis para guardar."},
        {"col_value", "Valor"},
        {"col_instruction", "Instrucción"},
        {"jump_tables_info", "Jump tables detectadas: %zu"},
        {"jump_add_table", "Añadir tabla de saltos"},
        {"jump_add_entry", "Añadir entrada"},
        {"col_index", "Índice"},
        {"col_target", "Destino"},
        {"tab_details", "Detalles"},
        {"tab_hex", "Hex"},
        {"tab_code", "Código generado"},
        {"preview_not_yet",
         "Recompila en el paso 5 para ver el código generado de esta función."},
        {"preview_not_found", "Archivo generado no encontrado para esta función."},
        {"select_function_first", "Selecciona una función en la lista anterior."},
        {"csv_import_btn", "Aplicar al analizador"},
        {"csv_imported", "CSV aplicado a las funciones."},
        {"csv_import_failed", "Error al aplicar el CSV. Consulta el registro."},
        {"csv_note",
         "Al guardar en el paso 4: con 1 archivo, la configuración guarda su ruta; con 2 o "
         "más, guarda el CSV fusionado hub_ghidra_merged.csv junto a la configuración."},
        {"csv_none", "Ningún CSV elegido (opcional)."},
        {"csv_not_found", "Archivo no encontrado."},
        {"csv_add_btn", "Añadir a la lista"},
        {"csv_remove_tip", "Quitar de la lista"},
        {"csv_list_count", "%zu CSV en la lista:"},
        {"csv_priority_note",
         "Se aplican en el orden de la lista: en direcciones repetidas gana el último archivo."},
    };
}

void LanguageManager::PopulateChinese() {
    m_zhCN = {
        {"menu_file", "文件"},
        {"menu_open_elf", "打开 ELF..."},
        {"menu_save_config", "保存配置"},
        {"menu_exit", "退出"},
        {"menu_help", "帮助"},
        {"menu_about", "关于 PS2Recomp Hub"},
        {"menu_language", "语言"},
        {"lang_ptbr", "巴西葡萄牙语"},
        {"lang_ptpt", "葡萄牙语（葡萄牙）"},
        {"lang_en", "英语"},
        {"lang_es", "西班牙语"},
        {"lang_zh", "简体中文"},
        {"lang_ja", "日语（日本語）"},
        {"m0_title", "M0 — 基础"},
        {"m0_bullet1", "已锁定 PS2Recomp v0.4 基础并编译成功（4/5 个目标；测试 263/263）。"},
        {"m0_bullet2", "全新界面：不会移除任何现有功能。"},
        {"m0_bullet3", "下一步：核心功能（打开 ELF、分析、函数列表、日志）。"},
        {"platform_line", "平台：SDL2 + OpenGL3 + ImGui（已锁定的 docking）| fps: %.1f"},
        {"linked_libs", "已链接库：ps2_recomp_lib + ps2_analyzer_lib | clamp=%s | 符号=%d"},
        {"about_text",
         "PS2Recomp Hub — PS2Recomp 的桌面中心：所有功能集中在一个窗口。\n"
         "揭开眼罩，指明道路：我在哪里、下一步是什么、发生了什么。"},
        {"mode_simple", "简单"},
        {"mode_advanced", "高级"},
        {"mode_simple_tip", "简单：只有必要路径，适合初学者。"},
        {"mode_advanced_tip", "高级：全部控制项，适合深入理解并微调每个细节。"},
        {"step_pick_game", "1. 你的游戏"},
        {"step_analyze", "2. 分析"},
        {"step_functions", "3. 函数"},
        {"step3_purpose_hint",
         "这里可以查看每个函数的详细信息并调整其策略（默认、stub、跳过或强制）。"
         "重新编译在第 5 步完成，针对整个项目，使用第 4 步保存的配置。"},
        {"step_adjust", "4. 设置"},
        {"step_recompile", "5. 重新编译"},
        {"pick_hint",
         "请选择游戏的主文件（ELF，通常为 SLUS_*.77）。也可以将文件拖到此窗口。"},
        {"pick_button", "选择游戏文件 (.elf)"},
        {"pick_none", "尚未选择文件。"},
        {"pick_valid", "ELF 文件有效。"},
        {"pick_invalid", "此文件不是有效的 ELF 文件。"},
        {"pick_size", "大小："},
        {"pick_magic", "ELF 签名："},
        {"continue_btn", "继续到分析"},
        {"continue_tip", "请选择有效的 ELF 文件以继续。"},
        {"coming_soon", "此步骤将在下一步加入：%s。"},
        {"status_pick", "下一步：选择游戏文件。"},
        {"status_ready", "游戏已准备好分析。"},
        {"locked_tip", "完成当前步骤后解锁此阶段。"},
        {"analyze_hint",
         "我们将读取游戏并找出它有多少函数。此过程在后台运行；完成后摘要将显示在这里。"},
        {"analyze_btn", "分析游戏"},
        {"analyze_running", "正在分析..."},
        {"analysis_done", "分析完成：找到 %zu 个函数。"},
        {"analysis_failed", "分析失败。请查看日志了解原因。"},
        {"status_analyzing", "正在分析游戏..."},
        {"status_analysis_done", "分析完成。"},
        {"about_credit", "由 RazielSpectro887 创建 · PS2Recomp Hub"},
        {"continue_functions", "查看函数"},
        {"functions_showing", "%zu / %zu 个函数"},
        {"analysis_first", "请先在第 2 步分析游戏。"},
        {"search_functions", "搜索函数..."},
        {"strategy_label", "策略："},
        {"strategy_default", "重新编译（默认）"},
        {"strategy_stub", "使用替代实现 (stub)"},
        {"strategy_skip", "跳过 (skip)"},
        {"strategy_force", "强制重新编译"},
        {"meta_address", "地址："},
        {"meta_size", "大小："},
        {"meta_instructions", "指令："},
        {"tab_instructions", "指令"},
        {"advanced_calls", "调用者：%zu · 被调用：%zu"},
        {"adv_callers_title", "调用此函数的函数："},
        {"adv_callees_title", "此函数调用的函数："},
        {"adv_none", "（无）"},
        {"adv_flag_counts", "指令 — 调用 %zu · 跳转/分支 %zu · MMI %zu · VU %zu · MMIO %zu · 延迟槽 %zu"},
        {"adv_elf_title", "ELF 高级视图（节、符号、重定位）"},
        {"adv_elf_entry", "入口点："},
        {"adv_sections_title", "节 (%zu)："},
        {"adv_symbols_title", "符号 (%zu)："},
        {"adv_relocs_title", "重定位 (%zu)："},
        {"adv_reloc_line", "0x%08x · 类型 %u · %s · %+d"},
        {"col_function", "函数"},
        {"col_address", "地址"},
        {"col_size", "大小"},
        {"adjust_hint", "查看代码的生成位置并保存。第 3 步的策略将在这里应用。"},
        {"output_folder", "输出文件夹："},
        {"choose_folder", "选择文件夹"},
        {"ghidra_optional", "Ghidra 映射 (CSV，可选)："},
        {"choose_csv", "选择 CSV"},
        {"single_file", "生成单个代码文件"},
        {"advanced_patches_title", "高级修补："},
        {"patch_syscalls_label", "修补系统调用 (syscalls)"},
        {"patch_cop0_label", "修补 COP0 指令"},
        {"patch_cache_label", "修补 CACHE 指令"},
        {"config_saved", "配置已保存到："},
        {"config_failed", "保存配置失败。"},
        {"adjust_applied", "将应用 %zu 项策略。"},
        {"recompile_hint",
         "现在游戏将逐函数变成原生 C++ 代码。大型游戏可能需要几分钟。"},
        {"recompile_now", "立即重新编译"},
        {"recompile_running", "正在重新编译..."},
        {"recompile_done", "重新编译完成：生成 %zu 个文件。"},
        {"recompile_failed", "重新编译失败。请查看日志了解原因。"},
        {"save_first", "请在第 4 步先保存配置再重新编译。"},
        {"open_output", "打开输出文件夹"},
        {"prepare_run_btn", "准备游戏以便编译"},
        {"prepare_running", "正在准备文件..."},
        {"prepare_done", "游戏文件已准备：%zu 个 .cpp + %zu 个头文件，位于 %s"},
        {"prepare_no_root", "从可执行文件出发没有找到 PS2Recomp 源码树（ps2xRuntime）。Build & Run 需要它——请查看日志。"},
        {"prepare_no_gen", "在 %s 中未找到生成的文件。请先重新编译，再准备。"},
        {"prepare_failed", "准备文件失败：%s"},
        {"build_run_btn", "编译游戏"},
        {"build_running", "正在编译游戏..."},
        {"build_done", "游戏编译完成：%s"},
        {"build_configure_failed", "CMake 配置失败：%s"},
        {"build_build_failed", "编译失败：%s"},
        {"build_no_exe", "编译完成，但未找到可执行文件：%s"},
        {"build_spawn_failed", "无法启动 CMake：%s"},
        {"adv_sum_elf", "ELF："},
        {"adv_sum_functions", "函数："},
        {"adv_sum_config", "配置："},
        {"adv_sum_saved", "已保存"},
        {"adv_sum_pending", "待处理"},
        {"status_recompiling", "正在重新编译游戏..."},
        {"status_recomp_done", "重新编译完成。"},
        {"settings_btn", "设置"},
        {"theme_label", "主题："},
        {"theme_dark", "深色"},
        {"theme_light", "浅色"},
        {"theme_custom", "自定义"},
        {"accent_label", "强调色"},
        {"font_size_label", "字体大小"},
        {"ui_scale_label", "界面缩放"},
        {"start_maximized", "启动时最大化"},
        {"win_width_label", "初始宽度"},
        {"win_height_label", "初始高度"},
        {"settings_close", "关闭"},
        {"diagnostics_title", "系统诊断"},
        {"diagnostics_run", "运行诊断"},
        {"diagnostics_running", "正在运行..."},
        {"diagnostics_result", "诊断完成：%d 个失败（详情见第 2/5 步日志）。"},
        {"diagnostics_unavailable", "此构建中诊断不可用。"},
        {"tour_title", "高级模式"},
        {"tour_intro",
         "欢迎使用高级模式。简单模式的任何功能都没有被移除——这里还会显示详细控制项，"
         "让您理解并微调每个部分："},
        {"tour_bullet_functions", "第 3 步：为每个函数选择策略（重新编译、替代、跳过、强制）。"},
        {"tour_bullet_adjust", "第 4 步：高级指令修补和配置中的硬件映射 (mmio)。"},
        {"tour_bullet_diag", "设置：两种模式下都可用的完整系统诊断。"},
        {"tour_bullet_help", "帮助 → 词汇表：随时查看每个术语的简短说明。"},
        {"tour_got_it", "知道了"},
        {"glossary_menu", "词汇表"},
        {"strategy_tip",
         "替代使用运行时现成的实现；跳过不重新编译此函数；强制即使分析建议跳过也会重新编译。"},
        {"patches_tip",
         "配置中的指令修补：改变重新编译时 syscalls、COP0 和 CACHE 的处理方式。"},
        {"diag_tip", "运行 PS2Recomp 的 13 个测试套件（263 个测试）并在此显示失败项。"},
        {"glossary_elf", "ELF：游戏的主文件（例如 SLUS_212.77），所有内容都从它重新编译。"},
        {"glossary_stub", "Stub（替代）：不再重新编译该函数，游戏调用运行时现成的等效实现。"},
        {"glossary_skip", "Skip（跳过）：不重新编译该函数；开发时用于隔离代码段。"},
        {"glossary_patch", "Patch（修补）：在配置中按地址替换一条具体指令。"},
        {"glossary_mmio", "MMIO：映射到内存的硬件寄存器访问，由分析器检测。"},
        {"glossary_jump", "Jump table：分析器在游戏中检测到的间接跳转目标表。"},
        {"glossary_csv", "Ghidra CSV：从 Ghidra 导出的函数映射，可改善重新编译时的名称。"},
        {"glossary_diag", "诊断：检查分析器、重新编译器和运行时的测试套件。"},
        {"adv_config_title", "高级配置"},
        {"patches_title", "指令修补"},
        {"mmio_title", "MMIO 映射"},
        {"add_row", "添加"},
        {"reload_disk", "从磁盘重新加载"},
        {"save_tables", "保存表格"},
        {"toml_title", "TOML 编辑器（原始）"},
        {"save_raw", "保存文本"},
        {"copy_all", "复制全部"},
        {"clear_logs", "清除"},
        {"jump_table_line", "0x%08x · 基址寄存器 %u · %zu 个条目"},
        {"save_log", "保存日志"},
        {"log_saved", "日志已保存到："},
        {"jump_entry_line", "索引 %zu -> 0x%08x"},
        {"toml_not_saved", "请先保存配置（上面的按钮）再编辑文件。"},
        {"toml_unsaved", "未保存的更改"},
        {"toml_valid", "TOML 有效。"},
        {"toml_invalid", "TOML 语法错误：%s"},
        {"toml_save_blocked", "请先修复语法错误再保存。"},
        {"col_value", "值"},
        {"col_instruction", "指令"},
        {"jump_tables_info", "检测到的跳转表：%zu"},
        {"jump_add_table", "添加跳转表"},
        {"jump_add_entry", "添加条目"},
        {"col_index", "索引"},
        {"col_target", "目标"},
        {"tab_details", "详情"},
        {"tab_hex", "十六进制"},
        {"tab_code", "生成的代码"},
        {"preview_not_yet", "请在第 5 步重新编译后查看此函数的生成代码。"},
        {"preview_not_found", "未找到此函数的生成文件。"},
        {"select_function_first", "请在上方列表中选择一个函数。"},
        {"csv_import_btn", "应用到分析器"},
        {"csv_imported", "CSV 已应用到函数。"},
        {"csv_import_failed", "应用 CSV 失败。请查看日志。"},
        {"csv_note", "在第 4 步保存时：1 个文件则配置保存其路径；2 个以上则保存合并的 CSV hub_ghidra_merged.csv（位于配置文件旁）。"},
        {"csv_none", "未选择 CSV（可选）。"},
        {"csv_not_found", "未找到文件。"},
        {"csv_add_btn", "添加到列表"},
        {"csv_remove_tip", "从列表中删除"},
        {"csv_list_count", "列表中的 CSV（%zu 个）："},
        {"csv_priority_note", "按列表顺序应用——地址重复时以最后一个文件为准。"},
    };
}

void LanguageManager::PopulateJapanese() {
    m_ja = {
        {"menu_file", "ファイル"},
        {"menu_open_elf", "ELF を開く..."},
        {"menu_save_config", "設定を保存"},
        {"menu_exit", "終了"},
        {"menu_help", "ヘルプ"},
        {"menu_about", "PS2Recomp Hub について"},
        {"menu_language", "言語"},
        {"lang_ptbr", "ブラジルポルトガル語"},
        {"lang_ptpt", "ポルトガル語（ポルトガル）"},
        {"lang_en", "英語"},
        {"lang_es", "スペイン語"},
        {"lang_zh", "簡体字中国語"},
        {"lang_ja", "日本語"},
        {"m0_title", "M0 — 基盤"},
        {"m0_bullet1", "固定された PS2Recomp v0.4 ベースをコンパイル中（4/5 ターゲット；テスト 263/263）。"},
        {"m0_bullet2", "新しいインターフェイス：既存の機能は一切削除されません。"},
        {"m0_bullet3", "次のステップ：コア（ELF を開く、分析、エクスプローラー、ログ）。"},
        {"platform_line", "プラットフォーム：SDL2 + OpenGL3 + ImGui（固定された docking）| fps: %.1f"},
        {"linked_libs", "リンク済みライブラリ：ps2_recomp_lib + ps2_analyzer_lib | clamp=%s | シンボル=%d"},
        {"about_text",
         "PS2Recomp Hub — PS2Recomp のデスクトップハブ：すべての機能を1つのウィンドウに。\n"
         "目隠しを取り、道を示します：私はどこにいるのか、次は何か、何が起こったのか。"},
        {"mode_simple", "シンプル"},
        {"mode_advanced", "アドバンスト"},
        {"mode_simple_tip", "シンプル：必須の手順だけです。始めるのに最適です。"},
        {"mode_advanced_tip", "アドバンスト：すべてのコントロールを備え、詳細を理解して調整できます。"},
        {"step_pick_game", "1. ゲーム"},
        {"step_analyze", "2. 分析"},
        {"step_functions", "3. 関数"},
        {"step3_purpose_hint",
         "ここでは各関数の詳細を見て戦略（標準、スタブ、スキップ、強制）を調整できます。"
         "再コンパイルは手順5でプロジェクト全体に対して行われ、手順4で保存した設定が使われます。"},
        {"step_adjust", "4. 設定"},
        {"step_recompile", "5. 再コンパイル"},
        {"pick_hint",
         "ゲームのメインファイル（ELF、通常は SLUS_*.77）を選択してください。"
         "このウィンドウにファイルをドラッグすることもできます。"},
        {"pick_button", "ゲームファイルを選ぶ (.elf)"},
        {"pick_none", "まだファイルが選択されていません。"},
        {"pick_valid", "有効な ELF ファイルです。"},
        {"pick_invalid", "これは有効な ELF ファイルではありません。"},
        {"pick_size", "サイズ："},
        {"pick_magic", "ELF シグネチャ："},
        {"continue_btn", "分析へ進む"},
        {"continue_tip", "続けるには有効な ELF ファイルを選んでください。"},
        {"coming_soon", "このステップは次の段階で追加されます：%s。"},
        {"status_pick", "次のステップ：ゲームファイルを選んでください。"},
        {"status_ready", "ゲームの分析準備ができました。"},
        {"locked_tip", "現在のステップを完了すると、この段階が解放されます。"},
        {"analyze_hint",
         "ゲームを読み取り、関数が何個あるか調べます。バックグラウンドで実行され、"
         "完了すると概要がここに表示されます。"},
        {"analyze_btn", "ゲームを分析"},
        {"analyze_running", "分析中..."},
        {"analysis_done", "分析完了：%zu 個の関数が見つかりました。"},
        {"analysis_failed", "分析に失敗しました。理由はログを確認してください。"},
        {"status_analyzing", "ゲームを分析中..."},
        {"status_analysis_done", "分析完了。"},
        {"about_credit", "RazielSpectro887 作 · PS2Recomp Hub"},
        {"continue_functions", "関数を見る"},
        {"functions_showing", "%zu / %zu 関数"},
        {"analysis_first", "まず手順2でゲームを分析してください。"},
        {"search_functions", "関数を検索..."},
        {"strategy_label", "戦略："},
        {"strategy_default", "再コンパイル（既定）"},
        {"strategy_stub", "代替実装を使う (stub)"},
        {"strategy_skip", "スキップする (skip)"},
        {"strategy_force", "強制的に再コンパイル"},
        {"meta_address", "アドレス："},
        {"meta_size", "サイズ："},
        {"meta_instructions", "命令："},
        {"tab_instructions", "命令"},
        {"advanced_calls", "呼び出し元：%zu · 呼び出し先：%zu"},
        {"adv_callers_title", "この関数を呼ぶ関数："},
        {"adv_callees_title", "この関数が呼ぶ関数："},
        {"adv_none", "（なし）"},
        {"adv_flag_counts", "命令 — 呼び出し %zu · ジャンプ/分岐 %zu · MMI %zu · VU %zu · MMIO %zu · ディレイスロット %zu"},
        {"adv_elf_title", "ELF の詳細ビュー（セクション、シンボル、再配置）"},
        {"adv_elf_entry", "エントリポイント："},
        {"adv_sections_title", "セクション (%zu)："},
        {"adv_symbols_title", "シンボル (%zu)："},
        {"adv_relocs_title", "再配置 (%zu)："},
        {"adv_reloc_line", "0x%08x · タイプ %u · %s · %+d"},
        {"col_function", "関数"},
        {"col_address", "アドレス"},
        {"col_size", "サイズ"},
        {"adjust_hint", "コードの生成先を確認して保存してください。手順3の戦略はここに適用されます。"},
        {"output_folder", "出力フォルダー："},
        {"choose_folder", "フォルダーを選ぶ"},
        {"ghidra_optional", "Ghidra マップ (CSV、任意)："},
        {"choose_csv", "CSV を選ぶ"},
        {"single_file", "コードを1つのファイルに生成"},
        {"advanced_patches_title", "高度な修正："},
        {"patch_syscalls_label", "システムコール (syscalls) を修正"},
        {"patch_cop0_label", "COP0 命令を修正"},
        {"patch_cache_label", "CACHE 命令を修正"},
        {"config_saved", "設定を保存しました："},
        {"config_failed", "設定の保存に失敗しました。"},
        {"adjust_applied", "%zu 件の戦略が適用されます。"},
        {"recompile_hint",
         "次にゲームが関数ごとにネイティブ C++ コードになります。"
         "大きなゲームでは数分かかることがあります。"},
        {"recompile_now", "今すぐ再コンパイル"},
        {"recompile_running", "再コンパイル中..."},
        {"recompile_done", "再コンパイル完了：%zu ファイルを生成しました。"},
        {"recompile_failed", "再コンパイルに失敗しました。理由はログを確認してください。"},
        {"save_first", "再コンパイルの前に手順4で設定を保存してください。"},
        {"open_output", "出力フォルダーを開く"},
        {"prepare_run_btn", "コンパイル用にゲームを準備"},
        {"prepare_running", "ファイルを準備中..."},
        {"prepare_done", "ゲームファイルを準備しました：%zu 個の .cpp + %zu 個のヘッダー（%s）"},
        {"prepare_no_root", "実行ファイルから PS2Recomp のソースツリー（ps2xRuntime）が見つかりません。Build & Run には必要です。ログを確認してください。"},
        {"prepare_no_gen", "%s に生成ファイルが見つかりません。まず再コンパイルしてから準備してください。"},
        {"prepare_failed", "ファイルの準備に失敗しました：%s"},
        {"build_run_btn", "ゲームをコンパイル"},
        {"build_running", "ゲームをコンパイル中..."},
        {"build_done", "コンパイル完了：%s"},
        {"build_configure_failed", "CMake の設定に失敗しました：%s"},
        {"build_build_failed", "コンパイルに失敗しました：%s"},
        {"build_no_exe", "コンパイルできましたが、実行ファイルが見つかりません：%s"},
        {"build_spawn_failed", "CMake を起動できませんでした：%s"},
        {"adv_sum_elf", "ELF:"},
        {"adv_sum_functions", "関数:"},
        {"adv_sum_config", "設定:"},
        {"adv_sum_saved", "保存済み"},
        {"adv_sum_pending", "未保存"},
        {"status_recompiling", "ゲームを再コンパイル中..."},
        {"status_recomp_done", "再コンパイル完了。"},
        {"settings_btn", "設定"},
        {"theme_label", "テーマ："},
        {"theme_dark", "ダーク"},
        {"theme_light", "ライト"},
        {"theme_custom", "カスタム"},
        {"accent_label", "アクセントカラー"},
        {"font_size_label", "フォントサイズ"},
        {"ui_scale_label", "UI スケール"},
        {"start_maximized", "最大化して開く"},
        {"win_width_label", "初期の幅"},
        {"win_height_label", "初期の高さ"},
        {"settings_close", "閉じる"},
        {"diagnostics_title", "システム診断"},
        {"diagnostics_run", "診断を実行"},
        {"diagnostics_running", "実行中..."},
        {"diagnostics_result", "診断完了：%d 件の失敗（詳細は手順2/5のログ）。"},
        {"diagnostics_unavailable", "このビルドでは診断を利用できません。"},
        {"tour_title", "アドバンスト モード"},
        {"tour_intro",
         "アドバンスト モードへようこそ。シンプル モードの機能は一切削除されていません — "
         "ここでは詳細なコントロールも表示され、各部分を理解して調整できます："},
        {"tour_bullet_functions",
         "手順3：各関数の戦略を選んでください（再コンパイル、代替、スキップ、強制）。"},
        {"tour_bullet_adjust",
         "手順4：高度な命令修正と設定のハードウェア マップ (mmio)。"},
        {"tour_bullet_diag", "設定：両モードで利用できる完全なシステム診断。"},
        {"tour_bullet_help", "ヘルプ → 用語集：必要なときに各用語の短い説明を確認できます。"},
        {"tour_got_it", "了解"},
        {"glossary_menu", "用語集"},
        {"strategy_tip",
         "代替はランタイムの既製実装を使います。スキップはこの関数を再コンパイルしません。"
         "強制は分析でスキップ推奨でも再コンパイルします。"},
        {"patches_tip",
         "設定の命令パッチ：再コンパイル時の syscalls、COP0、CACHE の扱いを変更します。"},
        {"diag_tip", "PS2Recomp の13テストスイート（263テスト）を実行し、失敗をここに表示します。"},
        {"glossary_elf", "ELF：ゲームのメインファイル（例：SLUS_212.77）。すべてここから再コンパイルされます。"},
        {"glossary_stub", "Stub（代替）：関数を再コンパイルせず、ゲームはランタイムの同等実装を呼び出します。"},
        {"glossary_skip", "Skip（スキップ）：関数を再コンパイルしません。開発中の切り分けに役立ちます。"},
        {"glossary_patch", "Patch（パッチ）：設定でアドレスごとに1つの命令を置き換えます。"},
        {"glossary_mmio", "MMIO：メモリマップド ハードウェアレジスタへのアクセス。アナライザが検出します。"},
        {"glossary_jump", "Jump table：アナライザがゲームで検出した間接ジャンプ先の表です。"},
        {"glossary_csv", "Ghidra CSV：Ghidra からエクスポートされた関数マップで、再コンパイル時の名前を改善します。"},
        {"glossary_diag", "診断：アナライザ、リコンパイラ、ランタイムを検証するテストスイートです。"},
        {"adv_config_title", "高度な設定"},
        {"patches_title", "命令パッチ"},
        {"mmio_title", "MMIO マップ"},
        {"add_row", "追加"},
        {"reload_disk", "ディスクから再読み込み"},
        {"save_tables", "テーブルを保存"},
        {"toml_title", "TOML エディター（生）"},
        {"save_raw", "テキストを保存"},
        {"copy_all", "すべてコピー"},
        {"clear_logs", "クリア"},
        {"jump_table_line", "0x%08x · ベースレジスタ %u · %zu エントリ"},
        {"save_log", "ログを保存"},
        {"log_saved", "ログを保存しました："},
        {"jump_entry_line", "インデックス %zu -> 0x%08x"},
        {"toml_not_saved", "まず設定を保存して（上のボタン）ファイルを編集してください。"},
        {"toml_unsaved", "未保存の変更"},
        {"toml_valid", "TOML は有効です。"},
        {"toml_invalid", "TOML の構文エラー：%s"},
        {"toml_save_blocked", "保存するには構文エラーを修正してください。"},
        {"col_value", "値"},
        {"col_instruction", "命令"},
        {"jump_tables_info", "検出されたジャンプテーブル：%zu"},
        {"jump_add_table", "ジャンプテーブルを追加"},
        {"jump_add_entry", "エントリを追加"},
        {"col_index", "インデックス"},
        {"col_target", "宛先"},
        {"tab_details", "詳細"},
        {"tab_hex", "16進数"},
        {"tab_code", "生成コード"},
        {"preview_not_yet", "この関数の生成コードを見るには手順5で再コンパイルしてください。"},
        {"preview_not_found", "この関数の生成ファイルが見つかりません。"},
        {"select_function_first", "上のリストで関数を選んでください。"},
        {"csv_import_btn", "アナライザに適用"},
        {"csv_imported", "CSV を関数に適用しました。"},
        {"csv_import_failed", "CSV の適用に失敗しました。ログを確認してください。"},
        {"csv_note", "手順4で保存するとき：ファイルが1つの場合はそのパス、2つ以上の場合は設定ファイルの横にある結合済み CSV hub_ghidra_merged.csv が保存されます。"},
        {"csv_none", "CSV は選択されていません（任意）。"},
        {"csv_not_found", "ファイルが見つかりません。"},
        {"csv_add_btn", "リストに追加"},
        {"csv_remove_tip", "リストから削除"},
        {"csv_list_count", "リスト内の CSV（%zu 件）："},
        {"csv_priority_note", "リストの順序で適用されます。アドレスが重複する場合は最後のファイルが優先されます。"},
    };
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
