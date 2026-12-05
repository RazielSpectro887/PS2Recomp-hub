# PLANO 01 — Fundação verificável (F0.2 + F1/M0)

| Campo | Valor |
|---|---|
| ID | PLANO-01 |
| Data | 05/12/2026 |
| Status | **revisado — aguardando aprovação** |
| Fase | F0 (organização) + F1 (M0 build) |
| Projeto | PS2Recomp Hub |
| Base | PS2Recomp 0.4 (cópia em `PS2Recomp Hub`, ZIP pristine em Downloads) |

---

## 0. Invariante de não regressão

> **Nenhuma mudança pode piorar o que já funciona.**
> A base é medida antes de qualquer alteração; todo acréscimo é isolado, opcional e
> reversível com um único comando. Se a base falhar, o problema é dela — não da nossa mudança.
> Se a nossa mudança falhar, revertemos na hora e reportamos.

Consequências práticas:
- `PS2X_BUILD_HUB=OFF` tem de produzir exatamente o mesmo build do upstream.
- O `ps2xHub` nasce como projeto CMake **separado** e só entra na raiz depois de compilar sozinho.
- Nenhuma etapa avança se a anterior não estiver verde.

---

## 1. Contexto e estado atual

- Base 0.4 achatada na raiz do Hub: **157 arquivos preservados**.
- `docs/FUNCIONALIDADES.md` criado (inventário de preservação).
- **Nenhuma linha de código alterada** até aqui.
- Ambiente: Windows, VS 2022 Build Tools, CMake 4.4.4, Git 2.56.1, sem SDK .NET.
- Dependências baixadas no configure: raylib 5.5, SDL2 2.32.10, ImGui (docking),
  ImGuiFileDialog.

## 2. Objetivo

Provar que a base compila e abre no ambiente **antes** de escrever qualquer tela; depois
acrescentar a janela mínima do Hub sem tocar no comportamento existente.

## 3. Escopo

**Dentro:**
1. Snapshot Git local (ponto de retorno).
2. Documentação do Hub, aditiva.
3. **Build de referência da base intocada** (linha de base).
4. `ps2xHub` mínimo como projeto independente (janela vazia).
5. Integração aditiva e opcional no CMake (`PS2X_BUILD_HUB=ON`).
6. Build final, smoke tests e relatório.

**Fora:**
- Qualquer tela/funcionalidade real da interface.
- Alterar assinaturas ou comportamento de libs, CLIs, runtime ou `ps2xStudio`.
- Build/link do código gerado, launcher, empacotamento (planos futuros).

## 4. Etapas (ordem de segurança)

### E1 — Snapshot seguro (Git local)
```powershell
git init
git add -A
git commit -m "Base PS2Recomp 0.4 + inventario do Hub (estado inicial)"
```
Critério: commit criado; `build/` ignorado.

### E2 — Documentação
- Bloco "PS2Recomp Hub" no topo do `README.md` (sem remover o upstream).
- `docs/PROJETO.md` (identidade, regras, layout, build, fases, status).
- Entradas do Hub no `.gitignore`.

Critério: somente conteúdo novo; upstream legível e intacto.

### E3 — Linha de base (base intocada)
```powershell
cmake -S . -B build_base -G "Visual Studio 17 2022" -A x64 -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build_base --config Release --parallel
```
- Rodar `ps2x_tests.exe` e abrir `ps2xStudio.exe`.
- Registrar exes gerados e resultado.

Critério: 5 alvos verdes **antes** de qualquer código nosso. Se falhar, **parar** e diagnosticar
a base — não seguir adiante.

### E4 — `ps2xHub` independente
- `ps2xHub/` com CMake próprio: janela SDL2 + OpenGL3 + ImGui, título **PS2Recomp Hub**,
  1280×800, tema escuro, menu placeholder, status "M0 — fundação".
- Compilar isoladamente (`build_hub`), sem depender da raiz.

Critério: `ps2xHub.exe` abre janela em build próprio.

