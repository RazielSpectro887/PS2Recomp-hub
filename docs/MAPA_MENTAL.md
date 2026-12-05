# Mapa mental — PS2Recomp 0.4 / PS2Recomp Hub

| Campo | Valor |
|---|---|
| Data | 05/12/2026 |
| Base | PS2Recomp 0.4 (157 arquivos, raiz do Hub) |
| Objetivo do documento | Explicar **como cada peça funciona** antes da primeira build |

> Documento vivo: toda descoberta nova entra aqui antes de virar código.

---

## 1. Visão geral em uma imagem

```
                       ┌─────────────────────────────────────────────┐
  SLUS_212.77 (ELF) ──►│ ps2_analyzer  (ELF → funções/heurísticas)   │
                       └───────────────┬─────────────────────────────┘
                                       │ gera
                                       ▼
                             config.toml  ◄──── Ghidra CSV (opcional)
                                       │
                                       ▼
                       ┌─────────────────────────────────────────────┐
                       │ ps2_recomp    (config.toml → C++ literal)   │
                       └───────────────┬─────────────────────────────┘
                                       │ gera
                                       ▼
                            output/*.cpp (milhares de funções)
                                       │
                                       │ compila + linka com
                                       ▼
                       ┌─────────────────────────────────────────────┐
                       │ ps2_runtime + raylib  → ps2EntryRunner.exe  │
                       └───────────────┬─────────────────────────────┘
                                       │ executa
                                       ▼
                          janela do jogo (memória, GS, VU, audio…)
```

Ferramentas paralelas:

- `ps2x_tests` → valida decoder/analyzer/recompiler/runtime.
- `ps2xStudio` → GUI atual (analisar, editar config, recompilar).
- `ps2xHub` → **interface nova** (planejada; camada adicional).

---

## 2. Mapa de módulos e dependências

```
ps2xRecomp ──────────────► elfio, libdwarf, fmt, toml11, rabbitizer
  ├─ ps2_recomp_lib  (núcleo)
  └─ ps2_recomp      (CLI)

ps2xAnalyzer ────────────► ps2_recomp_lib
  ├─ ps2_analyzer_lib
  └─ ps2_analyzer    (CLI)

ps2xRuntime ─────────────► raylib (host desktop) / VitaSDK
  ├─ ps2_runtime     (memória, GS, VU1, VIF1, IOP, audio, pad, kernel)
  ├─ ps2_host_backend (interface)
  └─ ps2EntryRunner  (executável do jogo)

ps2xTest ────────────────► ps2_recomp_lib + ps2_analyzer_lib + ps2_runtime
  ├─ ps2_test_lib    (13 suítes)
  └─ ps2x_tests      (executável)

ps2xStudio ──────────────► ps2_recomp_lib + ps2_analyzer_lib + ps2_test_lib
                           + imgui / imgui_colortextedit / imgui_file_dialog
                           + SDL2 + OpenGL
                           + raylib (herdado do runtime)
  └─ ps2xStudio      (GUI)

ps2xHub (novo) ──────────► (M0: só imgui + SDL2; depois libs acima)
  └─ ps2xHub         (GUI)
```

### Grafo de build (ordem que o CMake resolve)

```
fmt, toml11, elfio, libdwarf, rabbitizer
        │
        ▼
   ps2_recomp_lib ──► ps2_recomp
        │
        ▼
   ps2_analyzer_lib ──► ps2_analyzer
        │
        ▼
   ps2_test_lib ──► ps2x_tests
        ▲
        │
raylib ─┴► ps2_runtime ──► ps2EntryRunner
        │
        ▼
imgui + SDL2 + OpenGL ──► ps2xStudio
```

---

## 3. O que cada peça faz

### 3.1 `ps2_recomp_lib` — núcleo do recompilador
Arquivos-chave: `ps2_recompiler.cpp`, `elf_parser.cpp`, `r5900_decoder.cpp`,
`code_generator.cpp`, `config_manager.cpp`.

| Componente | Papel |
|---|---|
| `ElfParser` | abre o ELF (ELFIO), extrai seções, símbolos, relocações e funções; importa o mapa do Ghidra |
| `R5900Decoder` | decodifica instruções MIPS R5900 (GPR, MMI, VU, COP0/1/2, FPU) |
| `CodeGenerator` | traduz cada instrução para C++ literal; gera assinatura, delay slots, jump tables e o registro de funções |
| `PS2Recompiler` | orquestra: lê `config.toml`, decodifica, descobre entradas extras, aplica stubs/skip, gera `output/*.cpp` |
| `ConfigManager` | lê/grava `RecompilerConfig` em TOML |

