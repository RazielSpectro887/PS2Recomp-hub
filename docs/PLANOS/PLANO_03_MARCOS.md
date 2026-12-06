# PLANO 03 — Marcos por versão (funções do original, uma unidade por lançamento)

| Campo | Valor |
|---|---|
| Regra | Subir **uma unidade** por atualização lançada: v0.1.0 → v0.1.1 → v0.1.2 … (decisão do usuário) |
| Critério de cada marco | Função(ões) do PS2Recomp original acessível(is) na interface, explicada(s) e verificada(s) |
| Status | **OFICIAL — aprovada e fixada pelo usuário em 05/12/2026** (ordem só muda por decisão expressa dele) |

---

## Já lançado

| Versão | Marco entregue |
|---|---|
| **v0.1.0** | Fluxo completo: escolher ELF → analisar → funções/estratégias → ajustes/salvar → recompilar; CSV no config; diagnósticos (13 suítes); Settings/idiomas; Hex + preview; pacote estático no Release público. |
| **v0.1.1** | Polish de paridade: salvar log em arquivo (`hub_log.txt`), jump tables detalhadas, seleção de fonte Font_1/Font_2 + arte oficial no README; pacote estático publicado. |
| **v0.1.2** | **Editar jump tables** (endereço/registrador/entradas via `ConfigManager`) + backup automático do `config.toml`; idiomas pt-PT/es/zh-CN/ja com detecção do SO e etiquetas nativas; CSV também no Passo 2; pacote estático publicado como Latest. |
| **v0.1.3** | **CSV do Ghidra completo**: lista de múltiplos CSVs no Passo 2 e nas Configurações (mesmo widget/estado, status por arquivo), aplicação em ordem na análise e regra explícita do `ghidra_output` (1 arquivo = caminho direto; 2+ = `hub_ghidra_merged.csv` ao lado do config); pacote estático publicado. |

## Próximos marcos (ordem proposta — usuário ajusta a prioridade)

| Versão | Marco (função do original) | Pronto quando |
|---|---|---|
| **v0.1.4** | **Editor TOML com destaque**: validação de parse antes/depois de salvar + destaque visual de sintaxe no Passo 4 Avançado (o Studio não tem componente de editor reutilizável — widget próprio do Hub sobre o parser toml11 que o original já usa) | Validação ao vivo com bloqueio do salvamento inválido ✓ (testado); falta o destaque visual de sintaxe |
| **v0.1.5** | **Build & Run do jogo gerado**: botão que configura/compila o projeto gerado via subprocesso e abre o runner com o ELF — sem embutir o runtime no Hub | Preparo dos gerados na árvore do runtime ✓ (testado); faltam compilar via subprocesso (log + erro traduzido) e executar com o ELF |
| **v0.1.6** | **Upgrade da base upstream**: rebase da branch `hub` para a tag/main nova do ran-j (inventário refeito antes, regressão completa depois) | Build + `ps2x_tests` verdes na base nova; Hub recompilado e retestado ponta a ponta |
| **v0.1.7** | **CI do fork**: GitHub Actions compilando o Hub (e o pacote) a cada push na branch `hub` | Run verde no fork; falha de build aparece antes do merge manual |

## Depois da escada atual (sem número ainda)

- Substituição do `ps2xStudio` (protocolo do PLANO_02 §8: paridade total + aceite do usuário);
- Novas línguas além de pt-BR/en (tabela de tradução pronta para receber colunas);
- Hex editável, fontes customizadas do usuário, temas além dos atuais — só entram como marco
  nomeado numa versão futura, nunca como mudança solta sem número.

## Regras da escada

1. **Uma unidade por lançamento**: nada de pular da v0.1.1 para a v0.1.5 num salto só.
2. **Marco nomeado antes de codar**: a versão só é carimbada quando o critério da linha acima for
   verificável (build/janela/teste manual registrados no `REGISTRO.md`).
3. **Não lançou, não consumiu número**: trabalho em andamento acumula sob a próxima versão;
   se o escopo mudar, a escada se reordena antes do carimbo.
4. **Função do original nunca some**: se um marco esbarrar em limitação do upstream
   (ex.: config só aceita um `ghidra_output`), a limitação é documentada na tela e no registro,
   não escondida atrás de uma promessa.
5. **Melhorias pequenas opcionais não consomem versão** (decisão do usuário, 05/12/2026):
   polishes e acessórios (novos idiomas, por exemplo) entram como melhoria dentro da próxima
   versão planejada — não viram atualização própria nem salto de número. Só marcos nomeados
   nesta escada consomem uma unidade.
6. **Backup antes de sobrescrever** (decisão do usuário, 05/12/2026): todo salvamento do
   `config.toml` pela interface guarda primeiro uma cópia com data/hora em `backups/`
   (rotação dos mais recentes, por disciplina de disco). É garantia interna transversal —
   não consome unidade de versão própria; restauração manual ganha tela própria só se o
   uso real mostrar necessidade.
7. **Publicação espaçada no GitHub** (decisão do usuário, 06/12/2026): Releases públicos só
   em saltos com ganho real acumulado — o próximo é a **v0.1.9**. Os números intermediários
   continuam sendo consumidos internamente pelos marcos (commits na branch `hub`), sem
   pacote, tag ou Release próprios; o empacotamento (`build-dist`) e as notas em
   `docs/RELEASES/` voltam só na v0.1.9, salvo decisão expressa em contrário.
