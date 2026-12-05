# Análise técnica — Suporte do PS2Recomp à nova interface (PS2Recomp Hub)

| Campo | Valor |
|---|---|
| Data | 05/12/2026 |
| Escopo | Viabilidade de implementar a interface nova **sem remover função alguma** |
| Método | Leitura do código 0.4 (CMake, headers públicos, `main`s, `ps2xStudio`, `StudioState`, `ConfigManager`, `MiniTest`) |
| Veredito | **SIM — o PS2Recomp suporta a interface nova.** As libs foram feitas para serem reutilizáveis e já existe uma GUI provando o caminho. As limitações são pontuais e contornáveis sem quebrar nada. |

---

## 1. Resumo executivo

O PS2Recomp **não é monolítico**: ele é dividido em bibliotecas estáticas com APIs públicas e
executáveis fininhos por cima. A interface atual (`ps2xStudio`) já consome essas bibliotecas
diretamente, sem chamar os CLIs. Portanto, criar o **PS2Recomp Hub** como camada adicional é
continuar o desenho que o próprio projeto já usa — não é forçar nada.

**Nenhuma mudança de biblioteca é necessária na v1.** O que falta (progresso granular,
cancelamento) pode ser acrescentado depois de forma aditiva e opcional, sem alterar
assinaturas existentes.

| Pergunta | Resposta curta |
|---|---|
| As libs podem ser chamadas de uma GUI? | **Sim.** `ps2_recomp_lib`, `ps2_analyzer_lib` e `ps2_test_lib` são estáticas e têm headers públicos. |
| Já existe prova de que funciona? | **Sim.** `ps2xStudio` roda análise, recompilação e testes pela GUI nas mesmas libs. |
| Precisa mexer nas libs para a v1? | **Não.** Thread de trabalho + captura de log bastam (padrão já usado pelo Studio). |
| A GUI pode controlar tudo (stubs/skip/patches/mmio/jump tables)? | **Sim**, via `RecompilerConfig` + `ConfigManager` (ver §5). |
| A GUI deve embutir o runtime do jogo? | **Não.** Build/run do jogo é processo separado (subprocesso) — ver §6.4. |

---

## 2. Evidências estruturais (por que o suporte existe)

### 2.1 Bibliotecas separadas dos executáveis
- `ps2_recomp_lib` (`ps2xRecomp/CMakeLists.txt`): núcleo completo, sem `main`.
- `ps2_analyzer_lib` (`ps2xAnalyzer/CMakeLists.txt`): depende publicamente de `ps2_recomp_lib`.
- `ps2_test_lib` (`ps2xTest/CMakeLists.txt`): comentário literal no CMake —
  *"Static library with test logic (no main), used by ps2xStudio"*. Ou seja: **a biblioteca de
  testes foi projetada para a GUI**.
- `ps2_runtime` (`ps2xRuntime/CMakeLists.txt`): biblioteca sem `main`; o `main` vive só no
  executável `ps2EntryRunner` (`src/runner/*.cpp`).

### 2.2 Os CLIs são cascas de ~40 linhas
- `ps2xAnalyzer/src/analyzer_main.cpp`: `ElfAnalyzer::analyze()` → `generateToml()`.
- `ps2xRecomp/src/runner/main.cpp`: `PS2Recompiler::initialize()` → `recompile()` → `generateOutput()`.
- `ps2xTest/src/main.cpp`: registra 13 suítes → `MiniTest::Run()`.
- `ps2xRuntime/src/main.cpp`: resolve o ELF (`argv[1]` ou `PS2X_DEFAULT_BOOT_ELF`) →
  `runtime.initialize()` → `registerAllFunctions()` → `loadELF()` → `run()`.

**Implicação:** a interface chama as mesmas funções que os CLIs; o comportamento é idêntico
por construção.

### 2.3 A GUI atual já prova o padrão de integração
`ps2xStudio/CMakeLists.txt` linka `ps2_recomp_lib`, `ps2_analyzer_lib`, `ps2_test_lib`,
`imgui_lib`, `imgui_colortextedit_lib`, `imgui_memory_editor_lib`, `imgui_filedialog_lib`,
`SDL2::SDL2` (+ `SDL2main` no Windows) e `OpenGL::GL`. O Hub usa a **mesma lista**.

### 2.4 A configuração é dirigida por dados
`RecompilerConfig` (`types.h`) é uma struct simples lida/gravada por `ConfigManager`
(`loadConfig`/`saveConfig`, toml11). Uma GUI precisa apenas projetar essa struct em widgets
e chamar save/load — sem parser TOML próprio.

