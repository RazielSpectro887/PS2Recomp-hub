# PLANO 02 — Interface intuitiva para quem está começando

| Campo | Valor |
|---|---|
| Status | **decisão confirmada pelo usuário (05/12/2026)** — implementação após E5 verde |
| Modos | **Simples** (padrão, intuitivo) e **Avançado** (funções elaboradas, porém explicadas) |
| Decisão do usuário | Interface intuitiva e simples para iniciantes em recompilação PS2 |
| Idiomas | pt-BR (padrão) + en, seletor em Settings (requisito registrado) |

---

## 1. Princípios (a "venda" que tiramos)

1. **Um caminho só.** A tela principal é uma sequência numerada; o usuário nunca precisa
   adivinhar "e agora?". O botão principal, grande, é sempre a próxima ação do caminho.
2. **Estado sempre visível.** Cada passo mostra ✓ feito, ▶ atual ou 🔒 falta algo — e, se
   faltar, **o porquê** em texto humano ("Escolha o arquivo do jogo para continuar").
   Botão desabilitado sem explicação é venda nos olhos.
3. **Simples por padrão, completo quando pedido.** Uma chave **Modo: Simples | Avançado**
   (padrão = Simples na primeira execução; escolha persistida no `hub_settings.ini`).
   No modo simples, só o essencial aparece. No avançado, **todas** as funções atuais
   (stubs/patches/mmio/jump tables/config cru/diagnostics) estão lá — nada é removido.
   Trocar de modo nunca perde trabalho nem altera a configuração: é só visibilidade.
   No avançado, a complexidade vem da *capacidade* (mais controles), nunca de UI críptica:
   cada controle elaborado mantém explicação em linguagem simples.
   **O seletor de modo é sempre visível** (controle segmentado `[ Simples | Avançado ]` no
   topo da janela — nunca escondido em menu/settings). Ao passar o mouse sobre ele, surge a
   explicação nos dois idiomas; o avançado é apresentado como o caminho para quem quer
   entender mais sobre o assunto e controlar cada detalhe:
4. **Linguagem de gente.** Rótulos primários sem jargão; o termo técnico aparece como
   subtítulo discreto. Ex.: "Usar substituto automático" (stub: chamar a implementação
   pronta do runtime em vez de recompilar).
5. **Erro vira instrução.** Banner com causa + correção + botão de ação ("Escolher arquivo"),
   log técnico recolhido num "Detalhes".
6. **Seguro por padrão.** Caminhos validados, pasta de saída com padrão sensato, confirmação
   antes de sobrescrever, e nada destrutivo sem avisar.
7. **Aprende no caminho.** Glossário contextual (ícone ❓) em cada termo: ELF, stub, skip,
   recompilar, CSV do Ghidra. Quem começa hoje entende amanhã sem abrir a Wiki.

---

## 2. Layout geral (todas as telas)

```
┌────────────────────────────────────────────────────────────────┐
│ PS2Recomp Hub            [Modo: Simples|Avançado] [⚙] [pt-BR▾]  │
├──────────┬─────────────────────────────────────────────────────┤
│ PASSOS   │                                                     │
│ 1 Jogo   │                 tela do passo atual                 │
│ 2 Análise│                                                     │
│ 3 Funções│        (conteúdo muda por passo; logs recolhidos)   │
│ 4 Ajustes│                                                     │
│ 5 Recomp.│                                                     │
│          │                                                     │
├──────────┴─────────────────────────────────────────────────────┤
│ ● Pronto · próximo passo: ...        [  Ação principal  ]      │
└────────────────────────────────────────────────────────────────┘
```

- Barra lateral = o mapa ("tirar a venda"): onde estou, o que já fiz, o que falta.
- Barra inferior = estado em texto + **uma** ação principal grande e contextual.
- Logs técnicos sempre acessíveis, mas recolhidos por padrão no modo simples.

---

## 3. Telas do caminho feliz

### Passo 1 — Seu jogo
- ⭐ Botão grande **"Escolher o arquivo do jogo (.elf)"** + "ou arraste o arquivo aqui".
- Ao escolher: nome, tamanho e ✓ "parece um ELF de PS2 válido".
- Se inválido: banner humano ("Este arquivo não é um ELF de PS2. Escolha o SLUS_*.77 do disco do jogo.").
- Tooltip ❓ "O que é o ELF? É o arquivo principal do jogo…"

