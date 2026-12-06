# Inventário de funcionalidades — PS2Recomp 0.4

> **Regra permanente do PS2Recomp Hub:** nada deste inventário pode ser removido, renomeado ou
> desativado. A interface nova (`ps2xHub`) é uma camada adicional. Cada item abaixo tem um
> "onde continua acessível" e um "como verificar". Um marco só é concluído com todos os itens
> verificados.

Base: `PS2Recomp 0.4` (cópia de trabalho em `C:\Users\PDBD232\Documents\opencod\PS2Recomp Hub`;
backup pristine em `C:\Users\PDBD232\Downloads\PS2Recomp-0.4.zip`).
Upstream oficial: https://github.com/ran-j/PS2Recomp — pin `v0.4` (`93e221f`); ver `docs/UPSTREAM.md`.

---

## 1. Alvos de build (CMake)

| Alvo | Tipo | Função | Preservação |
|---|---|---|---|
| `ps2_recomp` | executável | CLI do recompilador (`ps2_recomp <config.toml>`) | continua compilando e com o mesmo contrato |
| `ps2_analyzer` | executável | CLI do analisador (`ps2_analyzer <elf> <toml>`) | continua compilando e com o mesmo contrato |
| `ps2EntryRunner` | executável | Runner do runtime (janela raylib + `argv[1]`/`PS2X_DEFAULT_BOOT_ELF`) | continua compilando e executando |
| `ps2x_tests` | executável | Suíte de testes nativa | continua compilando e verde |
| `ps2xStudio` | executável | GUI atual (ImGui/SDL2/OpenGL) | **não é substituída nem apagada**; continua compilando e abrindo |
| `ps2_recomp_lib` | biblioteca | Núcleo do recompilador | API pública mantida |
| `rabbitizer` | biblioteca | Decodificador MIPS/R5900 vendorizado | mantida |
| `ps2_analyzer_lib` | biblioteca | Núcleo do analisador | API pública mantida |
| `ps2_runtime` | biblioteca | Runtime PS2 (memória, GS, VU, áudio, pad, IO, kernel) | API pública mantida |
| `ps2_host_backend` | interface | Backend de host (raylib no desktop, Vita no VitaSDK) | mantido |
| `ps2_test_lib` | biblioteca | Suporte aos testes (MiniTest) | mantida |
| `imgui_lib` | biblioteca | ImGui + backends SDL2/OpenGL3 | mantida |
| `imgui_colortextedit_lib` | biblioteca | Editor de texto com syntax highlight | mantida |
| `imgui_filedialog_lib` | biblioteca | Diálogos de arquivo | mantida |
| `imgui_memory_editor_lib` | interface | Visualizador de memória | mantida |

Opções de configuração existentes: `PS2X_BUILD_RECOMP`, `PS2X_BUILD_RUNTIME`,
`PS2X_BUILD_ANALYZER`, `PS2X_BUILD_TEST`, `PS2X_BUILD_STUDIO`,
`PS2X_ENABLE_RUNNER_UNITY_BUILD`, `PS2X_RUNNER_UNITY_BUILD_BATCH_SIZE`,
`PS2X_ENABLE_SCCACHE`, `PS2X_DEFAULT_BOOT_ELF` e as opções Vita (`PS2X_VITA_*`).

**Adição planejada (não substitui nada):** `PS2X_BUILD_HUB` e o alvo `ps2xHub`.

---

## 2. Contratos de linha de comando

| Comando | Argumentos | Saída/erro |
|---|---|---|
| `ps2_analyzer` | `<input_elf> <output_toml>` | gera TOML; retorna 1 com uso incorreto ou falha de análise |
| `ps2_recomp` | `<config.toml>` | gera `output/*.cpp`; retorna 1 se inicializar/recompilar falhar |
| `ps2x_tests` | nenhum | roda as 13 suítes; código de saída = nº de falhas |
| `ps2EntryRunner` | `[elf]` opcional | usa `argv[1]`; sem argumento usa `PS2X_DEFAULT_BOOT_ELF`, se definido |
| `ps2xStudio` | `[elf]` opcional | abre a GUI; se receber ELF, inicia análise |