---

## 3. Arquitetura proposta para o Hub

```
┌─────────────────────────────── ps2xHub.exe ───────────────────────────────┐
│  main.cpp                                                                 │
│  SDL2 janela + contexto OpenGL + contexto ImGui                           │
│  loop: eventos → NewFrame → desenhar painéis → Render → Swap              │
├───────────────────────────────────────────────────────────────────────────┤
│  HubState (sem ImGui)                                                     │
│   • elfPath, configPath, outputPath, função selecionada, overrides        │
│   • logs (vetor + mutex + atomic de versão)                               │
│   • status/busy (atomic), settings (tema/fonte/escala/janela/idioma)      │
├───────────────────────────────────────────────────────────────────────────┤
│  Serviços (thread de trabalho, sem tocar no ImGui)                        │
│   • AnalyzerService   → ElfAnalyzer::analyze/importGhidraMap/generateToml │
│   • RecompService     → ConfigManager + PS2Recompiler                     │
│   • PreviewService    → ElfParser + R5900Decoder + CodeGenerator          │
│                         (ou leitura de output/*.cpp após recompilar)      │
│   • DiagnosticsSvc    → register_*_tests() + MiniTest::Run()             │
│   • ConfigService     → load/save round-trip completo (§5)                │
├───────────────────────────────────────────────────────────────────────────┤
│  Painéis (UI)                                                             │
│   MenuBar · Toolbar · Explorer · Inspector · Workspace (abas)             │
│   Config (form + TOML cru) · Logs · Diagnostics · Settings · StatusBar   │
└───────────────────────────────────────────────────────────────────────────┘
        │ link direto                              │ subprocesso (futuro)
        ▼                                          ▼
  ps2_recomp_lib / ps2_analyzer_lib /      cmake do projeto gerado +
  ps2_test_lib                             exe do jogo (Build & Run)
```

**Regras da arquitetura**
1. Serviços **nunca** chamam ImGui; UI **nunca** chama lib pesada no frame.
2. Um único job por vez (trava `busy`), como no Studio.
3. Todo job termina em estado publicado (`Ready/Error` + logs), nunca em exceção cruzando thread.
4. CLIs e `ps2xStudio` continuam intocados — o Hub é um alvo CMake a mais.

---

## 4. Fluxos detalhados

### 4.1 Analisar ELF
`HubState.elfPath ←` seletor de arquivo / arrastar-e-soltar → job:
`ElfAnalyzer(path).analyze()` → publica `shared_ptr<ElfAnalyzer>` +
`isAnalysisComplete=true` → Explorer lê `getFunctions()`.

- `analyze()` já decodifica e grava `func.instructions` (`elf_analyzer.cpp:82`), então
  Inspector (tamanho, nº de instruções) e Hex funcionam sem trabalho extra.
- A referência `getFunctions()` **não deve ser guardada** pela UI entre análises; o Studio
  relê a cada frame a partir do `shared_ptr` publicado. O Hub faz o mesmo.

### 4.2 Importar CSV do Ghidra
`analyzer->importGhidraMap(csvPath)` (API pública) pode ser chamado várias vezes; a UI mantém
a lista de CSVs como o Studio. O `ElfParser::loadGhidraFunctionMap` é usado internamente na
recompilação quando `ghidra_output` está no config.

### 4.3 Recompilar
Job: `PS2Recompiler(configPath).initialize()` → `recompile()` → `generateOutput()`, tudo na
thread de trabalho. Erros voltam no `bool`; exceções de parsing são capturadas e viram log.
A UI mostra *spinner* (sem progresso granular — ver §6.1) e reabilita os botões no fim.

### 4.4 Preview C++ (melhoria sobre o Studio)
- **Hoje:** o Studio monta um esqueleto em texto (`void nome() { // opcode… }`), **não** é o
  código gerado real (`GUI.cpp:418-428`).
- **Hub, opção A (pré-recompile):** `ElfParser` (público) + `R5900Decoder::decodeInstruction` +
  `CodeGenerator::generateFunction(func, instructions, useHeaders)`. Precisa de símbolos/seções:
  `ElfParser::extractSymbols()`/`getSections()` supre — o `ElfAnalyzer` **não** expõe getters
  para isso, mas o serviço pode instanciar o parser separadamente.
- **Hub, opção B (pós-recompile):** ler `output/<função>_0x<end>.cpp` — é o código exatamente
  como compilado. Mais fiel, zero risco de divergência.

Recomendação: **B como fonte da verdade**; A só como prévia antes da primeira recompilação.