**Fluxo interno (`PS2Recompiler`):**
1. `initialize()` → `ConfigManager::loadConfig()` + `ElfParser::parse()`.
2. `recompile()` → extrai funções/símbolos/seções/relocações, decodifica, resolve stubs,
   descobre entry points adicionais (`DiscoverAdditionalEntryPoints`) e re-corta funções
   (`ResliceEntryFunctions`).
3. `generateOutput()` → escreve `output/<função>_0x<endereço>.cpp` + headers de registro.

**Saídas:** `output/*.cpp`, `output/*.h`, arquivos de registro de funções/stubs.

### 3.2 `ps2_analyzer_lib` — heurísticas
Arquivo-chave: `elf_analyzer.cpp`.

- Usa o mesmo `ElfParser`/`R5900Decoder`.
- Detecta funções, bibliotecas, código auto-modificável, MMIO, jump tables, recursão,
  densidade de patches e funções de sistema.
- Decide candidatos a `stub`, `skip` e patches de instrução.
- `generateToml()` escreve o `config.toml` inicial; `importGhidraMap()` enriquece com o CSV.

**Saída:** `config.toml` com `[general]`, `[patches]` e listas.

### 3.3 `ps2_runtime` — executor do código gerado
Arquivo-chave: `ps2_runtime.cpp` + `src/lib/Kernel/*` + `src/lib/runtime/*`.

- `R5900Context`: registradores de 128 bits (GPR, VU0, COP0, FPU, HI/LO, delay slot).
- `PS2Memory`: RDRAM, scratchpad, BIOS, registradores de I/O, mapeamento de endereços.
- `PS2Runtime::loadELF` carrega o ELF e registra as funções recompiladas
  (`registerAllFunctions` → `registerFunction`).
- `PS2Runtime::run` executa o entry point, despacha syscalls (`handleSyscall`), GS/GIF,
  VU1/VIF1, IOP, áudio, pad e trata exceções.
- `game_overrides` permite substituir funções por endereço sem tocar no código gerado.
- Host: `ps2_host_backend` → raylib no desktop (janela, input, áudio) e VitaSDK no Vita.

**Entrada:** ELF + funções registradas.
**Saída:** execução do jogo na janela.

### 3.4 `ps2_test_lib` / `ps2x_tests`
13 suítes (decoder, analyzer, recompiler, runtime, memória, GS, SIF, interrupts, etc.).
`MiniTest` conta falhas; o executável retorna o número de falhas.

### 3.5 `ps2xStudio` — GUI atual
- `StudioState` guarda ELF, analisador, config, overrides, logs, settings e threads.
- `GUI.cpp` desenha menus, Explorer, Inspector, Workspace (C++/Hex/TOML/CSV) e Logs.
- `StyleManager` cuida de tema/fontes/escala.
- Persistência: `studio_settings.ini`.
- Trabalho pesado roda em `std::async`; a UI só lê estado com mutex.

### 3.6 `ps2xHub` — interface nova (a construir)
- Mesma stack (SDL2 + ImGui + OpenGL3), módulo isolado.
- M0: janela vazia com menu e status.
- Depois: consumir as mesmas libs (sem subprocesso) e cobrir todas as funções da GUI atual
  + adições (progresso, build/run no futuro).

---

## 4. Contratos entre as etapas

| Etapa | Entrada | Saída | Quem consome |
|---|---|---|---|
| Análise | ELF (+ CSV Ghidra opcional) | `config.toml` | recompilador |
| Recompilação | `config.toml` + ELF | `output/*.cpp` + headers | compilador C++ |
| Compilação | `output/*.cpp` + `ps2_runtime` + raylib | executável do jogo | usuário |
| Execução | executável + ELF | jogo rodando | usuário |

**Ponto crítico:** o ELF é necessário em *duas* fases — para analisar/recompilar e para o
runtime carregar. O caminho do ELF não pode se perder entre elas.

### `config.toml` (campos que a interface deve expor)

