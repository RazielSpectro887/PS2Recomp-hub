# Referência upstream — PS2Recomp oficial

| Campo | Valor |
|---|---|
| Repositório | https://github.com/ran-j/PS2Recomp |
| Mantenedor | ran-j (Ranieri) |
| Licença | GPL-3.0 |
| Branch padrão | `main` |
| Wiki | https://github.com/ran-j/PS2Recomp/wiki |
| Pin atual do Hub | tag **`v0.4`** |
| Commit do pin | `93e221feaa3b24b8d2a49c45be415b90e1b33df4` (05/04/2026) |
| Cópia local | `PS2Recomp Hub` (157 arquivos, achatada na raiz) |
| Backup pristine | `C:\Users\PDBD232\Downloads\PS2Recomp-0.4.zip` |

## Propósito do PS2Recomp Hub

> *"Do jeito que o projeto originalmente está, é uma pessoa vendada tentando chegar a um lugar:
> como está vendada, ela não sabe para onde está indo — é mais chute do que acerto.
> Vamos tirar a venda e mostrar o caminho. Essa é a maior proposta do projeto."*
> — decisão do usuário, 05/12/2026

O PS2Recomp **não é um emulador**: ele traduz o ELF do jogo para C++ nativo. O problema não é
o motor — é que, sem interface, o usuário trabalha vendado (terminal, TOML cru, erros
crípticos, estado invisível). O Hub existe para **mostrar o caminho a cada passo**:

1. **Onde estou?** — estado visível (ELF carregado? analisado? config válida? saída gerada?).
2. **Qual é o próximo passo?** — fluxo guiado analisar → configurar → recompilar.
3. **O que aconteceu?** — log legível e diagnóstico quando algo falha.
4. **Posso voltar?** — cada etapa é reversível; nada é apagado.

## Estado do upstream em 05/12/2026

- `main` está **38 commits à frente** da tag `v0.4` (último push em 24/11/2026).
- Comparação: https://github.com/ran-j/PS2Recomp/compare/v0.4...main
- Tags existentes: `v0.0`, `v0.1`, `v0.2`, `v0.3`, `v0.4`.

### O que mudou na `main` desde a v0.4 (relevante ao Hub)

| PR/commit | Mudança | Impacto no Hub |
|---|---|---|
| #128 | Recompilação multithread + modo de baixa memória com controles no config | Novos campos de config a expor; modelo de threads muda |
| #130 | Analyzer modularizado + scanner de símbolos SCE embutido (opcional) + **pin do ELFIO por tag** | Resolve o problema do clone shallow do ELFIO; analyzer ganha etapa nova |
| #131 | Inverção da conversão high→low no codegen + syscalls novos | Saída gerada muda; testes novos |
| #132 | GS rasterizer rework (swizzling) | Runtime muda; testes de GS atualizados |
| #136 | Semáforos retornam `sid` em vez de `KE_OK` | Correção de comportamento no kernel |
| #138 | Fixups diversos de runtime | Correções pontuais |

## Política de uso desta referência

1. **Fonte da verdade** para dúvidas, releases e comportamento esperado: este repositório
   (código, Wiki e issues). Divergência entre a nossa cópia e o upstream é resolvida a favor
   do upstream **apenas** após análise registrada.
2. **Pin em tag** para reprodutibilidade: builds do Hub referenciam uma tag/commit exatos.
   Nada é puxado da `main` silenciosamente no meio de um marco.
3. **Upgrade é plano separado:** atualizar a base exige (a) diff do inventário
   (`docs/FUNCIONALIDADES.md`), (b) build + `ps2x_tests` verdes, (c) relatório.