### 4.5 Diagnostics
`MiniTest` usa um `std::map` estático; registrar de novo **sobrescreve** a mesma chave, então
registrar as 13 suítes uma vez e rodar `Run()` quantas vezes quiser é seguro.
`Run()` imprime em `cout`/`cerr` (com códigos ANSI de cor) e retorna o nº de falhas.
O Hub registra as 13 (o Studio registra só 2) e limpa os códigos ANSI na exibição do log.

### 4.6 Settings
Mesmo modelo do Studio: `hub_settings.ini` com tema (Dark/Light/Custom), fonte/tamanho,
escala, janela (maximizada/largura/altura) + idioma. Na primeira execução, importar
`studio_settings.ini` se existir — sem apagar o arquivo do Studio.

---

## 5. Contrato de configuração — o ponto mais delicado

`ConfigManager::loadConfig` aceita (e o `saveConfig` regrava):
`[general] input, ghidra_output, output, single_file_output, patch_syscalls, patch_cop0,
patch_cache, stubs, skip`; `[patches] instructions[]={address,value}`; `[mmio]` (mapa);
`[jump_tables].table[]={address,base_register,entries[]}`. Também aceita `stubs`/`skip` no
nível raiz (legado) na leitura.

**Defeito encontrado no Studio (não reproduzir):** `SaveConfigTOML()` cria uma
`RecompilerConfig` nova e grava só `input`, `output`, `single_file_output=false` e os
overrides — **perdendo** `ghidra_output`, flags de patch, `[patches]`, `[mmio]` e
`[jump_tables]`, e ignorando silenciosamente o override *Force Recompile*.

**Correção no Hub (sem mudar a lib):**
1. Carregar com `loadConfig()` uma vez; o formulário edita **essa** struct inteira.
2. Salvar com `saveConfig()` — round-trip completo, inclusive seções que a UI não expõe em
   widgets (mmio/jump_tables continuam em tabelas editáveis ou ao menos preservadas).
3. Estratégias por função: `Stub → stubs`, `Skip → skip`, `Force Recompile → garantir fora
   de stubs/skip` (é o significado efetivo na recompilação).
4. Validar antes de salvar/recompilar: `loadConfig` **lança** exceção se `input`/`output`
   faltarem ou o TOML estiver inválido — capturar e mostrar na UI, nunca crashar.
5. Manter a aba TOML crua como escape total (salvar texto direto, como o Studio já faz).

**Teste de regressão obrigatório:** carregar `example_config.toml` (+ um config com
`[mmio]`/`[jump_tables]` sintático), salvar pela UI e comparar campo a campo.

---

## 6. Limitações reais e mitigações

### 6.1 Sem progresso granular
`analyze()`/`recompile()` são síncronos e só imprimem em `cout`. Não há callback.
- **Mitigação v1:** spinner indeterminado + contagem de linhas de log como sinal de vida.
- **Evolução aditiva (opcional):** callback `std::function<void(int)>` com padrão vazio
  nas duas classes — comportamento idêntico com callback nulo (§7).

### 6.2 Sem cancelamento
Não há token de interrupção nas libs. Na v1, job roda até o fim (botões travados).
Cancelamento futuro = flag atômica verificada entre funções (aditiva, §7).

### 6.3 Log por `cout`/`cerr` global
O padrão do Studio (`StreamRedirector` + `std::stringbuf::sync` com mutex) funciona porque
há **um** job por vez. O Hub mantém: um job por vez + redirector com mutex + versão atômica
para a UI saber quando redesenhar. Threads nunca escrevem na UI direto.

### 6.4 Runtime não se embute na GUI
`PS2Runtime::run()` é bloqueante e abre sua própria janela (raylib); as funções do jogo só
existem compiladas no executável dela (via `register_functions.cpp` gerado).
**Conclusão:** Build & Run = o Hub orquestra CMake/compilação/execução como **subprocesso**.
Nada de linkar o runtime do jogo dentro do Hub. (O `ps2_test_lib` puxa o runtime como
dependência de teste — comportamento já existente no Studio, sem conflito de `main`.)

### 6.5 Getters ausentes no `ElfAnalyzer`
Só `getFunctions()` é público. Símbolos/seções/relocações/patches ficam privados.
- **Mitigação v1:** instanciar `ElfParser` no serviço de preview/inspector (API pública).
- **Evolução aditiva:** getters `getSymbols()/getSections()/getRelocations()` (§7).

