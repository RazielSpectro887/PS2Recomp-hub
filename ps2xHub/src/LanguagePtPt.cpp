// PS2Recomp Hub — tabela de idioma (movida verbatim do Language.cpp).
#include "Language.hpp"

namespace ps2xhub {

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

}  // namespace ps2xhub

