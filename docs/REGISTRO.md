# Registro do projeto — PS2Recomp Hub

> **Conhecimento é poder. Conhecimento registrado é um poder ainda melhor.**
> Este arquivo lista, em ordem cronológica, cada descoberta, erro, acerto e decisão do projeto,
> com a evidência (comando, log, commit) e a lição aprendida. Nada se perde: nem o que deu
> certo, nem o que deu errado.

## Como usar

- **Toda medida** adiciona uma entrada ao final, no formato abaixo, **antes** do commit dela.
- Categorias: 🟢 acerto · 🔴 erro · 🔵 descoberta · 🟣 decisão.
- Erro sem causa raiz registrada não está encerrado; acerto sem evidência é opinião.
- Modelo de entrada:

```md
### YYYY-MM-DD — Título curto
- **Tipo:** 🟢/🔴/🔵/🟣
- **Contexto:** o que estávamos fazendo
- **Evidência:** log/caminho/commit/tamanho observado
- **Causa (se erro):** causa raiz, não o sintoma
- **Lição/ação:** o que muda daqui para frente
```

---

## 2026-12-05 — Fundação e análise

### A pasta do 0.4 veio aninhada duas vezes
- **Tipo:** 🔵 descoberta
- **Contexto:** cópia inicial em `PS2Recomp Hub\PS2Recomp-0.4\PS2Recomp-0.4`
- **Evidência:** 157 arquivos contados antes e depois do achatamento para a raiz do Hub.
- **Lição/ação:** ZIP de Downloads ficou como backup pristine; a cópia da pasta é a de trabalho.