### 6.6 Nomes longos e milhares de arquivos
Uma recompilação realista gera milhares de `.cpp`. A listagem de saída precisa de
virtualização — `ImGuiListClipper` (já usado no Explorer do Studio) resolve.

### 6.7 Caminhos no Windows
Espaços, acentos e barras: salvar config **só** via `ConfigManager` (toml11 escapa);
subprocessos futuros sempre com argumentos quotados; caminhos `std::filesystem`.
A pasta do projeto (`PS2Recomp Hub`) já contém espaço — ótimo caso de teste desde o dia 1.

### 6.8 Fontes dependentes do diretório de trabalho
O Studio procura `external/Font` relativo ao CWD. O Hub resolve o caminho a partir do
executável (ou embute a fonte). Detalhe de implementação, sem impacto de suporte.

---

## 7. Mudanças de biblioteca: nenhuma na v1; aditivas opcionais depois

Ordem de preferência — cada item é *somar*, nunca alterar assinatura existente:

| # | Adição candidata | Compatibilidade | Quando |
|---|---|---|---|
| 1 | Callback de progresso em `ElfAnalyzer`/`PS2Recompiler` (padrão: nenhum) | binário/fonte idênticos sem callback | após a v1 funcionar |
| 2 | Getters `getSymbols/getSections/getRelocations` no `ElfAnalyzer` | só leitura, zero risco | quando um painel precisar |
| 3 | Flag atômica de cancelamento verificada entre funções | desligada = comportamento atual | fase Build & Run |

Toda adição entra com o mesmo teste de regressão: CLIs e `ps2x_tests` verdes antes/depois.

---

## 8. Integração de build

| Decisão | Desenho |
|---|---|
| Novo alvo | `ps2xHub` em `ps2xHub/`, opção `PS2X_BUILD_HUB` (padrão `ON`), `add_subdirectory` **depois** do Studio |
| Reuso de deps | Se `imgui_lib`/`SDL2::SDL2` já existirem (Studio ligado), o Hub **não** baixa de novo |
| Fallback | Com Studio desligado, o Hub declara os mesmos FetchContents pinados (SDL2 `release-2.32.10`, ImGui `docking`) |
| `PS2X_BUILD_HUB=OFF` | build exatamente igual ao upstream (critério de aceite do PLANO-01) |
| DLL | copiar `SDL2.dll` ao lado do exe no pós-build (Windows) |
| Isolamento | desenvolver o Hub em pasta de build própria antes de tocar na raiz |

Riscos de build já observados (não são riscos da interface): aspas do PowerShell no valor
`3.5` e o ELFIO pinado por SHA com clone *shallow* — ambos tratados no configure, sem
alterar fontes (override via linha de comando).

---

## 9. Opções consideradas

| Opção | Prós | Contras | Decisão |
|---|---|---|---|
| **A. Link direto nas libs** (padrão Studio) | rápido, sem parse de saída, erros tipados | progresso/cancelamento dependem das libs (mitigado em §6) | ✅ para analisar/recompilar/testes |
| **B. Subprocesso nos CLIs** | isolamento total | stdout frágil, quoting de caminhos, sem acesso às estruturas (funções) | ❌ como mecanismo principal |
| **C. Híbrido** | A onde importa; subprocesso onde é obrigatório | dois caminhos de execução para manter | ✅ **adotada**: A + Build/Run via subprocesso |

---

## 10. Veredito e ordem recomendada

**O PS2Recomp suporta a interface** — estruturalmente (libs + `ps2xStudio` como prova),
contratualmente (config dirigida por dados) e operacionalmente (jobs em thread com log capturado).
Os únicos pontos de atenção são progresso/cancelamento (evolução aditiva futura) e a
fronteira do runtime (subprocesso no Build & Run).

**Ordem segura de implementação**
1. **Configure verde** (correção ELFIO/aspas, sem tocar fontes) → baseline da base intocada.
2. **Spike M0:** `ps2xHub` isolado abrindo janela; link com as libs provado.
3. **Integração opcional** (`PS2X_BUILD_HUB`) com `OFF` reproduzindo o upstream.
4. **F2:** estado + serviços + Explorer/Inspector/Logs.
5. **F3:** `ConfigService` round-trip completo (com o teste de §5) + recompilar + preview real.
6. **F4:** diagnostics completo (13 suítes), settings com importação, PT-BR, atalhos.
7. **F5/F6:** pacote; Build & Run via subprocesso.

Nenhuma etapa acima remove, renomeia ou altera comportamento de CLIs, libs, runtime ou
`ps2xStudio` — regra registrada em `docs/FUNCIONALIDADES.md`.
