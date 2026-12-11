# PLANO 04 — Organização do código do Hub (só `ps2xHub/`)

| Campo | Valor |
|---|---|
| Decisão | Usuário, 11/12/2026: "quanto mais organizado, mais fácil mexermos no projeto" |
| Escopo | **Somente `ps2xHub/` (+ `docs/` e o `CMakeLists.txt` do Hub)**. Nenhum arquivo do upstream é tocado — eles já estão bem organizados |
| Regra | Mover é mover: corpo de função não muda, só muda de arquivo. Uma medida por commit, build + smoke a cada medida |
| Pré-condição | Org-2 em diante só depois que aparência + M2 (v0.1.5) forem testadas e commitadas — não se parte um arquivo com mudança pendente dentro dele |
| Execução | **Org-1..Org-7 concluídas em 11/12/2026** (snapshot pré-split `30883b3`; um commit por medida, build EXIT=0 + smoke em cada uma; diff restrito a `ps2xHub/`+`docs/`). Teste manual do usuário da aparência/M2 segue pendente na fila |

---

## Diagnóstico (evidência, 11/12/2026)

As funções novas foram entrando medida a medida e ficaram **empilhadas por ordem de chegada**, não por área:

| Arquivo | Linhas | Conteúdo |
|---|---|---|
| `ps2xHub/src/main.cpp` | 3.376 | 54 funções: estado, seletores, jobs em thread, config/TOML, CSV, as 5 telas, shell, tema, `main()` |
| `ps2xHub/src/Language.cpp` | 1.360 | Tabelas pt-PT/es/zh/ja + tabela pt-BR/en + núcleo (Tr/settings) |
| `ps2xHub/src/Language.hpp` | 105 | Declarações — já bem organizado, não muda |
| `ps2xHub/CMakeLists.txt` | — | `add_executable(ps2xHub src/main.cpp src/Language.cpp)` |

O mapa completo função→linha→módulo-alvo está em `docs/MAPA_FUNCOES_HUB.md`.

## Estrutura-alvo

```
ps2xHub/src/
  main.cpp          só o loop SDL + main() + LoadHubFonts
  HubState.hpp      ElfInfo, AnalysisStatus, linhas de tabela, HubUiState
  Theme.cpp/.hpp    ApplyTheme (identidade PS2 do Avançado, densidade)
  Platform.cpp/.hpp seletores Win32, UTF-8<->wide, achar CMake, texto ASCII
  Jobs.cpp/.hpp     Start* (thread), salvar config/TOML, CSV, progresso por fases
  Steps.cpp/.hpp    DrawStep* (5 telas) + widgets de tela (logs, CSV, hex, inspector)
  Shell.cpp/.hpp    DrawMainWindow, Sidebar, Settings, resumo, glossário, welcome
  Language.cpp      núcleo (Init/Tr/Lookup/settings) — tabelas podem sair depois
```

## Medidas

| # | Medida | Critério de aceite | Rollback |
|---|---|---|---|
| Org-1 | Este plano + `MAPA_FUNCOES_HUB.md`. Zero código | Documentos conferem com as assinaturas reais; `git status` só com `docs/` | Apagar/reverter os docs |
| Org-2 | Extrair `HubState.hpp` (só os tipos; nenhuma função se move) | Build EXIT=0, janela abre | `git revert` da medida |
| Org-3 | Extrair `Theme.cpp` (`ApplyTheme`) | Build EXIT=0; alternar tema/modo sem mudança visual | `git revert` |
| Org-4 | Extrair `Platform` (seletores, UTF-8, `FindCMakeExe`) | Build EXIT=0; seletores de ELF/pasta funcionam | `git revert` |
| Org-5 | Extrair `Jobs` (Start*, config, CSV, progresso, Build & Run) | Build EXIT=0; fluxo salvar→recompilar→preparar→compilar intacto | `git revert` |
| Org-6 | Extrair `Steps` + `Shell` (telas e janela principal) | Build EXIT=0; os 5 passos abrem nos dois modos | `git revert` |
| Org-7 | Dividir `Language.cpp`: tabelas por idioma em TUs próprios | Build EXIT=0; troca de idioma nas 6 línguas sem texto faltando | `git revert` |

## Salvaguardas (a não-regressão continua valendo)

1. **Corpo verbatim**: em cada extração, o corpo da função não muda uma linha — só inclui/`CMakeLists` e o arquivo de destino. Se precisar adaptar assinatura por causa do namespace anônimo atual, isso é declarado e testado como parte da medida.
2. **Fora do núcleo**: nada de feature nova, layout novo ou texto novo junto com a mudança de organização.
3. **Diff vigiado**: `git status/diff` restrito a `ps2xHub/` e `docs/` em toda medida; qualquer arquivo fora disso é sinal de erro e a medida para.
4. **Build por medida**: `cmake --build build_integrated --config Release --target ps2xHub --parallel 1` (EXIT=0) + janela abrindo com título "PS2Recomp Hub" — repetindo o ritual já usado no projeto.
5. **Upstream intocado**: `ps2xRecomp/`, `ps2xAnalyzer/`, `ps2xRuntime/`, `ps2xStudio/`, `ps2xTest/` fora de qualquer diff.