4. **Issues/PRs upstream** são consultados antes de reinventar uma correção (ex.: o pin do
   ELFIO já foi feito na `main` no PR #130).
5. A licença **GPL-3.0** é mantida em qualquer redistribuição do Hub.

## Decisão vigente

O Hub permanece pinado na **v0.4** até a primeira build verde (baseline do PLANO-01).
Decisão confirmada pelo usuário em 05/12/2026.

## Descrição pública do fork (para colar no GitHub)

O campo *About* do fork **não pode ficar em branco nem com o texto herdado do upstream**.
Texto pronto para colar (inglês, pela descoberta global; o README da branch `hub` abre em pt-BR):

> Fork of PS2Recomp adding PS2Recomp Hub — a bilingual (pt-BR/en) desktop interface to analyze, configure and recompile PS2 games. By RazielSpectro887.

Tópicos sugeridos: `ps2`, `recompile`, `static-recompilation`, `reverse-engineering`, `gui`, `imgui`, `sdl2`, `interface`.

Onde colar: página do fork → lateral direita em **About** → ícone de engrenagem
(*Edit repository details*) → colar em *Description* → *Save changes*.
É metadado do GitHub (não vai ao código): só o usuário logado pode alterar — nunca compartilhar credenciais.

## Versionamento do Hub (decisão do usuário, 05/12/2026)

> Sempre que atingimos um marco grande, muda a versão — senão chegamos à "atualização 100"
> sem termos feito quase nada.

- **Sequencial e gradativo (`0.1.x`)**: cada atualização lançada soma **uma unidade** no
  último número — v0.1.0 → v0.1.1 → v0.1.2 … Cada marco novo e lançado é exatamente um passo.
  É esse controle fino que mantém a evolução rastreável, sem pular números.
- **`0.2.0` ainda não**: reservada para uma etapa bem mais adiante do crescimento gradual,
  quando a série 0.1.x estiver consolidada — decisão futura do usuário, nunca salto automático.
- **`1.0.0`**: somente quando o Hub estiver consolidado como ferramenta estável completa.
- Versão **não publicada** pode continuar crescendo em código até o próximo marco;
  numera-se na hora de lançar, não a cada commit.
- **Escada oficial de marcos** (qual função do original entra em cada unidade):
  ver `docs/PLANOS/PLANO_03_MARCOS.md`, fixada pelo usuário em 05/12/2026.

## Como atualizar quando sair uma versão nova do upstream

O Hub foi construído para isso ser barato: as adições são isoladas —
`ps2xHub/` (interface), `docs/` (documentação), **3 linhas** no `CMakeLists.txt` raiz
(opção + `add_subdirectory`) e 4 linhas no `.gitignore`. Todo o resto é a base pristine.

1. **Congelar:** garantir o estado atual commitado e verde (build + `ps2x_tests`);
   marcar um ponto de retorno (tag local, ex.: `hub-baseline-v04`).
2. **Buscar:** quando o upstream lançar uma tag nova (ex.: `v0.5`), comparar com a nossa:
   `https://github.com/ran-j/PS2Recomp/compare/v0.4...v0.5` — e `git fetch upstream --tags`.
3. **Inventário primeiro:** reler o diff (alvos novos/removidos, campos de config novos,
   APIs alteradas) e atualizar `docs/FUNCIONALIDADES.md`, `MAPA_MENTAL.md` e
   `ANALISE_INTERFACE.md` **antes** de mexer em código.
4. **Aplicar em branch própria** (`upgrade-v05`): trazer a árvore nova substituindo **só a
   base**; os arquivos do Hub ficam intocados. Se o Hub estiver numa branch baseada na tag
   (plano do fork), é rebase — conflitos só nos arquivos tocados.
5. **Adaptar o Hub:** compilar e corrigir **só o código do Hub** contra as APIs novas
   (o drift do Studio é o exemplo do que acontece quando isso não é feito).
6. **Regressão completa:** pasta de build **nova** (cache antigo de deps é descartado),
   todos os alvos do escopo, `ps2x_tests` verde, smoke de analyzer/recompilador e da
   janela do Hub (idiomas, seletor, toggle de modos).
7. **Aceite do usuário:** "está bom" manual após testar — só então a branch de upgrade
   vira a principal, o pin é atualizado aqui (`v0.5` + commit) e a árvore de build antiga
   é apagada (disciplina de disco).
8. **Rollback:** se qualquer passo quebrar, abandona-se a branch; o pin anterior continua
   sendo o projeto oficial, intocado.

Exemplo real já mapeado: a `main` atual (38 commits) traz multithread de recompilação e
controles de baixa memória no config (#128) e analyzer modular com pin do ELFIO (#130) —
tudo isso entra pela mesma porta quando executarmos o upgrade.

## Local oficial do executável e disciplina de disco (decisão do usuário, 05/12/2026)

- O local oficial do executável da interface é **`build_hub\Release\`** — é lá que o usuário
  abre/testa o Hub.
- Uma atualização **só substitui** o executável desse local depois de verificada
  (build verde + janela abrindo). Versão antiga nunca é apagada antes da nova provar.
- Árvores de build intermediárias (`build_offcheck`, e futuramente migrações de pasta)
  devem ser removidas assim que cumprirem o papel — **disco cheio impede trabalhar nos
  projetos**, então economia de espaço é requisito, não detalhe.
- Pastas de build são ignoradas pelo Git (`.gitignore`); o oficial é o artefato local.
A migração para a `main` atual será tratada como plano próprio, com inventário refeito —
nunca como troca silenciosa.