### Decisão: pin na tag v0.4, não na `main`
- **Tipo:** 🟣 decisão
- **Contexto:** consulta a https://github.com/ran-j/PS2Recomp
- **Evidência:** tag `v0.4` = commit `93e221f` (05/04/2026); `main` está **38 commits à frente**
  (último push em 24/11/2026), incluindo multithread de recompilação (#128), analyzer modular
  com scanner SCE (#130), pin do ELFIO por tag (#130) e rework do GS (#132).
- **Lição/ação:** reprodutibilidade primeiro; upgrade para a `main` será plano próprio com
  inventário refeito — nunca troca silenciosa no meio de um marco.

### O PS2Recomp NÃO é emulador — e a GUI atual tem lacunas
- **Tipo:** 🔵 descoberta
- **Contexto:** leitura do código 0.4 (`ANALISE_INTERFACE.md`)
- **Evidência:** libs separadas dos executáveis; `ps2_test_lib` criada "used by ps2xStudio";
  preview C++ do Studio é esqueleto de opcodes (não é o código gerado); `SaveConfigTOML` do
  Studio perde `ghidra_output`, patches, `[mmio]`, `[jump_tables]` e o Force Recompile;
  Diagnostics do Studio registra só 2 das 13 suítes.
- **Lição/ação:** o Hub expõe as libs reais sem remover nada; preview virá do `output/*.cpp`
  real; config terá round-trip completo com teste campo a campo.

## 2026-12-05 — Primeira build (baseline 0.4)

### 🔴 Erro meu: valor `3.5` partido pelo PowerShell no configure
- **Tipo:** 🔴 erro
- **Contexto:** 1ª tentativa de configure com `-DCMAKE_POLICY_VERSION_MINIMUM=3.5`
- **Evidência:** `Ignoring extra path ".5"`; CMake recebeu `"3"` e rejeitou.
- **Causa:** a shell separou o argumento no ponto decimal.
- **Lição/ação:** valores com ponto vão **entre aspas** no PowerShell.

### 🔴 Erro upstream: ELFIO pinado por SHA com clone shallow
- **Tipo:** 🔴 erro
- **Contexto:** FetchContent do `ps2xRecomp` (`GIT_TAG 7d30a22…` + `GIT_SHALLOW TRUE`)
- **Evidência:** `fatal: unable to read tree (7d30a22…)`; o commit existe no GitHub (16/08/2025).
- **Causa:** clone raso traz só a ponta da branch; o SHA antigo não está nela.
- **Lição/ação:** fornecer clone completo via `-DFETCHCONTENT_SOURCE_DIR_ELFIO` — zero edição
  de fonte. (A `main` já corrigiu isso com pin por tag no PR #130.)

### 🟢 Configure verde da baseline
- **Tipo:** 🟢 acerto
- **Evidência:** exit 0 em 702,6 s (a maior parte: download do raylib, ~412 MB);
  as 11 dependências configuraram (ELFIO via override, fmt, toml11, libdwarf, rabbitizer,
  raylib 5.5, ImGui docking, ImGuiColorTextEdit, imgui_club, ImGuiFileDialog, SDL2 2.32.10).
- **Lição/ação:** avisos de depreciação do CMake 4.4.4 são inofensivos com a flag de política.

### 🔴 `ps2xStudio` não compila contra dependências de hoje (drift)
- **Tipo:** 🔴 erro
- **Contexto:** build completa da baseline (Release, paralelo)
- **Evidência:** 4/5 alvos verdes (`ps2_recomp` 1,3 MB, `ps2_analyzer` 0,76 MB,
  `ps2EntryRunner` 1,0 MB, `ps2x_tests` 3,3 MB); Studio falha em `GUI.cpp`/`StyleManager.cpp`.
- **Causa:** dependências **sem pin** (`docking`/`master`) andaram desde abr/2026:
  ImGui renomeou `ImGuiCol_TabActive/Unfocused/UnfocusedActive` (aliases removidos) e o
  ImGuiFileDialog trocou a API C++ (`Display/OpenDialog/IsOk` sumiram).
- **Lição/ação:** nenhuma alteração nossa; Studio preservado intocado, conserto (pin de deps
  ou patch) vira medida própria. O Hub nasce pinado justamente para não herdar esse problema.
- **Bônus verde na mesma build:** `ps2x_tests` → **263 testes, 263 passaram, 0 falhas**.

## 2026-12-05 — Spike do Hub (M0)

### 🔴 `CL.exe` morreu (código -1) compilando o `SDL2_test`
- **Tipo:** 🔴 erro
- **Contexto:** build do spike com paralelismo total, escopo `ALL_BUILD`
- **Evidência:** `error MSB6006: "CL.exe" foi encerrado com o código -1` em `SDL2_test.vcxproj`;
  o mesmo SDL2 já tinha compilado na baseline.
- **Causa:** crash transitório do compilador sob paralelismo total, agravado por compilar um
  alvo auxiliar de que o spike não precisa.
- **Lição/ação:** retrabalho aprovado — **só o alvo `ps2xHub`, 1 job por vez** → BUILD_EXIT=0,
  janela "PS2Recomp Hub" viva, fechamento gracioso. Hipótese confirmada na prática.

### 🟢 Snapshot Git criado (ponto de retorno)
- **Tipo:** 🟢 acerto
- **Evidência:** commit `04ca179`, 163 arquivos; identidade local herdada do Open Barnyad
  (sem identidade global). `.gitignore` ganhou `/build_base/` e `/build_hub/`.
- **Lição/ação:** rollback deixou de depender só do ZIP.

## 2026-12-05 — Integração (E5), idiomas (E6) e shell (F2a)

### 🟢 E5: Hub integrado com `PS2X_BUILD_HUB`, `OFF` reproduz o original
- **Tipo:** 🟢 acerto
- **Evidência:** commit `c901d6d`; build integrado verde linkando `ps2_recomp_lib` +
  `ps2_analyzer_lib` com símbolos reais chamados (`ClampFilenameLength`,
  `isReliableSymbolNameForHeuristics`); configure com `HUB=OFF` sem gerar o projeto.
- **Lição/ação:** integração aditiva de 1 opção + 1 bloco; reverter = 1 arquivo.

### 🟢 E6: sistema de idiomas pt-BR/en
- **Tipo:** 🟢 acerto
- **Evidência:** commit `9db5d33`; menu Idioma com troca imediata, persistência em
  `hub_settings.ini`, fallback pt-BR, fonte `Font_1.ttf` (acentos) copiada ao lado do exe;
  `language=en` semeado foi lido sem erro. Troca pelo clique aguarda confirmação manual.
- **Lição/ação:** strings só por chave — idioma novo no futuro = nova tabela, zero retrabalho.

### 🟢 F2a: shell guiado + Passo 1 + toggle de modos visível
- **Tipo:** 🟢 acerto
- **Evidência:** commit `b33ada8`; 5 passos com estados e motivos, toggle Simples|Avançado no
  topo com tooltip (decisão do usuário: modo padrão Simples; Avançado = superconjunto para
  entender mais), seletor nativo/arrastar-e-soltar com validação da assinatura ELF.
- **Lição/ação:** seletor e toggle visuais aguardam confirmação manual do usuário.

## 2026-12-05 — Disco, monitores e portabilidade

### 🟣 Decisão: um local oficial só — `build_hub\Release`
- **Tipo:** 🟣 decisão
- **Contexto:** havia dois executáveis (spike antigo em `build_hub`, atual em `build_integrated`)
- **Evidência:** commit `773f4cd`; exe verificado (hash idêntico) substituído no oficial;
  `build_offcheck` apagado; árvore do spike removida mantendo só `Release` (185 MB → 3 MB).
- **Lição/ação:** atualizar o oficial **só após verificação**; medir disco antes/depois de cada
  medida; apagar árvore temporária na mesma medida em que é criada. Disco cheio = projeto parado.

### 🔴 Erro meu: `ImClamp` não existe mais no ImGui atual
- **Tipo:** 🔴 erro
- **Contexto:** F2a.1 (janela responsiva) — sidebar proporcional usou `ImClamp`
- **Evidência:** `error C3861: 'ImClamp': identificador não encontrado` (build 1);
  o lançamento seguinte abriu o exe **anterior** — quase um falso verde.
- **Causa:** API removida/renomeada na versão atual do ImGui.
- **Lição/ação:** corrigido para `std::clamp` + `<algorithm>`; recompilado (exit 0) e
  reverificado com o binário novo (tamanho/horário conferidos, não só o título da janela).

### 🟢 F2a.1: janela maximizada e preparada para qualquer monitor
- **Tipo:** 🟢 acerto
- **Evidência:** commit `0953a4a`; `IsZoomed=True` verificado no exe integrado;
  tamanho inicial limitado ao monitor, mínimo 960×600, sidebar proporcional (180–260 px),
  `SDL_WINDOW_ALLOW_HIGHDPI`. **Cópia para o oficial pendente**: o exe estava em uso
  (janela aberta pelo usuário testando) — substituição só quando ele fechar.
- **Lição/ação:** fullscreen exclusivo nunca; maximizado em modo janela serve do notebook
  ao ultrawide, com Alt-Tab funcionando.

### 🔵 Descoberta: "funciona aqui" ≠ "funciona para qualquer um"
- **Tipo:** 🔵 descoberta
- **Contexto:** reflexão do usuário — monitores maiores/menores, GPU RTX 3060, CPU não-Intel
- **Evidência:** Hub usa OpenGL 3.0 core e x64 genérico (sem AVX no código da interface);
  caminhos relativos ao exe; nenhum caminho absoluto do dev no código.
- **Lição/ação (pendências registradas):** empacotamento deve cuidar do runtime MSVC do
  usuário final; caminhos com acento devem usar APIs largas (UTF-8); falha de contexto
  OpenGL merece mensagem visível, não só `stderr`. Não dá para testar todo hardware aqui —
  a defesa é o menor denominador comum moderno.

### 🟣 Decisão: substituição do Studio só com certeza (paridade total)
- **Tipo:** 🟣 decisão
- **Evidência:** `docs/PLANOS/PLANO_02_INTERFACE.md` §8; protocolo em 5 passos (paridade →
  build verde ON/OFF → aceite manual do usuário → sai do build padrão → remoção após v0.1
  estável, em commit reversível).
- **Lição/ação:** até lá, vale a regra geral — nada é removido nem escondido por padrão.

### 🟢 Fork criado e branch `hub` publicada (05/12/2026)
- **Tipo:** 🟢 acerto + 🟣 decisão
- **Contexto:** foco virou preparar o fork no GitHub do usuário (conta `RazielSpectro887`, navegador Brave).
- **Evidência:** fork `RazielSpectro887/PS2Recomp-hub` (`fork: true`, GPL-3.0) verificado via API;
  remotes locais `upstream` (ran-j) e `fork` configurados; branch `hub` criada sobre a tag
  v0.4 (`93e221f`) com **somente** os arquivos do Hub (diff vs. árvore anterior: apenas o
  `register_functions.cpp` do upstream, preservado); commit `7ae4040` enviado com push aceito
  e branch confirmada via API (pai = `93e221f`).
- **Lição/ação:** o nome do fork com `-hub` distingue o nosso fork sem perder o vínculo
  "forked from ran-j/PS2Recomp". A branch `hub` é a linha de desenvolvimento daqui pra frente;
  upgrades do upstream entram por ela (rebase com conflitos mínimos nos arquivos tocados).
  PR ao upstream é convite, não dependência: se o criador não quiser incorporar, o fork segue vivo.

### 🟢 F2b1 análise em thread + marca de autoria (05/12/2026)
- **Tipo:** 🟢 acerto + 🟣 decisão
- **Contexto:** Passo 2 deixou de ser placeholder — `ElfAnalyzer::analyze()` roda em
  `std::async` com captura de `cout/cerr` para o painel de logs (padrão do Studio),
  status atômico e publicação do analisador sob mutex; nada pesado no frame da UI.
- **Evidência:** build integrado exit 0; janela maximizada verificada; smoke do mesmo
  analisador via CLI no ELF do usuário: **exit 0, 11.045 funções extraídas**, 108 skips,
  2 jump tables, TOML de 1.260 linhas gerado. Exe oficial substituído em `build_hub\Release`
  (hash idêntico ao integrado).
- **Autoria:** crédito visível na interface ("Criado por RazielSpectro887 · PS2Recomp Hub" no
  Sobre e na barra de status, pt-BR/en), cabeçalhos de copyright nos arquivos próprios do Hub,
  `NOTICE` na raiz e `docs/AUTORES.md`. Decisão do usuário: usar **só o nome do GitHub**
  (`RazielSpectro887`), que protege a identidade real.
- **Descrição do fork:** texto pronto em `docs/UPSTREAM.md` (About do GitHub) — colar manual
  do usuário na engrenagem do About; README da branch `hub` já abre apresentando o Hub.
- **Lição/ação:** análise manual pela UI confirmada pelo usuário em 05/12/2026 ("a função de análise
  funcionou muito bem"); pendência do
  usuário; a lista de funções no Passo 3 é a próxima medida (F2b2), não foi adiantada aqui.

### 🟢 F2b2 lista de funções no Passo 3 (05/12/2026)
- **Tipo:** 🟢 acerto
- **Contexto:** após a análise manual confirmada pelo usuário, o Passo 3 ganhou a lista real.
- **Evidência:** build integrado exit 0; busca case-insensitive, `ImGuiListClipper` sobre as
  11.045 funções, inspector com endereço/tamanho/instruções e estratégia por função
  (Recompilar/Substituir/Pular/Forçar), chamadores/chamadas só no Avançado; passos 3–5 só
  destravam com análise concluída. Exe oficial substituído (hash idêntico) e janela verificada.
- **Lição/ação:** estratégias ainda só em sessão — gravar no config é a F3. Lista confiada à
  confirmação manual do usuário (clicar/buscar/trocar estratégia).

### 🟢 F3a ajustes + salvar config sem perder o round-trip (05/12/2026)
- **Tipo:** 🟢 acerto (com limitação de upstream registrada)
- **Contexto:** Passo 4 ganhou pasta de saída, CSV opcional, arquivo único e patches (Avançado);
  `SaveHubConfig` gera a base com `generateToml` quando o arquivo não existe, carrega com
  `ConfigManager::loadConfig`, aplica UI + estratégias e salva com `saveConfig`.
- **Evidência:** configure exit 0 (97,6 s), build exit 0, janela maximizada verificada no
  integrado e no oficial (hash idêntico após substituição). Smoke CLI prévio do analyzer:
  11.045 funções, TOML de 1.260 linhas.
- **Descoberta/limitação:** o merge remove entradas de stubs/skip pelo **nome-base** para
  cobrir seletores `nome@0xENDEREÇO` que o `generateToml` emite para nomes duplicados.
  Comentários e a seção `[performance]` não sobrevivem ao save — é o comportamento do
  `ConfigManager` upstream (reescreve pelo toml11), não uma perda do Hub; os campos
  analisáveis (`[patches]`, `[mmio]`, `[jump_tables]`, flags, listas) são preservados.
- **Lição/ação:** conferir manualmente o `config.toml` gerado ao lado do exe após salvar
  com estratégias trocadas; a recompilação em si é a F3b.

### 🟢/🔴 F3b recompilação no Passo 5 — dois erros de compilação nossos, corrigidos (05/12/2026)
- **Tipo:** 🟢 acerto com 🔴 erros de compilação no caminho
- **Contexto:** `StartRecompilation` em thread (mesma trava `busy` da análise), contagem de
  `.cpp` gerados na própria thread, teto de 10 mil linhas no histórico de log.
- **Erros:** (1) `DrawLogs(const)` não podia travar o mutex — assinatura virou não-const;
  (2) argumento padrão repetido na definição — removido da definição. Ambos identificados
  na hora pelo compilador e corrigidos antes de qualquer verificação de janela.
- **Evidência:** build integrado exit 0 após as correções; janela maximizada verificada
  no integrado. Cópia para `build_hub\Release` concluída após o usuário fechar a janela
  (hash idêntico ao integrado, maximizada verificada também no oficial).
- **Lição/ação:** nunca declarar verificado com base em exe antigo — conferir exit do build
  + horário/tamanho do binário (o erro `ImClamp` quase gerou um falso verde assim).

### 🟣 Decisão: a interface só expõe o que o PS2Recomp já faz (05/12/2026)
- **Tipo:** 🟣 decisão reafirmada pelo usuário
- **Regra:** o Hub **não inventa função nem semântica nova**. Cada ação da interface chama a
  API que já existe no upstream — analisar usa `ElfAnalyzer`, salvar usa `ConfigManager`,
  recompilar usa `PS2Recompiler`, diagnostics usa o `ps2_test_lib`. O que criamos é só a
  camada de apresentação: passos guiados, traduções, captura de log e organização em modos.
- **Consequência prática:** se um dado não é exposto por uma API, usamos outra API pública
  existente (ex.: `ElfParser`) em vez de inventar comportamento novo nas bibliotecas.
  Saídas geradas pela UI são as mesmas que os CLIs produziriam com o mesmo `config.toml`.

### 🟢/🔴 F4a Settings — dois erros de enum SDL2 no caminho (05/12/2026)
- **Tipo:** 🟢 acerto com 🔴 erros de compilação nossos
- **Contexto:** janela de configurações (tema/fonte/escala/janela) com persistência estendida
  no `hub_settings.ini` e aplicação na inicialização, antes de criar a janela.
- **Erros:** `SDL_WindowFlags` é enumeração sem `operator|=` nem conversão implícita de `int` —
  dois erros seguidos (C2440/C3861 via overloads do Windows) até trocar por `static_cast` explícito.
  A verificação intermediária abriu o exe **anterior** (build falho) — por isso a regra de só
  declarar verde com exit 0 + horário do binário conferido foi reforçada.
- **Evidência:** build exit 0; ini semeado com 8 chaves (tema claro, fonte 22, escala 1,25,
  maximizado) lido sem erro e preservado; janela maximizada; exe oficial substituído (hash igual).
  Sliders/cor pela UI aguardam confirmação manual.
- **Lição/ação:** flags SDL calculadas são `static_cast<SDL_WindowFlags>(...)` sempre.

### 🟣 Princípio maior: acessível em poucos minutos (05/12/2026)
- **Tipo:** 🟣 decisão reafirmada pelo usuário
- **Regra:** o programa não pode ser uma ferramenta complicada que só algumas pessoas (ou o
  próprio autor) sabem operar. A régua de qualidade é **tempo-para-o-primeiro-sucesso**:
  uma pessoa que nunca viu o PS2Recomp abre o Hub, estuda o caminho guiado por poucos
  minutos e já consegue usar — escolher o jogo, analisar, ajustar e recompilar — sem
  terminal, sem decorar flags e sem ajuda externa.
- **Consequências:** modo Simples por padrão; linguagem de gente; estado e próximo passo
  sempre visíveis; erro sempre com causa + correção; diagnóstico disponível nos dois modos;
  tutorial/glossário no Avançado; pt-BR padrão com en completo.

### 🟢 F4b Diagnostics liberado nos dois modos (05/12/2026)
- **Tipo:** 🟢 acerto + 🟣 decisão de visibilidade
- **Contexto:** o diagnóstico nasceu só no Avançado; o usuário corrigiu no ato — diagnosticar
  é bússola de quem está começando, não luxo de quem já sabe.
- **Evidência:** `ps2_test_lib` ligado ao Hub (13 suítes registradas, contra 2 do Studio),
  execução em thread com a mesma trava `busy`, ANSI removido na captura de log; build
  integrado exit 0 (Test/Runtime religados reaproveitando o clone do raylib da baseline,
  sem novo download de 412 MB); janela verificada e exe oficial substituído (hash igual).
- **Lição/ação:** visibilidade de ferramenta de orientação não segue o modo — segue a
  necessidade. Confirmação manual: a 1ª rodada na UI deu 1 falha; repetido o CLI nas duas
  árvores (5 execuções, 263/263 em todas) e nova rodada na UI deu **0 falhas** — classificado
  como falha pontual **não isolada** (hipóteses: race/flake de timing do próprio teste ou
  estado de primeira execução; a UI estava ociosa, sem jobs rodando), sem alteração de código.
  A captura do nome do teste falho entra na próxima medida para uma reocorrência ser identificável.

### 🟢 F4b.1 nome do teste falho visível no painel (05/12/2026)
- **Tipo:** 🟢 acerto (com 🔴 de edição pego na revisão)
- **Contexto:** lição da falha pontual não isolada — sem o nome do teste, toda explicação é hipótese.
- **Evidência:** a thread de diagnóstico agora varre o log da rodada (a partir do índice inicial),
  extrai `[Run]`/`[Failed]` + motivo seguinte e guarda em `diagFailures`; as Configurações listam
  os nomes sob o resultado. Build exit 0, janela maximizada, oficial substituído (hash igual).
- **🔴 Erro de edição pego na revisão:** o encaixe inicial duplicou um bloco `catch` dentro da
  função — detectado lendo a função **antes** de compilar e corrigido na hora; nenhum binário
  quebrado chegou a ser gerado por esse trecho.
- **Lição/ação:** após editar função longa com blocos try/catch, reler o trecho inteiro antes
  de compilar; e falha sem nome não se explica — se captura.

### 🟢 Tutorial do modo Avançado (05/12/2026)
- **Tipo:** 🟢 acerto
- **Contexto:** decisão do usuário — quem abre o Avançado pela primeira vez não pode se perder;
  e o princípio maior: simples na superfície, explicativo sob demanda, para entender em minutos.
- **Evidência:** build exit 0; boas-vindas na primeira ativação (e na abertura se já estiver em
  Avançado sem ter visto), botão Entendi persiste `advancedTour=1`; tooltips em estratégia,
  patches e diagnóstico; Glossário acessível no menu Ajuda. Janela maximizada verificada e
  exe oficial substituído (hash igual).
- **Lição/ação:** confirmação visual (abrir o Avançado e ver a boas-vindas) é manual do usuário.

### 🟢 F4c config avançado + estética tecnológica do Avançado (05/12/2026)
- **Tipo:** 🟢 acerto + 🟣 decisões de estética do usuário
- **Contexto:** retomada após pausa para teste do usuário. Passo 4 (Avançado) ganhou tabelas de
  patches/mmio sobre o `RecompilerConfig` (carrega/salva via `ConfigManager`, preservando o resto)
  e editor TOML cru; o Avançado também ganhou identidade visual própria.
- **Decisões aplicadas:** estética tecnológica **discreta** (não gritante) — fundo
  azul-petróleo + ciano nos destaques sobre tema escuro; no tema **Claro**, só os destaques mudam
  e a base clara é respeitada (o usuário escolhe Escuro/Claro/Personalizado nos dois modos);
  botão de modo não muda de lugar nem de função — só a aparência ao redor; FPS sai do Simples
  e fica só no Avançado (era resto do spike, não função do PS2Recomp).
- **Evidência:** builds exit 0 (F4c + ajuste do tema Claro); janela maximizada verificada;
  exe oficial substituído com hash idêntico nas duas rodadas. Jump tables seguem somente
  leitura nesta etapa (contagem exibida, preservação via save estruturado).
- **Lição/ação:** confirmação visual (alternar Avançado nos temas Claro/Escuro) é manual do usuário.

### 🟣/🟢 F4d CSV do Ghidra em Configurações — função intocável, melhorada (05/12/2026)
- **Tipo:** 🟣 decisão + 🟢 acerto
- **Contexto:** o usuário determinou que o mapa CSV é função **já existente** no PS2Recomp,
  não pode ser removida de jeito nenhum e deve ser **melhorada** no nosso projeto, porque é
  ela que mapeia e forma a recompilação; e pediu a função morando em Configurações.
- **Evidência:** seção nas Configurações (caminho, escolher, limpar, aplicar) nos dois modos;
  aplicar chama o `ElfAnalyzer::importGhidraMap` existente (renomeia por endereço, acrescenta
  novas, reflete na lista do Passo 3); o Passo 4 virou resumo + atalho; o caminho continua
  indo ao config (`ghidra_output`) para o `ElfParser::loadGhidraFunctionMap` da recompilação.
  Build exit 0, janela maximizada verificada no integrado; cópia oficial pendente (exe em uso).
- **Lição/ação:** regra reafirmada — função do upstream se expõe e se melhora a experiência em
  volta dela; nunca se remove nem se substitui a semântica dela.

### 🟢 F5a pacote local de distribuição testado (05/12/2026)
- **Tipo:** 🟢 acerto
- **Contexto:** antes de qualquer lançamento, provar que o Hub abre como produto isolado —
  só os arquivos da pasta, sem árvore de build por perto.
- **Evidência:** `build_hub\dist\PS2RecompHub-v0.0.1-win64` com 6 arquivos / 6,67 MB
  (exe 4,3 MB com libs estáticas, SDL2.dll, Font_1.ttf, LICENSE, NOTICE, README.txt);
  abertura maximizada verificada a partir da pasta. `dumpbin /dependents`: além das DLLs do
  Windows e da `SDL2.dll`, só o runtime MSVC dinâmico — alvo direto do link estático (F5b).
- **Lição/ação:** pacote pequeno é consequência do desenho (libs estáticas + 1 DLL);
  a pasta `dist` é descartável e ignorada — o que vale é o procedimento reproduzível da F5b.

### 🔴→🟢 F5b runtime estático: o libdwarf tinha a própria chave (05/12/2026)
- **Tipo:** 🔴 erro de build, corrigido; 🟢 pacote sem redistribuível
- **Contexto:** build de distribuição com `CMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded` global.
- **Evidência (erro):** link falhou com 10 erros, todos `__imp_strdup`/`__imp_getcwd` do
  `dwarf.lib`/`OLDNAMES.lib` na reta final — 447 MB de árvore montada para nada.
- **Causa raiz:** o CMake do libdwarf **ignora** a variável global quando sua própria cache
  `LIBDWARF_CRT` (padrão `MD`) manda compilar como DLL CRT; os objetos ficaram MD num exe MT.
- **Correção:** reconfigurar com `-DLIBDWARF_CRT=MT` (knob suportado pelo próprio upstream,
  zero patch). Rebuild exit 0; `dumpbin /dependents` do exe **e** da `SDL2.dll` sem nenhum
  `MSVCP140`/`VCRUNTIME140*`/api-ms CRT; pacote de 7,02 MB abre isolado e maximizado;
  árvore `build_dist` apagada ao final.
- **Lição/ação:** “global” no CMake pode ser furado por subprojeto com cache própria —
  em pacotamento, conferir o `dumpbin` e não pressupor que a flag pegou em tudo.

### 🟢 F4e Hex + Preview de código no Passo 3 (05/12/2026)
- **Tipo:** 🟢 acerto
- **Contexto:** paridade com o Workspace do Studio — faltavam a visão Hex e o preview de C++.
- **Evidência:** build integrado exit 0; Hex obtém os bytes por **seção do ELF** (`ElfParser`,
  endereço virtual → dados da seção) com fallback para a imagem bruta — sem assumir que
  endereço virtual =offset no arquivo; Preview localiza o `.cpp` real pelo padrão
  `<nome>_0x<hex>.cpp` do `getOutputPath` upstream e só aparece após recompilação concluída.
  Janela maximizada verificada e exe oficial substituído (hash idêntico).
- **Lição/ação:** confirmação visual (clicar numa função e abrir as abas Hex/Código após
  recompilar) é manual do usuário; jump tables seguem somente leitura por desenho da etapa.

### 🔴→🟢 F5c script de pacote reproduzível + lição do BOM (05/12/2026)
- **Tipo:** 🔴 erro de codificação na 1ª execução; 🟢 pacote final verde
- **Contexto:** transformar o empacotamento manual da F5b em script versionado
  (`scripts/build-dist.ps1`): configure /MT + `LIBDWARF_CRT=MT`, build serial, gate por
  `dumpbin`, montagem da `dist` e limpeza da árvore temporária.
- **Erro:** na 1ª execução o Windows PowerShell 5.1 leu o `.ps1` sem BOM como ANSI, os acentos
  viraram bytes inválidos e o parser morreu na string "concluído" — **antes** de qualquer build.
- **Correção:** converter o script para UTF-8 **com BOM** (`EF BB BF` verificado); a 2ª execução
  foi ponta a ponta verde (configure 560,9 s com downloads SDL/fmt/dwarf/etc, build exit 0,
  dumpbin sem MSVC, pacote de 7,04 MB, `build_dist` apagada liberando ~450 MB).
- **Lição/ação:** script `.ps1` destinado ao PS 5.1 leva BOM UTF-8 ou fica só-ASCII — sempre.
  E empacotamento só é oficial quando o procedimento está no repo, não na memória de quem rodou.

### 🟢 F4f polish final de paridade (05/12/2026)
- **Tipo:** 🟢 acerto
- **Contexto:** últimos itens pequenos do inventário do Studio que faltavam no Hub.
- **Evidência:** build integrado exit 0; logs com Copiar tudo (junta as linhas visíveis) e
  Limpar (sob mutex, zera o histórico capturado); jump tables listadas somente leitura a partir
  do `RecompilerConfig` carregado (`0x… · registrador base · entradas`, traduzido).
  Janela maximizada verificada e exe oficial substituído (hash igual).
- **Lição/ação:** com Hex, Preview, Diagnostics 13 suítes, Settings, CSV, TOML cru e tabelas
  no lugar, o Hub cobre o inventário do Studio — a substituição dele segue o protocolo do
  PLANO_02 §8 (paridade + aceite do usuário), não um clique nosso.

### 🟢 F5d pacote v0.1.0 gerado e etiquetado (05/12/2026)
- **Tipo:** 🟢 acerto
- **Contexto:** com F4 completa (config avançada, CSV, diagnostics, settings, tutorial, Hex/Preview),
  carimbo da primeira versão de lançamento foi preparado — sem declarar consolidado antes do
  teste manual de fluxo completo (recompilar pela UI) pelo usuário.
- **Evidência:** script exit 0 ponta a ponta (configure 1321,8 s com downloads SDL/fmt/dwarf/etc,
  build serial exit 0, gate dumpbin sem MSVC, pacote 7,04 MB, árvore temporária apagada);
  abertura maximizada verificada da pasta isolada; zip de 3.003.720 bytes; pasta 0.0.1 aposentada.
- **Lição/ação:** tag `v0.1.0` aponta o commit exato do pacote; qualquer correção pós-teste
  manual gera `v0.1.1` — nunca se regrava uma tag publicada em silêncio.

### 🔴→🟢 Artes de divulgação via código após falha do gerador (05/12/2026)
- **Tipo:** 🔴 falha de serviço externo; 🟢 contorno original em código
- **Contexto:** pedidas 3 artes ao gerador de imagens — os 3 jobs foram recusados com
  `Invalid credential` (o único modelo de imagem do provedor é o que falhou; nenhuma
  alternativa de provedor próprio existe para trocar sem nova credencial).
- **Correção:** artes desenhadas em código (`scripts/gerar-artes.py`, Pillow, semente fixa) em
  `assets/divulgacao/`: banner amplo com título/versão, capa de release e minimalista —
  celeiro em circuitos + engrenagens na paleta azul-petróleo/ciano do Avançado, texto correto
  inclusive acentos, zero sprite/logo de terceiros. Conferência visual das três aprovada.
- **Lição/ação:** arte de divulgação não pode depender de serviço com credencial alheia;
  gerador versionado no repo reproduz as imagens (e permite ajustar) a qualquer momento.

### 🟢 Arte v2 "a interface que faltava" (05/12/2026)
- **Tipo:** 🟢 acerto (revisão visual a pedido do usuário)
- **Contexto:** a arte-1 aprovado na estética, mas o usuário pediu conexão maior com a proposta —
  dar interface a algo que originalmente não tinha.
- **Evidência:** nova `arte-1b-interface.png` gerada pelo mesmo script: terminal de código bruto
  à esquerda, setas de fluxo ao centro e a janela do Hub com os 5 passos à direita, celeiro ao
  fundo; conferência visual aprovada. Cópia em Downloads para escolha do usuário.
  **Escolhida pelo usuário como uma das artes oficiais do projeto** — embedada no topo do
  README da branch `hub`.
- **Lição/ação:** arte de divulgação boa conta a proposta em 2 segundos — antes/depois fala mais
  que engrenagem sozinha.

### 🟢 Release v0.1.0 publicada no fork (05/12/2026)
- **Tipo:** 🟢 acerto
- **Evidência:** API do GitHub confirma release pública (não rascunho, não prerelease) da tag
  `v0.1.0` em `RazielSpectro887/PS2Recomp-hub`, asset `PS2RecompHub-v0.1.0-win64.zip`
  (3.003.720 bytes, sha256:07150f8c…), título "PS2Recomp Hub v0.1.0." e corpo com as notas
  bilíngues preparadas. Descrição do About também aplicada ("Fork of PS2Recomp adding
  PS2Recomp Hub — … By RazielSpectro887."). Tópicos do repo ainda vazios (opcional).
- **Lição/ação:** o ciclo completo fechou — código (branch `hub`), pacote estático reproduzível
  e arte oficial públicos. Próximos consumos naturais: teste do fluxo completo a partir do zip
  baixado em pasta limpa e, se fizer sentido, branch padrão do fork = `hub` para a visita cair
  direto na apresentação do Hub.

### 🟣 Princípio: versão boa lançada é piso, não teto (05/12/2026)
- **Tipo:** 🟣 decisão do usuário
- **Regra:** com uma base funcionando e lançada no GitHub (v0.1.0), o trabalho continua —
  melhorar, corrigir bugs e deixar o programa cada vez melhor, sem nunca parar no mesmo lugar.
  O que está bom pode ficar melhor. Cada release é uma base provada para a próxima, nunca um ponto final.

### 🟢 F6a polish de paridade rumo à v0.1.1 (05/12/2026)
- **Tipo:** 🟢 acerto (primeira medida pós-v0.1.0)
- **Contexto:** versão boa lançada é piso, não teto — polish nos três pontos que faltavam:
  salvar log, detalhar jump tables e escolher a fonte.
- **Evidência:** build integrado exit 0; ambas as fontes copiadas no pós-build (874 KB + 335 KB);
  janela maximizada verificada; exe + `Font_2.ttf` substituídos no oficial por cópia com hash do exe conferido no passo anterior ao commit.
- **Lição/ação:** confirmação manual pendente: salvar um log, alternar a fonte nas Configurações
  e conferir as entradas das jump tables no Passo 4 Avançado. A v0.1.1 só é etiquetada quando
  o pacote final for remontado pelo script com este código.

### 🟣 Objetivo permanente: paridade total explicada (05/12/2026)
- **Tipo:** 🟣 decisão do usuário
- **Regra:** continuar descobrindo o que existe no projeto original e implementando na
  interface até **todas** as funções serem reconhecidas na nova interface — nada do projeto
  original escondido. Cada função exposta é explicada (modo, tooltip, glossário) de forma
  que outras pessoas consigam recompilar jogos de PS2 no primeiro contato.
- **Métrica:** inventário em `docs/FUNCIONALIDADES.md` sem item "oculto/sem acesso";
  lacunas conhecidas são registradas como pendência nomeada (ex.: edição de jump tables),
  nunca como silêncio.

### 🟢 F6b pacote v0.1.1 gerado e etiquetado (05/12/2026)
- **Tipo:** 🟢 acerto
- **Contexto:** primeiro patch pós-lançamento — polish F6a (log salvável, jump tables detalhadas,
  fonte selecionável) embalado como v0.1.1 pelo script reproduzível, sem declarar tarefa manual completa.
- **Evidência:** script exit 0 de ponta a ponta (configure 610,8 s reaproveitando clones da
  baseline, build serial exit 0, gate dumpbin sem MSVC, pacote 7,36 MB, árvore temporária apagada);
  abertura maximizada verificada da pasta isolada; zip de 3.202.390 bytes copiado para Downloads;
  pasta/zip da v0.1.0 aposentados; exe oficial substituído pela build estática verificada.
- **Lição/ação:** patch só vira Release depois do teste manual do fluxo completo a partir do
  pacote baixado — a tag `v0.1.1` aponta o código exato do zip, então qualquer correção pós-teste
  manual será `v0.1.2`, nunca regravo em silêncio.

### 🟢/🔴 v0.1.2 em andamento: jump tables editáveis + backup automático (05/12/2026)
- **Tipo:** 🟢 acerto com 🔴 aviso de formato corrigido no caminho
- **Contexto:** marco fixado da v0.1.2 (editar jump tables) + garantia pedida pelo usuário
  (backup antes de sobrescrever), sem consumir unidade de versão própria.
- **Evidência:** editor de tabelas/entradas no Passo 4 (add/remove, índice→destino) com
  load/save via `ConfigManager` preservando o restante; `BackupConfigFile` chamado nos três
  salvamentos (estruturado, tabelas, TOML cru) com rotação de 5 em `backups/`; build exit 0 e
  **zero avisos C4477** após cast para `size_t` nos dois `snprintf` de índice; oficial substituído.
- **🔴 Aviso registrado:** `%zu` com `uint32_t` gerou C4477 em dois pontos — corrigido com cast
  explícito; build final limpo conferido por contagem de avisos no log, não só por exit 0.
- **Lição/ação:** confirmação manual pendente: editar uma entrada, salvar tabelas, conferir
  `backups/` e o valor no `config.toml` relido. Bump para 0.1.2 só no empacotamento final.

### 🟢/🔴 Idiomas pt-PT/es (melhoria pequena na v0.1.2) + erro de qualificação corrigido (05/12/2026)
- **Tipo:** 🟢 acerto com 🔴 erro de compilação no caminho
- **Contexto:** decisão do usuário — antes de novas funções, mais acessibilidade linguística;
  classificado como **melhoria pequena opcional** (não consome unidade de versão, PLANO_03 regra 5).
- **Erro:** retorno de `LanguageOfCode` qualificado como `LanguageManager::Language` (o enum vive
  no namespace, não na classe) — C2039 na primeira compilação; corrigido e recompilado limpo.
- **Evidência:** overlays pt-PT (diferenças lexicais: ficheiro/guardar/Definições/Pesquisar) e es
  (tabela completa) sobre a base pt-BR/en provada, com fallback pt-BR por chave; menus e combo de
  Settings generalizados para 4 idiomas; `language=es` semeado lido sem erro (janela maximizada).
- **Lição/ação:** chinês é a medida seguinte **com fonte CJK mesclada** — sem glifo, tradução é teatro.
  Cópia oficial desta etapa pendente de fechar a janela em uso.

### 🟢 Chinês simplificado com fonte CJK mesclada (05/12/2026)
- **Tipo:** 🟢 acerto (melhoria pequena na v0.1.2, sem unidade própria)
- **Contexto:** pedido do usuário — mais idiomas antes de novas funções; e a regra de que
  tradução sem glifo é teatro: chinês exigiu fonte, não só tabela.
- **Evidência:** overlay zh-CN completo (todas as chaves, formatos `%zu/%s/%d` preservados);
  `LoadHubFonts` carrega a fonte escolhida e **mescla** a CJK do Windows
  (`msyh.ttc`/`simsun.ttc`, faixas CJK explícitas no atlas) na inicialização e na reconstrução
  por troca de fonte/tamanho; build exit 0 e janela maximizada com `language=zh-CN` semeado.
- **Lição/ação:** confirmação visual dos glifos feita pelo usuário em 05/12/2026 —
  pacote de idiomas (pt-PT/es/zh + etiquetas) aprovado: "funcionou muito bem".
  Idioma novo daqui pra frente = overlay + (se preciso) faixa de glifos — a estrutura já suporta.
  Nomes dos idiomas no menu: os quatro em alfabeto latino são **fixos na forma nativa**
  (Português (Brasil), Português (Portugal), English, Español) em qualquer idioma selecionado;
  o item chinês mostra o **indicativo traduzido + nativo** ("Chinês Simplificado (简体中文)" em
  pt, ≈ em en/es, só 简体中文 em zh) — padrão que o japonês seguirá ao entrar. Incluída a
  correção da entrada `lang_zh` da tabela chinesa, que uma edição cruzada havia trocado pelo
  texto em espanhol (visto na captura do usuário).

### 🟢 Japonês (melhoria pequena na v0.1.2) (05/12/2026)
- **Tipo:** 🟢 acerto
- **Contexto:** decisão do usuário — japonês segue o **mesmo padrão do chinês** (indicativo
  traduzido no idioma atual + nativo, ex.: `Japonês (日本語)`); coreano fica como próxima
  melhoria pequena no mesmo padrão, e "mandarim" já é a escrita do nosso `zh-CN` atual
  (variante tradicional só se um dia houver demanda registrada).
- **Evidência:** overlay ja completo sobre a base pt-BR/en; com o idioma japonês ativo a fonte
  **Yu Gothic** é mesclada primeiro (depois YaHei/SimSun), faixas CJK já incluíam kana (30xx);
  build exit 0 e captura de tela em japonês conferida (kanji+kana legíveis, sem tofu).
- **Lição/ação:** padrão de idioma não-latino fechado em dois casos (zh/ja): indicativo+nativo
  no menu, fonte CJK do sistema mesclada, fallback pt-BR por chave.

### 🟢 Detecção do idioma do computador na primeira execução (05/12/2026)
- **Tipo:** 🟢 acerto (melhoria pequena na v0.1.2, sem unidade própria)
- **Contexto:** decisão do usuário — o programa identifica o idioma da máquina da pessoa:
  computador em inglês abre em inglês, em português volta ao português, e assim por diante,
  para termos um controle melhor da experiência de primeira abertura.
- **Evidência:** `DetectOsLanguage` via `GetUserDefaultUILanguage` (distingue pt-BR `0x0816` de
  pt-PT `0x0416`; es/ja/zh mapeados; coreano e demais sem tabela caem para inglês) aplicada
  **só** quando não há chave `language=` salva; build exit 0; lançamento sem ini abre maximizado
  e **não cria** o arquivo (detecção é em memória até o usuário trocar explicitamente).
- **Lição/ação:** preferência explícita do usuário sempre vence a do sistema; coreano, ao entrar,
  sai do fallback inglês automaticamente pelo mesmo caminho.

### 🟢 CSV do Ghidra também no Passo 2 (05/12/2026)
- **Tipo:** 🟢 acerto (melhoria pequena dentro da v0.1.2)
- **Contexto:** decisão do usuário — o mapa faz parte da análise, então o campo mora também na
  Etapa 2, sincronizado com as Configurações (mesmo `ghidraBuffer`).
- **Evidência:** escolher o CSV antes de analisar aplica o `importGhidraMap` ainda na thread de
  análise, antes de publicar o analisador (lista já nasce nomeada, sem corrida com a UI);
  pós-análise, o botão Aplicar do Passo 2 usa o mesmo helper das Configurações. Build exit 0 e
  janela maximizada verificadas no integrado; cópia oficial pendente (exe em uso no teste do usuário).
- **Lição/ação:** melhorar a experiência em volta da função existente inclui colocá-la no passo
  do fluxo onde ela acontece naturalmente — não só na tela de configurações.

### 🟣 Regra de co-localização: funções que se complementam ficam juntas (05/12/2026)
- **Tipo:** 🟣 decisão do usuário
- **Regra:** quando duas funções se complementam, elas devem estar **no mesmo lugar** na interface —
  o CSV mora nas Configurações (gestão) **e** no Passo 2 (onde a análise acontece), sincronizado
  pelo mesmo estado; diagnosticar fica junto das configurações do sistema nos dois modos.
  Espalhar função complementar para longe do seu par é fricção para quem está aprendendo.

### 🟢 Pacote v0.1.2 gerado pelo script (05/12/2026)
- **Tipo:** 🟢 acerto
- **Evidência:** bump para 0.1.2 no CMake (fonte única); `scripts/build-dist.ps1` ponta a ponta
  verde (configure 610,8 s reaproveitando clones, build exit 0, gate dumpbin sem MSVC,
  pacote de 7,43 MB com as duas fontes, árvore temporária apagada); abertura maximizada da
  pasta isolada verificada; zip de 3.233.044 bytes copiado para Downloads (tamanho conferido);
  dist/zip da v0.1.1 aposentados; exe oficial substituído pela
  build estática verificada.
- **Lição/ação:** o pacote da v0.1.2 carrega jump tables editáveis, backup, 6 idiomas com
  detecção do SO e etiquetas corrigidas — mas a confirmação manual do editar-jump-tables +
  salvar/fluxo completo pelo usuário continua sendo a porteira do upload do Release.

### 🟢 CSV do Ghidra múltiplo: lista ordenada + mescla no config (v0.1.3) (06/12/2026)
- **Tipo:** 🟢 acerto (marco nomeado v0.1.3 do PLANO_03)
- **Contexto:** decisão do usuário — o `ghidra_output` do upstream aceita um só arquivo
  (`ElfParser::loadGhidraFunctionMap` limpa o mapa anterior), então a regra explícita é:
  com 1 CSV o config guarda o caminho dele (comportamento atual intacto); com 2+ o Hub gera
  `hub_ghidra_merged.csv` ao lado do `config.toml` (dedup pelo endereço inicial, **o último
  arquivo vence**) e aponta o config para ele. Na análise, `importGhidraMap` é cumulativo
  por endereço, então aplicar a lista em ordem usa a mesma regra.
- **Evidência:** `ghidraBuffer` virou a lista `csvPaths` com helpers de adicionar/remover;
  widget compartilhado `DrawGhidraCsvControls` no Passo 2 e nas Configurações (mesmo estado,
  regra de co-localização), com status por arquivo (vermelho quando não encontrado), botão X,
  contagem e nota de prioridade; `ResolveGhidraOutputForConfig`/`WriteMergedGhidraCsv` no
  salvamento (falha na mescla aborta o save com erro explicado); chaves novas nas 6 línguas.
  Build integrado exit 0 (`--parallel 1`), janela maximizada verificada no integrado e na
  cópia oficial (hash idêntico), nenhum `ghidraBuffer` restante. **Teste manual do usuário
  com 2 CSVs (lista → análise → salvar → merged conferido): passou tudo.**
- **Lição/ação:** limitação do upstream vira regra visível na tela (`csv_note`), nunca
  promessa escondida — e com 1 arquivo nada muda para quem já usava.

### 🟢 Pacote v0.1.3 gerado pelo script (06/12/2026)
- **Tipo:** 🟢 acerto
- **Evidência:** bump para 0.1.3 no CMake (fonte única); `scripts/build-dist.ps1` ponta a
  ponta verde (configure 670,9 s reaproveitando clones, build serial exit 0, gate dumpbin
  sem MSVCP/VCRUNTIME — só SDL2 + DLLs do Windows — pacote de 7,44 MB com as duas fontes,
  árvore `build_dist` apagada); abertura maximizada da pasta isolada verificada; zip de
  3.238.904 bytes copiado para Downloads (hash conferido); dist/zip da v0.1.2 aposentados;
  exe oficial substituído pela build estática verificada (maximizada, fechamento limpo).
- **Lição/ação:** o marco v0.1.3 fecha o CSV completo — lista no Passo 2 e nas
  Configurações, mescla explícita no config — sem tocar em nenhuma função do upstream.

### 🟢 Release v0.1.3 publicado pelo usuário (06/12/2026)
- **Tipo:** 🟢 confirmação
- **Evidência:** usuário enviou a atualização (asset `PS2RecompHub-v0.1.3-win64.zip` no
  Release do fork, notas de `docs/RELEASES/v0.1.3.md` no modelo padrão). Marco v0.1.3
  encerrado; próximo da escada: v0.1.4 (editor TOML com destaque + validação).

### 🟣 Publicações no GitHub espaçadas: próximo Release só na v0.1.9 (06/12/2026)
- **Tipo:** 🟣 decisão do usuário
- **Regra:** não publicar Release a cada marco — segurar as atualizações públicas até haver
  ganho real acumulado. O projeto continua recebendo os números da escada internamente
  (v0.1.4, v0.1.5…), com commits de desenvolvimento na branch `hub`, mas **sem Release,
  sem tag de versão e sem pacote** até a **v0.1.9**, quando a mudança acumulada (editor
  TOML, Build & Run, upgrade do upstream, CI…) for grande de verdade.
- **Efeito prático:** os marcos v0.1.4–v0.1.8 não têm empacotamento próprio; o
  `build-dist` e as notas em `docs/RELEASES/` voltam só na v0.1.9 — salvo decisão expressa
  em contrário do usuário.

### 🟢 Validação de sintaxe do editor TOML ao vivo (v0.1.4, medida 1) (06/12/2026)
- **Tipo:** 🟢 acerto
- **Contexto:** `SaveTomlRaw` gravava o texto cru sem nenhuma checagem — um erro de
  sintaxe só aparecia depois, na recompilação. O Studio não tem componente de editor
  reutilizável (nada de TextEditor/`InputTextMultiline` na árvore dele), então a
  validação usa a API que já existe: o mesmo parser toml11 do `ConfigManager`
  (exposto `PUBLIC` pela `ps2_recomp_lib`, sem tocar no upstream nem no CMake).
- **Evidência:** `ValidateTomlBuffer` roda a cada edição e na abertura do editor;
  erro de sintaxe em vermelho logo abaixo do editor (primeira linha do erro do
  parser, com a posição) e botão **Salvar texto** desabilitado com dica ao passar
  o mouse; o salvamento em si revalida antes do backup/escrita e aborta se inválido.
  Build exit 0 e **teste manual do usuário passou tudo** (válido em verde → quebrar
  a sintaxe → erro + bloqueio → corrigir → salvar). Chaves novas nas 6 línguas.
- **Lição/ação:** validar na camada de apresentação com o parser que o original já
  usa — erro explicado na hora, arquivo nunca gravado inválido. O **destaque visual**
  de sintaxe é a medida 2 da v0.1.4.

### 🟢 Ícone próprio do Hub no executável e na barra de tarefas (06/12/2026)
- **Tipo:** 🟢 acerto (decisão do usuário: o original não tem ícone, o Hub terá o seu)
- **Evidência:** arte 100% original gerada em código (`scripts/gerar-icone.py`,
  Pillow — controle ciano sobre azul-petróleo, legível em 16px) em
  `assets/ps2xhub.ico` (8 tamanhos); preview aprovado pelo usuário. Integração:
  recurso `ps2xHub.rc` + `target_sources` WIN32 no CMake e `WM_SETICON` na janela
  SDL. Build exit 0; botão da barra de tarefas com o ícone conferido por captura
  no integrado **e** no oficial (hash idêntico após a cópia); maximizado/fechamento
  limpo verificados.
- **Lição/ação:** identidade própria também é paridade — o original não tinha, então
  nada foi removido; o Hub ganha o ícone sem tocar em nenhuma função do upstream.

### 🟢 Barra de progresso funcional da análise (06/12/2026)
- **Tipo:** 🟢 acerto (pedido do usuário)
- **Contexto:** a barra do Passo 2 era uma animação senoidal que subia e descia sem
  relação com o processo. O `ElfAnalyzer` não expõe callback de progresso, mas imprime
  no log o início de cada fase interna — e o Hub já captura esse log em tempo real.
- **Evidência:** `UpdateAnalysisProgress` acompanha as linhas novas do log e sobe a
  fração por fase (parse 8% → dados 15% → patches 30% → fluxo 42% → jump tables 62%
  → performance 70% → recursivas 76% → registradores 82% → assinaturas 89% →
  otimização 94% → concluída 98%), com a porcentagem dentro da barra; monotônica,
  nunca desce, e estaciona dentro de fase longa (não inventa andamento). Zero toque
  no upstream. Build exit 0, maximizada verificada, cópia oficial por hash.
  **Teste manual breve do usuário: aprovada** ("indica que realmente está tendo
  progresso").
- **Lição/ação:** progresso honesto se deriva dos sinais que o programa já emite;
  animação decorativa que vai e volta só confunde quem está aprendendo.

### 🟢 Inspector avançado da função + explicação do papel do Passo 3 (06/12/2026)
- **Tipo:** 🟢 acerto (primeira parte do "Avançado de verdade" — só dados que o
  analisador já produz, nada inventado)
- **Contexto:** o próprio usuário desenvolveu a dúvida de quem vai usar: o Passo 3 é
  só para ver detalhes e ajustar a estratégia de cada função (a recompilação, no
  Passo 5, é sempre do projeto inteiro pelo config salvo). Botões de "selecionar
  todas" chegaram a ser implementados e foram **removidos por completo** (código e
  traduções, zero referências) antes de qualquer build oficial — no lugar deles
  entra só uma explicação breve no topo da tela.
- **Evidência:** texto explicativo no topo do Passo 3 nas 6 línguas; no Avançado, a
  aba Detalhes lista **chamadores e chamados por nome + endereço** (cache por
  seleção) e a contagem de flags das instruções já decodificadas (chamadas,
  saltos/desvios, MMI, VU, MMIO, delay slots). Simples inalterado. Build exit 0,
  maximizada verificada, oficial por hash. **Teste manual do usuário: passou tudo.**
- **Lição/ação:** quando a dúvida é conceitual, uma explicação na tela resolve
  melhor que feature nova; e o Avançado cresce expondo o que o original já produz —
  sem hex editável, sem chaves novas, sem comportamento inventado.

### 🟢 Inspector avançado A2: aba de instruções decodificadas (06/12/2026)
- **Tipo:** 🟢 acerto (segunda parte do "Avançado de verdade")
- **Evidência:** só no Avançado, o inspector do Passo 3 ganhou a aba **Instruções**
  entre Detalhes e Hex: `ImGuiListClipper` sobre as instruções já decodificadas pelo
  analisador (`endereço + disassembly + marcas CALL/JMP/BR/RET/MMI/VU/MMIO/DS`), em
  caixa rolável. No Simples a aba nem existe. Build exit 0, maximizada verificada,
  oficial por hash. **Teste manual do usuário: passou tudo.**
- **Lição/ação:** dado que o original já produz (decodificação) vira tela só por
  apresentação — nenhuma instrução é re-decodificada nem reinterpretada pelo Hub.

### 🔴 Diagnóstico: falha no teste de semáforo é corrida do teste upstream (06/12/2026)
- **Tipo:** 🔴 investigação (não é regressão do Hub)
- **Evidência:** usuário rodou o Diagnóstico no Hub → 1 falha ("Semaphore
  poll/signal remains stable under host-thread contention"). Reprodutível no CLI:
  `ps2x_tests.exe` 3 rodadas = **262/263**, mesma asserção — *"contended SignalSema
  should observe successful releases"* (`signalOkCount == 0`).
- **Causa raiz:** `SignalSema` (ps2xRuntime/Sync.cpp) retorna `KE_SEMA_OVF` quando
  `count >= maxCount`; o teste cria semáforo com max=1/init=1 e dispara poller e
  signaler com 64 tentativas cada, **sem retry nem yield**. Se o signaler escalona
  primeiro, queima as 64 tentativas com overflow antes de o poller consumir —
  zero sucessos por corrida de escalonamento, não por defeito do runtime. O Hub não
  tocou em `Sync.cpp` nem no teste; o painel de Diagnóstico está certo ao mostrar.
- **Ação:** nenhuma alteração de runtime/teste nesta medida. Corrigir o teste
  (signaler repetir até obter sucesso, ex. laço com teto) fica como **medida própria
  futura** — mexe só no `ps2xTest`, nunca mascara o runtime — se o usuário aprovar.

### 🟢 Visão avançada do ELF (B) + correção das contagens (06/12/2026)
- **Tipo:** 🟢 acerto (segunda parte do "Avançado de verdade")
- **Evidência:** no Avançado, o Passo 1 lista **entry point, seções, símbolos e
  relocações** via `ElfParser` do original, cacheados por arquivo selecionado
  (valores copiados, sem ponteiros pendurados). O print do usuário confirmou entry
  point + seções; os títulos saíram com `(%zu)` literal (formato errado:
  `Text("%s", chave-com-%zu, n)`) e a linha "libs ligadas" idem — corrigido para o
  formato ser a própria chave, com estados vazios "(nenhuma)"; build exit 0 e
  oficial por hash (no print seguinte, `clamp=funcao_m.cpp | simbolo=1` correto).
  Símbolos/relocações = 0 neste `SLUS_212.77` stripped é o esperado.
- **Fila:** o usuário priorizou a **v0.1.5 (Build & Run)**; o destaque visual do
  TOML (resto da v0.1.4) e o resumo do config (parte C) ficam na fila interna —
  sem Release público até a v0.1.9, como manda a política espaçada.

### 🔴→🟢 Falha ao salvar com pasta acentuada: caminho CP1252 em TOML UTF-8 (06/12/2026)
- **Tipo:** 🔴 bug encontrado no teste → 🟢 corrigido e verificado
- **Sintoma:** no Passo 4, "Falha ao salvar a configuração" com pasta de saída
  `Downloads\kit Para a tradução de jogos` (print do usuário).
- **Causa raiz:** os seletores Win32 antigos (`OPENFILENAMEA`/`SHBrowseForFolderA`)
  devolviam o caminho em CP1252 (bytes `0xE7 0xE3`); o `ConfigManager` grava as
  strings cruas no TOML, que é UTF-8 por definição → arquivo inválido que o próprio
  `loadConfig` rejeita no salvamento seguinte (o primeiro "gravava", o segundo
  falhava ao reler — parecia intermitente).
- **Correção (só Hub):** seletores wide com conversão para UTF-8; manifest
  `activeCodePage=UTF-8` no executável (as libs ligadas passam a interpretar os
  caminhos estreitos como UTF-8 no mesmo processo); e `HealConfigEncoding` no
  salvamento — config já gravado em CP1252 é convertido preservando o conteúdo
  antes de reler (arquivo já válido não é tocado).
- **Evidência:** build exit 0; **teste do usuário: salvou em verde** com a pasta
  acentuada; conferência independente com `tomllib` (Python): `config.toml` parseia
  OK como UTF-8, com input/output corretos.

### 🟢 Barra do Passo 5 por fases + Build & Run M1: preparar o jogo (06/12/2026)
- **Tipo:** 🟢 acerto (decisão do usuário sobre a granularidade da barra)
- **Contexto:** a barra da recompilação ainda era a animação senoidal. Contar linhas
  `processing function:` foi avaliado e **descartado pelo usuário**: a duração varia
  muito por função e a janela de log do Hub (10 mil linhas, apaga as 5 mil primeiras)
  gira em jogos grandes, o que perderia contagens no meio do caminho.
- **Evidência:** barra do Passo 5 só por fases do log do recompilador (parse 2% →
  extraído 5% → recompilando 10% → concluída 70% → cabeçalho 75% → arquivos escritos
  88% → registro 93% → stubs 97%), com porcentagem na barra. E a **M1 da v0.1.5**:
  botão "Preparar jogo para compilar" localiza a árvore (`ps2xRuntime`) a partir do
  executável e copia os gerados para `src/runner/` + `include/` (fluxo do próprio
  upstream), com erro explicado quando falta a árvore ou os gerados. Build exit 0,
  maximizada verificada, oficial por hash. **Teste manual do usuário (recompilar +
  preparar): passou.**
- **Lição/ação:** progresso honesto tem o sinal que o programa realmente emite —
  fases estáveis sim, contagem frágil não. Faltam M2 (compilar o runner) e M3
  (executar com o ELF) na v0.1.5.

### 🟢 Aparência PS2 do Avançado + organização do código do Hub — Org-1..Org-7 (11/12/2026)
- **Tipo:** 🟢 acerto (direção do usuário: PS2 tecnológico/retrô; Básico intocado)
- **Contexto:** o programa estava "muito simples" (Simples = ImGui estoque) e as funções
  novas do Hub estavam empilhadas por ordem de chegada num `main.cpp` de 3.376 linhas.
  Decisões do usuário: direção visual PS2 tecnológica/retrô; **só o Avançado muda** (o
  Básico continua o mesmo); organizar só `ps2xHub/`, upstream intocado.
- **Evidência:** `ApplyTheme` com paleta azul-marinho→azul PS2→ciano elétrico só no
  Avançado (Claro lavado; Personalizado mantém o acento do usuário), arredondamentos/
  bordas e densidade compacta; no Simples o tema restaura defaults + cores originais.
  Faixa-resumo no topo do conteúdo e sidebar com `[OK]`/`[--]` + barra no passo atual,
  só no Avançado. Screenshots do agente conferiram os dois modos (inclusive o defeito
  da barra de menus cinza, corrigido via `ImGuiCol_MenuBarBg` — nome real desta versão
  do ImGui, pego por erro de build). Snapshot commitado em `30883b3` (M2 + aparência;
  **teste manual do usuário ainda pendente**). Organização em commits próprios por
  medida (Org-1 `3c36a99`, Org-2 `354a39c`, Org-3 `46d5c8b`, Org-4 `ed63505`,
  Org-5 `774aa69`, Org-6a `9a71557`, Org-6b `760157d`, Org-7 `14ae087`), corpos movidos
  verbatim para `HubState.hpp`/`Theme`/`Platform`/`Jobs`/`Steps`/`Shell`/tabelas de
  idioma; `main.cpp` de 3.376 → 311 linhas. Cada medida: build integrado EXIT=0 +
  janela abrindo. Diff desde `1f6eaec` restrito a `ps2xHub/` + `docs/` + `.gitignore`
  (upstream zero). Suíte final: `ps2x_tests` **263/263** (a corrida do semáforo passou
  desta vez, coerente com a investigação anterior).
- **Lição/ação:** organizado, cada toque volta a ser pequeno e verificável. O
  `register_functions.cpp` gerado pelo teste do "Preparar" segue fora dos commits
  (intocado na árvore, necessário ao teste pendente da M2) e não deve ser commitado.

---

## Pendências conhecidas (não são erros, são fila)

- [ ] Confirmar explicitamente uma vez, no uso real: editar jump table no Passo 4 Avançado
  salvando/lendo de volta e o backup automático em `backups\` a cada salvamento.
- [ ] Decidir o destino da pasta solta `Artes do projeto/` na raiz (commitar as artes,
  ignorar ou remover) — intocada até decisão.
- [ ] Consertar o `ps2xStudio` (pin de deps ou patch) — medida própria; a substituição pelo
  Hub segue o protocolo do PLANO_02 §8 (paridade total + aceite explícito).
- [ ] v0.1.4: editor TOML com destaque + validação de parse antes de salvar (PLANO_03).
- [ ] Upgrade para a `main` do upstream (38 commits à frente da v0.4) — marco v0.1.6, plano
  próprio com inventário refeito e regressão completa.