### Passo 2 — Análise
- Botão: **"Analisar o jogo"** — explicação em 1 frase ("Vamos ler o jogo e descobrir
  quantas funções ele tem. Leva alguns segundos.").
- Durante: spinner + contagem ("analisando função 1.240…") quando disponível nos logs.
- Ao fim: resumo amigável — "Encontramos **N funções**. 3 precisam da sua atenção."
  (atenção = candidatas a stub/skip pelas heurísticas).

### Passo 3 — Funções (o coração, simplificado)
- Lista buscável (nome/endereço), com legenda de cores em palavras simples:
  - ⚪ Recompilar (padrão) · 🔴 Usar substituto (stub) · ⚫ Pular (skip) · 🟢 Forçar recompilar
- Cada estratégia com ❓ explicando em 1 frase quando usar.
- **Modo simples:** só a lista + a troca de estratégia. **Avançado:** raw config,
  patches por endereço, mmio, jump tables e preview de código (hoje pseudo → real, ANÁLISE §4.4).
- Nada aqui é obrigatório: o padrão do analyzer já é utilizável.

### Passo 4 — Ajustes (simples)
- Pasta de saída (padrão `output/`, com botão explorar e caminho legível).
- **CSV do Ghidra (opcional)** — seletor + mini-guia de 3 passos de onde ele sai.
- Toggles explicados em linguagem simples, padrão = recomendação do analyzer:
  arquivo único? corrigir chamadas de sistema? etc. (Avancado: as flags patch_* cruas.)
- Resumo final do que será feito antes de recompilar.

### Passo 5 — Recompilar
- Botão grande **"Recompilar agora"**.
- Progresso: spinner + linhas de log recentes (recolhíveis); tempo decorrido.
- Ao fim: tela de resultado — "✅ Recompiladas: N · substitutos: N · puladas: N",
  avisos traduzidos, e ações: **Abrir pasta de saída**, **Ver um exemplo de código**,
  (futuro) **Compilar e jogar**.
- Se falhar: banner com causa provável + "Ver detalhes (log)" + botão **Tentar de novo**
  que volta ao passo certo — nunca tela vazia de erro.

### Telas permanentes
- **Logs:** painel recolhível (Ctrl+L), copiar/limpar/salvar; códigos ANSI limpos.
- **Diagnostics (Avançado):** rodar as 13 suítes, resultado pass/fail em texto simples.
- **Settings:** idioma (pt-BR/en), tema, fonte/tamanho, escala, janela — mesmos itens do
  Studio + idioma; persiste em `hub_settings.ini`.
- **Ajuda/Glosário:** termos do mundo recomp com explicação de 1–2 frases cada.

---

## 4. Estados que o iniciante nunca deve encontrar

| Situação | O Hub mostra |
|---|---|
| Nada escolhido | Botão principal desabilitado **com o motivo ao lado** |
| Arquivo errado | O que está errado + qual arquivo serve |
| Análise em andamento | Travas explicadas ("aguarde — você poderá mexer quando terminar") |
| Config inválido | Campo destacado + frase corretiva; TOML cru só no avançado |
| Saída já existe | Aviso antes de sobrescrever |
| Erro de recompilação | Causa traduzida + log completo recolhível + voltar ao passo certo |

---

## 5. Strings (base do sistema de idiomas)

Chaves estáveis; pt-BR é a fonte. Exemplos do caminho feliz:

| Chave | pt-BR | en |
|---|---|---|
| `step_pick_game` | 1. Seu jogo | 1. Your game |
| `pick_elf` | Escolher o arquivo do jogo | Choose the game file |
| `analyze` | Analisar o jogo | Analyze the game |
| `recompile_now` | Recompilar agora | Recompile now |
| `stub_plain` | Usar substituto (stub) | Use replacement (stub) |
| `next_step` | Próximo passo | Next step |
| `mode_simple_tip` | Simples: só o caminho essencial, ideal para começar. | Simple: only the essential path, ideal to start. |
| `mode_advanced_tip` | Avançado: todos os controles, para entender mais e ajustar cada detalhe. | Advanced: every control, to understand more and tune every detail. |

Toda string nova nasce nos dois idiomas. Chave sem tradução cai para pt-BR.

---

## 6. Critérios de aceite (testável com iniciante)

1. Uma pessoa que nunca viu o PS2Recomp completa: escolher ELF → analisar → recompilar
   **sem abrir terminal, sem ler TOML e sem esta conversa**.
2. Em qualquer tela, ela consegue dizer onde está, o que falta e qual o próximo clique.
3. Nenhuma função atual some: no modo avançado, 100% do inventário (`FUNCIONALIDADES.md`)
   está acessível.
4. Trocar pt-BR ↔ en muda todas as telas sem reiniciar; reiniciar mantém a escolha.

---

## 7. Ordem de implementação (etapas futuras, uma medida por vez)

1. **E6 — Sistema de idiomas** sobre o spike (chaves + seletor + persistência).
2. **F2a — Shell guiado:** layout de passos + estados + tela do Passo 1 (escolher ELF).
3. **F2b — Análise:** job em thread, resumo amigável, lista de funções no Passo 3.
4. **F3a — Ajustes simples + ConfigService** (round-trip sem perda, §5 da ANÁLISE).
5. **F3b — Recompilar + resultado** com preview do código real.
6. **F4b.1 — Tutorial do modo Avançado** (decisão do usuário, 05/12/2026): na primeira
   ativação do Avançado, uma janela de boas-vindas dispensável explica cada área nova em
   linguagem simples (estratégias/patches no Passo 3, TOML cru e flags no Passo 4,
   diagnósticos); tooltips explicativos nos controles avançados e um **Glossário** no menu
   Ajuda com 1–2 frases por termo (stub, skip, patch, mmio, jump table, CSV, diagnostics).
   Estado "já vi" persistido — nunca reexibir sem a pessoa pedir. Diagnostics fica visível
   nos **dois** modos (é bússola de quem está começando, não luxo do avançado).
7. **F4 — Avançado completo:** patches/mmio/jump tables/TOML cru/diagnostics/settings.
8. **F5 — Pacote** e publicação v0.1.

---

## 8. Substituição do `ps2xStudio` (condicional — decisão do usuário, 05/12/2026)

> À medida que avançarmos e tivermos certeza de que o que já temos no Hub está bom, a versão
> antiga (Studio) não será mais utilizada; somente nesse caso ela será substituída.

Protocolo — todas as condições são obrigatórias, nesta ordem:

1. **Paridade total:** 100% dos itens do `ps2xStudio` em `docs/FUNCIONALIDADES.md` §5
   estiverem acessíveis no Hub (menus/atalhos, Explorer, Inspector com estratégias,
   Workspace com C++/Hex/config/CSV e copiar/salvar/recarregar, Logs, Settings completo,
   reconstrução de fonte, `argv[1]` com análise automática) — *funções migram, não somem*.
2. **Build verde nos dois cenários:** integrado com `PS2X_BUILD_STUDIO=ON` e `OFF`.
3. **Aceite manual do usuário:** "está bom" declarado por ele após testar a paridade.
4. **Substituição em duas fases:** primeiro o Studio sai do build padrão (código preservado
   no repo, desligável); após a v0.1 publicada e estável, a pasta `ps2xStudio/` é removida
   em commit próprio e reversível.
5. Até lá, **nada é removido, desativado por padrão ou escondido** — vale a regra geral.

---

## 9. Monitores e tamanhos de tela (decisão do usuário, 05/12/2026)

Outras pessoas usarão o Hub em monitores de tamanhos/resoluções diferentes — a interface
**não assume um tamanho de tela**:

1. Abre **maximizada em modo janela** (nunca fullscreen exclusivo: Alt-Tab e múltiplos
   monitores continuam funcionando).
2. Tamanho inicial (1280×800) é **limitado ao monitor atual** via `SDL_GetCurrentDisplayMode`.
3. Tamanho mínimo de janela garantido (`960×600`) para o layout não esmagar.
4. Sidebar proporcional à largura disponível (clamp 180–260 px), conteúdo flexível.
5. Flag `SDL_WINDOW_ALLOW_HIGHDPI` para telas de alta densidade; escala de fonte/UI
   ajustável em Settings (F4) cobre o restante.
6. Matriz de teste futura: 1024×768, 1366×768, 1920×1080 e ultrawide.
7. **Hardware genérico, nada preso a esta máquina:** o Hub usa só OpenGL 3.0 core
   (suportado por Intel/NVIDIA/AMD recentes — uma RTX 3060, por exemplo, roda com folga) e
   código x64 genérico (sem AVX/SSE especial no código do Hub). Caminhos são relativos ao
   executável (`SDL_GetBasePath`); nenhum caminho absoluto do PC do desenvolvedor vai ao código.
   Pendências de portabilidade registradas: (a) empacotamento deve cuidar do runtime MSVC
   do usuário final (redistribuível ou link estático); (b) caminhos com acentos nas
   próximas etapas devem usar APIs largas (UTF-8) no Windows; (c) falha ao criar o contexto
   OpenGL hoje só vai para `stderr` — merece mensagem visível ao usuário. Não temos como
   testar todos os hardwares aqui; a defesa é usar o menor denominador comum moderno.
7. **Estética tecnológica no modo Avançado** (decisão do usuário, 05/12/2026): ativar o
   Avançado muda o visual — fundo azul-petróleo bem escuro, detalhes e destaques em
   ciano tecnológico (botões primários, headers, seleção), mantendo contraste e leitura.
   O Simples conserva o visual limpo/amigável; voltar ao Simples restaura o tema anterior
   na hora, sem perder o tema/personalização escolhido em Settings.
8. **FPS só no Avançado:** o medidor de FPS do canto inferior direito é resto do spike —
   numa ferramenta de interface ele não orienta o iniciante. Sai da barra de status no modo
   Simples; no Avançado permanece como informação discreta de diagnóstico.