```toml
[general]
input = "caminho/SLUS_212.77"
ghidra_output = ""          # CSV exportado do Ghidra
output = "output/"
single_file_output = false
patch_syscalls = false
patch_cop0 = true
patch_cache = true
stubs = []                  # inclui handler@0xADDR, ret0, ret1, reta0
skip = []

[patches]
instructions = []           # { address = "0x...", value = "0x..." }
```

---

## 5. Dependências externas baixadas no configure

| Dependência | Versão/tag | Quem usa | Tamanho/risco |
|---|---|---|---|
| ELFIO | commit `7d30a22…` | recompiler | pequeno |
| toml11 | `master` | recompiler | pequeno, tag móvel |
| fmt | `12.1.0` | recompiler | pequeno |
| libdwarf | `v2.2.0` | recompiler | médio |
| rabbitizer | `1.14.3` | recompiler (decoder) | médio |
| raylib | `5.5` | runtime/host | médio |
| ImGui | branch `docking` | studio/hub | médio, tag móvel |
| ImGuiColorTextEdit | `master` | studio | pequeno |
| imgui_club | `main` | studio (memory editor) | pequeno |
| ImGuiFileDialog | `master` | studio | pequeno |
| SDL2 | `release-2.32.10` | studio/hub | grande (build longo) |

**Consequência:** a primeira build depende de rede e baixa ~11 repositórios. Builds
seguintes reaproveitam o cache em `build/_deps/`.

---

## 6. Primeira build — o que vai acontecer