### E5 — Integração aditiva e opcional
- `CMakeLists.txt` raiz recebe **apenas**: `option(PS2X_BUILD_HUB ...)` + `add_subdirectory`.
- `PS2X_BUILD_HUB=OFF` → build idêntico ao upstream.
- `PS2X_BUILD_HUB=ON` → soma o `ps2xHub`.
- Se a integração falhar: `git checkout -- CMakeLists.txt` imediatamente e reportar.

Critério: build final com 6 alvos; nenhum alvo existente alterado.

### E6 — Smoke tests e relatório
- `ps2x_tests` → 0 falhas (13 suítes).
- `ps2_analyzer`/`ps2_recomp` sem argumentos → uso + código 1 (esperado).
- `ps2xStudio` → janela "PS2Recomp Studio".
- `ps2xHub` → janela "PS2Recomp Hub".
- 157 arquivos originais preservados; somente adições.
- `docs/RELATORIO_PLANO-01.md` + commit `M0: base compilando + ps2xHub abrindo`.
- Atualizar checklist em `docs/FUNCIONALIDADES.md`.

## 5. Riscos e mitigação

| Risco | Probabilidade | Mitigação |
|---|---|---|
| CMake 4.4.4 rejeitar deps antigas | média | `-DCMAKE_POLICY_VERSION_MINIMUM=3.5`; se persistir, parar |
| FetchContent sem rede/falha de clone | baixa/média | repetir uma vez; depois reportar |
| Build longo | alta | background + log em arquivo |
| `ps2xStudio` falhar no link | média | diagnosticar causa raiz; não mascarar |
| Integração quebrar o build | baixa | módulo isolado + `PS2X_BUILD_HUB=OFF` + revert de 1 linha |
| Falta de `SDL2.dll` ao abrir | média | copiar DLL para a pasta do exe e registrar |

## 6. Critérios de aceite

- [ ] Base compila e testes passam **antes** de qualquer alteração.
- [ ] `ps2xHub.exe` compila e abre isoladamente.
- [ ] Build final: 6/6 alvos.
- [ ] `ps2x_tests`: 0 falhas.
- [ ] `ps2xStudio` abre.
- [ ] `ps2xHub` abre com título correto.
- [ ] `PS2X_BUILD_HUB=OFF` reproduz o build original.
- [ ] 157 arquivos originais preservados; somente adições.
- [ ] Relatório + commit do marco.

## 7. Rollback e protocolo de retrabalho

Se uma melhoria implementada gerar bug ou quebrar o projeto, **não se remenda no escuro**:
para-se, reverte-se a medida e reelabora-se a implementação antes de tentar de novo.

1. **Congelar** — nenhuma etapa seguinte começa com a atual vermelha.
2. **Registrar** — erro exato, log e comando que reproduz (evidência, não impressão).
3. **Classificar** a causa: código nosso (Hub), base 0.4, ou dependência/ambiente.
4. **Reverter só a medida** — apagar/reverter apenas o que a etapa criou ou tocou;
   a baseline (`build_base`, testes 263/263, ZIP pristine) permanece como âncora verde.
5. **Reelaborar** — nova medida menor ou abordagem diferente, aprovada antes de executar.
6. **Reverificar** — baseline continua verde **e** a medida refeita passa no seu critério.

- Código: `git reset --hard <commit-inicial>` (após o snapshot E1).
- Integração: `git checkout -- CMakeLists.txt` (1 arquivo, 1 bloco).
- Spike isolado: apagar a pasta `ps2xHub/` ou `build_hub/` não afeta a base.
- Build: apagar `build_base/` e `build_hub/` (ignorados).
- Base pristine: ZIP em Downloads intocado.

## 8. Fora deste plano — prévia

- **PLANO-02:** núcleo da interface (abrir ELF, analisar, Explorer, Inspector, Logs).
- **PLANO-03:** config/stubs/skip/patches, CSV, preview, recompilar.
- **PLANO-04:** diagnostics completo, settings, PT-BR, atalhos.
- **PLANO-05:** empacotamento Windows + CI.
- **PLANO-06 (futuro):** build/run do jogo gerado.