Nenhum argumento, mensagem de uso ou código de saída pode mudar.

---

## 3. APIs das bibliotecas

### `ps2recomp::ElfAnalyzer` (ps2_analyzer_lib)
- `explicit ElfAnalyzer(const std::string& elfPath)`
- `bool analyze()`
- `bool generateToml(const std::string& outputPath)`
- `bool importGhidraMap(const std::string& csvPath)`
- Heurísticas públicas: `isLibrarySymbolNameForHeuristics`, `isReliableSymbolNameForHeuristics`,
  `isSystemSymbolNameForHeuristics`, `shouldAutoSkipNameForHeuristics`,
  `shouldSkipSystemSymbolForHeuristics`, `findEntryFunctionIndexForHeuristics`,
  `findFallbackEntryFunctionIndexForHeuristics`, `hasHardwareIOSignalForHeuristics`,
  `hasLargeComplexMMISignalForHeuristics`, `hasSelfModifyingSignalForHeuristics`,
  `shouldSkipForPatchDensityForHeuristics`, `detectJumpTablesForHeuristics`,
  `findRecursiveFunctionsForHeuristics`.

### `ps2recomp::PS2Recompiler` (ps2_recomp_lib)
- `explicit PS2Recompiler(const std::string& configPath)`
- `bool initialize()`
- `bool recompile()`
- `void generateOutput()`
- `static StubTarget resolveStubTarget(const std::string& name)` — inclui `handler@0xADDR`,
  `ret0`, `ret1`, `reta0`
- `static size_t DiscoverAdditionalEntryPoints(...)`
- `static size_t ResliceEntryFunctions(...)`
- `static std::string ClampFilenameLength(...)`

### `ps2recomp::ConfigManager` (ps2_recomp_lib)
- `ConfigManager(const std::string& configPath)`
- `RecompilerConfig loadConfig() const`
- `void saveConfig(const RecompilerConfig& config) const`

### `ps2recomp::RecompilerConfig` (campos preservados)
`inputPath`, `outputPath`, `ghidraMapPath`, `singleFileOutput` (padrão `false`),
`patchSyscalls` (`false`), `patchCop0` (`true`), `patchCache` (`true`),
`skipFunctions`, `stubs` (`stubImplementations`), `patches` (mapa endereço → valor),
`mmioByInstructionAddress`, `jumpTables`.

---

## 4. Runtime (`ps2_runtime`)

- `PS2Runtime::initialize(title)`, `loadELF(path)`, `run()`, `registerAllFunctions(runtime)`.
- Memória guest e tabela de despacho de funções.
- GS: GPU, rasterizer, formatos `psmct32`, `psmct16`, `psmt8`, `psmt4`; GIF arbiter.
- VU1, VIF1, pad, áudio (incl. VAG), IOP e áudio IOP.
- Kernel: syscalls (thread, system, sync, RPC, interrupt, file IO, lifecycle) e stubs
  (CD, GS, pad, SIF, RPC, memory card, MPEG, IPU, libc, DMA, Deci2, font, audio, VU, TTY…).
- `games_database` (nome do jogo por ID normalizado, usado no título da janela).
- `game_overrides`: `PS2_REGISTER_GAME_OVERRIDE(name, elfName, entry, crc32, applyFn)` e
  `ps2_game_overrides::bindAddressHandler(runtime, addr, "handler")`.
- Backend de host: raylib (desktop) / VitaSDK (Vita), via `ps2_host_backend`.
- Boot: `argv[1]` ou `PS2X_DEFAULT_BOOT_ELF`; comportamento e mensagens atuais preservados.

---

## 5. GUI atual (`ps2xStudio`) — referência do que a `ps2xHub` deve cobrir