Comando previsto (VS 2022 x64):

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build --config Release --parallel
```

Sequência real:
1. Configure: baixa e configura as 11 dependências.
2. Compila dependências (raylib e SDL2 são as mais demoradas).
3. Compila `ps2_recomp_lib`, `ps2_analyzer_lib`, `ps2_runtime`, `ps2_test_lib`.
4. Compila os executáveis: `ps2_recomp`, `ps2_analyzer`, `ps2EntryRunner`, `ps2x_tests`,
   `ps2xStudio`.
5. Deixa os artefatos em `build/<módulo>/Release/*.exe`.

### Onde os artefatos devem aparecer

| Artefato | Caminho esperado |
|---|---|
| `ps2_recomp.exe` | `build/ps2xRecomp/Release/` |
| `ps2_analyzer.exe` | `build/ps2xAnalyzer/Release/` |
| `ps2EntryRunner.exe` | `build/ps2xRuntime/Release/` |
| `ps2x_tests.exe` | `build/ps2xTest/Release/` |
| `ps2xStudio.exe` | `build/ps2xStudio/Release/` |

### Verificações de aceite da build

1. Todos os 5 executáveis existem e têm tamanho > 0.
2. `ps2x_tests.exe` retorna 0 falhas.
3. `ps2xStudio.exe` abre a janela "PS2Recomp Studio".
4. `ps2_analyzer.exe` / `ps2_recomp.exe` sem argumentos imprimem uso (código 1 esperado).
5. Nenhum arquivo da base alterado (somente `build/`, que é ignorado).

---

## 7. Riscos específicos da primeira build

| Risco | Sinal | Ação |
|---|---|---|
| CMake 4.4.4 x dependências antigas | erro de `cmake_minimum_required` no configure | `-DCMAKE_POLICY_VERSION_MINIMUM=3.5`; se persistir, parar |
| Rede/GitHub indisponível | falha de clone no FetchContent | tentar uma vez; se falhar, reportar |
| `toml11`/ImGui em branch móvel | versão diferente da esperada | registrar commit baixado; não mascarar |
| Build muito longo | sem saída por vários minutos | rodar em background com log |
| Link do `ps2xStudio` | unresolved externals (SDL2/ImGui) | diagnosticar causa raiz antes de seguir |
| `SDL2.dll` ausente ao abrir | erro de DLL | copiar a DLL para a pasta do exe e registrar |
| Argumento `-DCMAKE_POLICY_VERSION_MINIMUM=3.5` quebrado pela shell | `Ignoring extra path ".5"`; valor vira `"3"` | passar o argumento entre aspas no PowerShell |
| ELFIO pinado por SHA com `GIT_SHALLOW TRUE` | `fatal: unable to read tree (7d30a22…)` no checkout | fornecer o ELFIO via clone completo + `FETCHCONTENT_SOURCE_DIR_ELFIO` (sem alterar fonte); o commit existe no GitHub |

**Observado em 05/12/2026 (1ª tentativa de configure):** a detecção do MSVC 19.44 e do Windows SDK
passou; o configure morreu nas dependências acima. Nenhum arquivo-fonte foi alterado.

---

## 8. Resultados verificados (05/12/2026)

- **Configure verde** (exit 0, 702,6 s): as 11 dependências configuraram; o valor
  `3.5` precisa ir entre aspas no PowerShell. O ELFIO foi fornecido por clone completo
  no commit pinado (`FETCHCONTENT_SOURCE_DIR_ELFIO`), sem alterar fontes.
- **Build: 4 de 5 alvos verdes** — `ps2_recomp.exe` (1,3 MB), `ps2_analyzer.exe` (0,76 MB),
  `ps2EntryRunner.exe` (1,0 MB), `ps2x_tests.exe` (3,3 MB).
- **`ps2x_tests`: 263 testes, 263 passaram, 0 falhas** (exit 0).
- **`ps2xStudio` NÃO compila contra as dependências atuais**: o ImGui (branch `docking`,
  sem pin) renomeou `ImGuiCol_TabActive/Unfocused/UnfocusedActive` (aliases removidos) e o
  ImGuiFileDialog (`master`, sem pin) trocou a API C++ antiga (`Display/OpenDialog/IsOk`)
  por uma API nova. Causa: drift de dependências móveis desde a tag v0.4 (abr/2026) —
  nenhuma alteração nossa. Correção fica para medida própria (pin das deps ou patch do Studio).
- `SDL2.dll` é gerada em `build_base/_deps/sdl2-build/Release/` (cópia ao lado do exe é
  responsabilidade do empacotamento).
- `ps2EntryRunner.exe` sem argumento **não abre o jogo**: depende de
  `PS2X_DEFAULT_BOOT_ELF` (vazio por padrão) — comportamento original preservado.
- **Spike `ps2xHub` (tentativa 1, 05/12/2026):** configure verde (282,7 s); build falhou com
  `CL.exe` encerrado código -1 no projeto `SDL2_test` (alvo auxiliar do SDL2, desnecessário
  ao spike; o mesmo SDL2 compilou na baseline). Classificação: crash transitório do compilador
  sob paralelismo total + escopo de build maior que o necessário.
- **Spike `ps2xHub` (tentativa 2 — retrabalho aprovado):** alvo `ps2xHub` com `--parallel 1`
  → **BUILD_EXIT=0**; `ps2xHub.exe` (517 KB) + `SDL2.dll` (1,7 MB) em `build_hub/Release/`;
  janela abre com o título **"PS2Recomp Hub"**, processo vivo e fechamento gracioso
  verificados. A hipótese (crash por paralelismo/escopo) foi confirmada na prática.
- **Integração E5 (05/12/2026):** opção `PS2X_BUILD_HUB` na raiz; build próprio
  (`build_integrated`, Studio/Runtime/Test OFF) compilou o `ps2xHub` linkado às libs do núcleo
  com símbolos reais chamados — janela verificada. Configure com `HUB=OFF` verde e **sem**
  projeto `ps2xHub` gerado: comportamento original reproduzido.
- **Idiomas E6 (05/12/2026):** `LanguageManager` com tabela chave→{pt-BR,en}, fallback pt-BR,
  menu Idioma com troca imediata e persistência `language=` em `hub_settings.ini` (ao lado do
  exe, via `SDL_GetBasePath`). Acentos exigiram fonte TTF: `Font_1.ttf` do Studio copiada no
  pós-build e carregada com tamanho 18 (fallback = fonte padrão do ImGui).
- **Shell F2a (05/12/2026):** janela em barra de menus + sidebar de passos + conteúdo + status;
  toggle de modo segmentado no topo (tooltip por item, persistido); Passo 1 com
  `GetOpenFileNameA` (comdlg32, Windows) e `SDL_DROPFILE`, validação por assinatura `7f ELF`
  via `ifstream`; passos 2–5 ainda são telas de chegada (placeholders honestos da etapa).

---

## 9. Como este mapa evolui

1. Toda descoberta de código entra aqui **antes** de virar alteração.
2. Cada plano referencia a seção do mapa que ele toca.
3. Se um comportamento real divergir do mapa, o mapa está errado — corrigimos o mapa primeiro.