### Menus e atalhos
- Abrir ELF… (`Ctrl+O`)
- Importar CSV do Ghidra…
- Definir diretório de saída…
- Salvar config (`Ctrl+S`, habilitado após análise)
- Recarregar config do disco
- Analisar (`F5`)
- Recompilar (`F7`, habilitado após análise)
- Rodar diagnóstico do sistema
- Abrir janela de Settings
- Sair

### Janelas e painéis
- **Explorer:** lista de funções com busca; por função, combo de estratégia
  `Auto (Default) / Stub (Plug) / Skip (Ignore) / Force Recompile`.
- **Inspector:** endereço inicial, tamanho em bytes, quantidade de instruções.
- **Workspace** (abas):
  - `C++ Preview` (copiar tudo)
  - `Hex View`
  - `config.toml` (salvar, recarregar do disco, copiar tudo)
  - `Ghidra CSV` (importar, lista de CSVs importados, remover com `X`)
- **Logs:** status atual, captura de `stdout`/`stderr`, copiar tudo, limpar.
- **Settings:** tema `Dark/Light/Custom` + cores customizadas, fonte e tamanho (10–24),
  escala da UI (0.5–2.0), janela (iniciar maximizada, largura 800–3840, altura 600–2160),
  `Rescan Fonts`, `Reset to Defaults`, `Close`, **idioma (pt-BR padrão, en)** — seletor
  em Settings, persistido no `hub_settings.ini` do Hub (requisito do usuário, 05/12/2026).

### Comportamento
- Análise e recompilação em thread de trabalho, com trava de "busy".
- Reconstrução de fonte adiada para fora do frame (seguro para o ImGui).
- Ações administrativas: `ScanFonts`, `LoadSettings`/`SaveSettings`, `LoadELF`,
  `ImportGhidraCSV`, `SetOutputDir`, `StartAnalysis`, `StartRecompilation`,
  `RunDiagnostics`, `MoveOutputFiles`, `LoadConfigToml`, `CreateDefaultConfig`,
  `SaveConfigTOML`, `SaveConfigTomlFromEditor`, `GetEffectiveOutputPath`.
- Persistência em `studio_settings.ini` (tema, fonte, escala, janela, output customizado).

---

## 6. Testes (`ps2x_tests`)

13 suítes registradas: `code_generator`, `r5900_decoder`, `elf_analyzer`, `pad_input`,
`runtime_io`, `runtime_kernel`, `runtime_interrupt`, `runtime_memory`, `gs`, `sif_rpc`,
`sif_dma`, `recompiler`, `runtime_expansion`.

O Diagnostics da GUI atual registra apenas 2 suítes; a `ps2xHub` deve rodar as 13 e exibir
pass/fail, sem alterar o `ps2x_tests.exe` de terminal.

---

## 7. Lacunas conhecidas (viram adição, nunca remoção)

1. Sem callback de progresso/cancelamento nas libs → começar com spinner + logs; se necessário,
   adicionar função **nova**, sem alterar assinaturas existentes.
2. Sem build/link do código gerado pela GUI → fase futura (M5).
3. CI do upstream publica apenas `ps2xAnalyzer`, `ps2xRecomp` e `ps2xTest` → o Hub deve incluir
   `ps2xStudio` e `ps2xHub` no empacotamento.
4. Sem launcher de perfis de jogo → adição futura, sem tocar no runner.

---

## 8. Checklist por marco

- [ ] F0.1 — árvore normalizada; 157 arquivos preservados; inventário criado.
- [ ] F1/M0 — `ps2_recomp`, `ps2_analyzer`, `ps2EntryRunner`, `ps2x_tests`, `ps2xStudio` e
      `ps2xHub` compilando; `ps2x_tests` verde; `ps2xStudio` abrindo; `ps2xHub` abrindo.
      - Parcial (05/12/2026): 4/5 alvos verdes; `ps2x_tests` 263/263. `ps2xStudio` bloqueado
        por drift de dependências sem pin (ImGui/ImGuiFileDialog) — ver `docs/MAPA_MENTAL.md` §8.
      - Spike isolado do Hub verde (05/12/2026): `ps2xHub.exe` abre a janela "PS2Recomp Hub".
      - **E5 integração verde (05/12/2026):** `PS2X_BUILD_HUB` na raiz, link com
        `ps2_recomp_lib`+`ps2_analyzer_lib` provado por símbolos chamados; com `HUB=OFF` o
        configure não gera o projeto do Hub. Faltam as telas reais (F2+).
      - **E6 idiomas (05/12/2026):** chaves pt-BR (padrão/fallback) + en, menu Idioma com troca
        imediata, persistência em `hub_settings.ini`, fonte com acentos (`Font_1.ttf` copiada
        ao lado do exe). Build/janela verificados; troca manual pelo menu aguarda confirmação
        do usuário.
      - **F2a shell guiado (05/12/2026):** layout em 5 passos com estados (feito/atual/bloqueado
        com motivo), toggle **Simples|Avançado sempre visível no topo com tooltip explicativo**
        (persistido como `mode=`), Passo 1 funcional: seletor nativo (Windows) ou arrastar-e-
        soltar, validação da assinatura ELF + tamanho (detalhes técnicos só no Avançado).
        Build/janela verificados; seletor e toggle visuais aguardam confirmação manual.
        Janela abre **maximizada em modo janela**, tamanho inicial limitado ao monitor,
        mínimo 960×600, sidebar proporcional e `SDL_WINDOW_ALLOW_HIGHDPI` (monitores
        maiores, menores e de alta densidade — ver PLANO_02 §9).
      - **F2b análise (05/12/2026):** Passo 2 roda `ElfAnalyzer` em thread com log capturado e
        resumo ("N funções"); Passo 3 lista as funções com busca, cores/legendas por estratégia
        e inspector (endereço/tamanho/instruções + chamadores/chamadas no Avançado). Estratégias
        ficam só na sessão até a F3 gravar no config. Análise manual pela UI confirmada pelo usuário.
      - **F3a ajustes + config (05/12/2026):** Passo 4 com pasta de saída (seletor de pasta),
        CSV do Ghidra opcional (seletor), arquivo único e patches só no Avançado; botão Salvar
        gera a base com `generateToml` (se não existir), carrega com `ConfigManager`, aplica
        campos + estratégias (remove entradas pelo nome-base, inclusive seletores `nome@0x…`)
        e salva preservando os campos lidos (`[patches]`, `[mmio]`, `[jump_tables]`).
        Limitação conhecida: comentários e `[performance]` do TOML se perdem no save —
        comportamento do próprio `ConfigManager` upstream.
      - **F3b recompilação (05/12/2026):** Passo 5 roda `PS2Recompiler` em thread com o config
        salvo (exige salvar antes), logs ao vivo com teto de memória no histórico, resultado com
        contagem de `.cpp` gerados e botão para abrir a pasta de saída. Cópia oficial concluída.
        Indicador de versão semântica do Hub (**v0.0.1**, fonte única no CMake via
        `Version.hpp.in`) + base `v0.4` exibidos no Sobre e na barra de status.
      - **F4a Settings (05/12/2026):** botão visível no topo abre a janela de configurações —
        idioma, tema (Escuro/Claro/Personalizado com cor de destaque), tamanho da fonte
        (reconstrução adiada para fora do frame), escala da UI, abrir maximizado e, no
        Avançado, largura/altura iniciais. Tudo persistido no `hub_settings.ini` ao lado do exe
        e aplicado na inicialização (antes da janela).
      - **F4b Diagnostics (05/12/2026):** seção de diagnóstico nas Configurações, **visível nos
        dois modos** (decisão do usuário), rodando as **13 suítes** do `ps2_test_lib` em thread
        com códigos ANSI removidos do log. Resultado esperado: 263 testes, 0 falhas. Os nomes
        dos testes que falharem são capturados do log da rodada e listados no próprio painel.
      - **F4c Avançado de config + estética (05/12/2026):** no Passo 4 (Avançado), tabelas
        editáveis de patches de instrução e mapa MMIO sobre o config salvo (adicionar/remover/
        recarregar/salvar), contador de jump tables (leitura) e editor TOML cru com
        recarregar/salvar/copiar. O modo Avançado tem **estética tecnológica** (fundo
        azul-petróleo + detalhes em ciano no tema escuro; no tema **Claro** os destaques mudam
        mas a base clara é respeitada) — o Simples permanece intacto. FPS só aparece no Avançado.
      - **v0.1.2 em andamento (05/12/2026):** jump tables **editáveis** no Passo 4 Avançado
        (endereço/registrador/entradas adicionar-remover, salvas via `ConfigManager`
        preservando o restante) + **backup automático** do `config.toml` antes de qualquer
        salvamento pela UI (`backups/config-<data-hora>.toml`, rotação dos 5 mais recentes).
      - **F4e Hex + Preview (05/12/2026):** o inspector do Passo 3 virou abas — Detalhes
        (estratégia/meta), **Hex** (bytes da função por seção do ELF via `ElfParser`, com
        fallback para a imagem bruta) e **Código gerado** (lê o `.cpp` real da recompilação
        localizado pelo sufixo `_0x<endereço>`, com copiar). Fecha os dois itens de Workspace
        que o Studio tinha e o Hub ainda não tinha.
      - **CSV do Ghidra em Configurações (05/12/2026):** função **existente no upstream que não
        pode ser removida — foi melhorada, não trocada**: mora nas Configurações (escolher/
        limpar/aplicar nos dois modos), aplica na hora via `ElfAnalyzer::importGhidraMap`
        (renomeia/acrescenta funções na lista) e o mesmo caminho é salvo no config
        (`ghidra_output`) para o `ElfParser` usar na recompilação. O Passo 4 mostra o resumo
        com atalho para as Configurações. O mesmo campo também mora no **Passo 2 (Análise)** —
        funções que se complementam ficam no mesmo lugar: escolhendo o CSV antes de analisar,
        o mapa é aplicado ainda na thread de análise e a lista já nasce com os nomes.
      - **CSV múltiplo do Ghidra (v0.1.3, 06/12/2026):** o campo único virou **lista ordenada**
        de CSVs (adicionar pelo caminho ou pelo seletor, remover com `X`, status por arquivo —
        vermelho quando não encontrado), com o mesmo widget/estado no Passo 2 e nas
        Configurações. Na análise os arquivos são aplicados em ordem (em endereços repetidos,
        o último vence). No salvamento, regra explícita do `ghidra_output`: com 1 arquivo o
        config guarda o caminho dele (inalterado); com 2+ o Hub gera
        `hub_ghidra_merged.csv` ao lado do `config.toml` (dedup por endereço, último vence)
        e aponta o config para o mesclado — falha de leitura/escrita aborta o save com erro
        explicado. Teste manual do usuário com 2 CSVs: passou tudo.
      - **Barra de progresso funcional da análise (06/12/2026):** no Passo 2 a barra sobe
        conforme as fases reais do analisador terminam (marcadores do log que o Hub já
        captura: parse → dados → patches → fluxo → jump tables → performance →
        recursivas → registradores → assinaturas → otimização → concluída), com a
        porcentagem dentro da barra e sem nunca descer — substituiu a antiga animação
        senoidal. Teste manual breve do usuário: aprovada.
      - **Inspector avançado da função — A1 (06/12/2026):** só no Avançado, a aba Detalhes
        do Passo 3 lista chamadores/chamados **por nome + endereço** e a contagem de flags
        das instruções decodificadas (chamadas, saltos/desvios, MMI, VU, MMIO, delay
        slots). O topo do Passo 3 ganhou uma explicação breve do papel da etapa (ver
        detalhes/ajustar estratégia; recompilar é no Passo 5, projeto inteiro pelo
        config) — seleção em massa foi avaliada e descartada pelo usuário em favor da
        explicação. Teste manual: passou tudo.
      - **Inspector avançado — A2 Instruções (06/12/2026):** aba só no Avançado com as
        instruções decodificadas da função selecionada (endereço + disassembly + marcas
        CALL/JMP/BR/RET/MMI/VU/MMIO/DS), virtualizada para funções grandes. Teste manual:
        passou tudo.
      - **Visão avançada do ELF — B (06/12/2026):** só no Avançado, o Passo 1 mostra entry
        point, seções (nome/endereço/tamanho/marcas), símbolos e relocações lidos via
        `ElfParser` (cache por arquivo; listas virtualizadas). Correção pós-print do
        usuário: contagens dos títulos e linha "libs ligadas" com formato refeitos.
      - **Build & Run — preparo (v0.1.5 M1, 06/12/2026):** botão no Passo 5 que localiza a
        árvore `ps2xRuntime` a partir do executável e copia os arquivos gerados para
        `src/runner/` + `include/` (onde o `ps2EntryRunner` os espera), com erro
        explicado se a árvore ou os gerados não existirem. Compilar/executar são as
        medidas 2 e 3. A barra do Passo 5 é só por fases do log (contagem por função
        descartada pelo usuário: durações variam e a janela de log gira em jogos
        grandes). Teste manual combinado: passou.
      - **Validação TOML ao vivo (v0.1.4 em andamento, 06/12/2026):** enquanto edita o
        TOML cru, o Hub valida a sintaxe com o mesmo parser do `ConfigManager` — verde
        "TOML válido." ou erro em vermelho com a posição — e o botão Salvar fica
        desabilitado enquanto houver erro (o salvamento também revalida antes de gravar).
        O destaque visual de sintaxe é a medida 2 da v0.1.4. Teste manual: passou tudo.
      - **Caminhos UTF-8 de ponta a ponta (06/12/2026):** seletores de arquivo/pasta em
        wide→UTF-8 + manifest `activeCodePage=UTF-8` no executável; corrigiu a falha ao
        salvar configs com pastas acentuadas (o seletor ANSI devolvia CP1252 e o TOML
        saía UTF-8 inválido — o segundo salvamento falhava ao reler). O salvamento
        também cura configs já gravados em CP1252 convertendo os bytes antes de reler.
      - **Ícone próprio (06/12/2026):** o executável e a janela do Hub ganharam ícone
        original (controle ciano sobre azul-petróleo, `assets/ps2xhub.ico` gerado por
        `scripts/gerar-icone.py`), embutido via recurso Win32 e aplicado com
        `WM_SETICON` — aparece no arquivo executável e na barra de tarefas do Windows.
      - **Tutorial do Avançado (05/12/2026):** primeira ativação do modo Avançado abre janela
        de boas-vindas dispensável (persistida como `advancedTour=1`); tooltips explicativos na
        estratégia da função, nos patches avançados e no botão de diagnóstico; menu Ajuda →
        Glossário com 8 termos explicados nos dois idiomas.
- [ ] F2 — abrir ELF → analisar → Explorer/Inspector/Logs.
- [ ] F3 — config/stubs/skip/patches/CSV/preview/recompilar.
- [ ] F4 — diagnostics completo, settings, PT-BR.
- [ ] F5 — release Windows + CI + ícone.
  - F5a (05/12/2026): pacote local montado em `build_hub\dist\PS2RecompHub-v0.0.1-win64`
    (exe + SDL2.dll + fonte + LICENSE/NOTICE/README, **6,67 MB**), abertura verificada da pasta
    isolada. `dumpbin`: dependências externas = SDL2.dll + runtime MSVC (`MSVCP140`,
    `VCRUNTIME140*`, api-ms CRT) — o link estático é a F5b.
  - F5b (05/12/2026): build separado `build_dist` com `-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded`
    **e `-DLIBDWARF_CRT=MT`** (sem isso o libdwarf compilava MD e o link quebrava em
    `__imp_strdup`/`__imp_getcwd`). `dumpbin` final: exe e `SDL2.dll` sem `MSVCP140`/
    `VCRUNTIME140`/api-ms CRT — só SDL2 + DLLs do Windows. Pacote atualizado (7,02 MB),
    abertura isolada verificada, árvore `build_dist` apagada ao final (disciplina de disco).
  - F5c (05/12/2026): `scripts/build-dist.ps1` reproduzível versionado (configure /MT +
    `LIBDWARF_CRT=MT`, reaproveita clones da baseline, build serial, `dumpbin` como gate,
    monta a `dist` e apaga a árvore temporária). Pacote final de 7,04 MB verificado abrindo
    da pasta isolada, sem runtime MSVC dinâmico. O script é UTF-8 com BOM (Windows PowerShell 5.1).
  - F5d (05/12/2026): versão carimbada **0.1.0**; pacote estático reconstruído pelo script
    (7,04 MB), verificado abrindo da pasta isolada e zipado (**3.003.720 bytes**) em
    `build_hub\dist\PS2RecompHub-v0.1.0-win64.zip`; pasta 0.0.1 aposentada. Tag `v0.1.0`
    enviada ao fork — upload do Release é ação manual do usuário (ver roteiro no chat).
    **Release publicada e verificada via API em 05/12/2026** (asset + notas + descrição do About).
  - F4f (05/12/2026): painel de logs ganha **Copiar tudo** e **Limpar**; jump tables ganham
    listagem somente leitura (endereço/registrador base/entradas) no Passo 4 Avançado,
    a partir do config carregado.
  - F6b (05/12/2026): versão carimbada **0.1.1**; pacote estático reconstruído pelo script
    (7,36 MB com as duas fontes), verificado abrindo da pasta isolada e zipado
    (**3.202.390 bytes**); pasta/zip da 0.1.0 aposentados. Tag `v0.1.1` enviada — o upload
    do novo Release é ação manual do usuário.
  - F6a polish (05/12/2026): logs com **Salvar** (`hub_log.txt` ao lado do exe), jump tables
    com **entradas detalhadas** (índice → destino) além do resumo, e **seleção de fonte**
    (`Font_1.ttf`/`Font_2.ttf`, persistida e copiadas no pós-build e no pacote).
  - **v0.1.2 empacotada (05/12/2026):** jump tables editáveis + backup automático + idiomas
    pt-PT/es/zh/ja com detecção do SO; pacote estático reconstruído pelo script (**7,43 MB**,
    zip de **3.233.044 bytes** em Downloads), verificado abrindo isolado e maximizado;
    pasta/zip da v0.1.1 aposentados. Tag `v0.1.2` enviada — upload do Release é manual do usuário.
  - Idiomas pt-PT/es/zh-CN (melhorias pequenas dentro da v0.1.2, 05/12/2026): gerenciador
    generalizado para N idiomas com overlays por chave e fallback pt-BR; português de Portugal
    (ajustes lexicais) e espanhol completos; chinês simplificado completo com **fonte CJK do
    sistema mesclada ao atlas** (`msyh.ttc`/`simsun.ttc`, faixas CJK explícitas) para os glifos
    renderizarem. Códigos `pt-PT`/`es`/`zh-CN` persistidos no ini; menus em 5 idiomas.
    Japonês (melhoria pequena na v0.1.2): tabela completa e, com o idioma ativo, a fonte
    **Yu Gothic** é mesclada primeiro (demais idiomas seguem com YaHei/SimSun); menus em 6 idiomas,
    com o item japonês no padrão indicativo traduzido + nativo (`Japonês (日本語)` em pt).
  - Detecção de idioma do computador (05/12/2026): sem preferência salva, a primeira execução
    usa o idioma de exibição do SO (`GetUserDefaultUILanguage` no Windows, distinguindo
    pt-BR de pt-PT; inglês como fallback global para idiomas ainda sem tabela, coreano incluso).
    Preferência salva no ini sempre prevalece; detecção não grava arquivo sozinha.
  - Idiomas pt-PT/es (melhoria pequena dentro da v0.1.2, 05/12/2026): overlays por chave com
    fallback pt-BR; português de Portugal e espanhol completos em menus/Settings
    (`language=pt-PT|es`). Chinês entra na medida seguinte com fonte CJK mesclada.
- [ ] F6 — build/run do jogo gerado.
