# NEXPOINT // DIMENSIONAL COLLISION

> PAINEL VIVO · Fase 8 — Correção e Estabilização aprovada tecnicamente
> AGORA · Concluído · aguardando teste manual de Smuri Nex
> RESPONSÁVEL · Setor de Direção e Produção
> APOIO · Setor de Qualidade e Testes
> PROGRESSO · ██████████ 100% · peso validado 72/72
> CONCLUÍDO · 10 / 10 macroatividades
> BLOQUEIOS · 0
> ETA TÉCNICO RESTANTE · 0 · execução técnica concluída
> BUGS ABERTOS · Blocker 0 · Critical 0 · Médio 0 · Baixo 0
> PRÓXIMO · Teste manual de Smuri Nex

<!-- Cartões "- ☐/☑" alimentam o Todo Sidebar MD. Linhas "+ [ ]/[x]" alimentam a WebView ponderada com spinner. Sincronizar somente em checkpoints reais. -->

## Em andamento

- Nenhuma atividade técnica em andamento.

## A Fazer

### BLOQUEADAS / ATENÇÃO

- Nenhum bloqueio atual.
- Sete bugs corrigidos; bateria consolidada 7/7 e regressão focada 16/16 PASS.
- Build PASS · runtime PASS · partida acelerada 33 rodadas PASS · integração complementar 47/47.
- Teste manual necessário: SIM. Não iniciar outra fase antes da aprovação de Smuri Nex.
- Detalhes: `Docs/Rework25D/Phase7/Phase 7.5 - Bug Audit.md`.

### PRÓXIMAS

- Teste manual de Smuri Nex após o relatório; outra fase depende de aprovação.

## Concluídas

- ☑ Documentação e handoff final · 3/3 · 100% · PESO 3
  - > RESPONSÁVEL · Setor de Direção e Produção
  - > APOIO · Setor de Qualidade e Testes
  - > EVIDÊNCIA · `Docs/Rework25D/Phase7/Phase 7.5 - Bug Audit.md`, seção Resolução na Fase 8
  - ☑ Atualizar catálogo preservando a descoberta da Fase 7.5
  - ☑ Atualizar TODO e evidências finais
  - ☑ Relatório técnico e roteiro manual

+ [x] Documentação e handoff final · validada {weight:3}
  + [x] Atualizar catálogo preservando a descoberta da Fase 7.5 {weight:1}
  + [x] Atualizar TODO e evidências finais {weight:1}
  + [x] Relatório técnico e roteiro manual {weight:1}

- ☑ Build, runtime e partida integrada · 3/3 · 100% · PESO 10
  - > RESPONSÁVEL · Setor de Ferramentas, Build e Lançamento
  - > APOIO · Setor de Qualidade e Testes
  - > EVIDÊNCIA · `TestLogs/Rework25D/Phase8/Final/`
  - ☑ Build canônica PASS
  - ☑ Runtime no mapa canônico PASS · scouting 1280×720 exatos
  - ☑ Partida integrada acelerada PASS · 33 rodadas, ranking 1–8; integração de combate 47/47

+ [x] Build, runtime e partida integrada · validada {weight:10}
  + [x] Build canônica PASS {weight:3}
  + [x] Runtime no mapa canônico PASS {weight:3}
  + [x] Partida integrada acelerada PASS {weight:4}

- ☑ Bateria consolidada dos sete bugs · 8/8 · 100% · PESO 8
  - > RESPONSÁVEL · Setor de Qualidade e Testes
  - > EVIDÊNCIA · `TestLogs/Rework25D/Phase8/Consolidated/`
  - ☑ DC-BUG-001 PASS
  - ☑ DC-BUG-002 PASS
  - ☑ DC-BUG-003 PASS
  - ☑ DC-BUG-004 PASS
  - ☑ DC-BUG-005 PASS
  - ☑ DC-BUG-006 PASS
  - ☑ DC-BUG-007 PASS
  - ☑ Regressão focada PASS · 16/16 suítes

+ [x] Bateria consolidada dos sete bugs · validada {weight:8}
  + [x] DC-BUG-001 PASS {weight:1}
  + [x] DC-BUG-002 PASS {weight:1}
  + [x] DC-BUG-003 PASS {weight:1}
  + [x] DC-BUG-004 PASS {weight:1}
  + [x] DC-BUG-005 PASS {weight:1}
  + [x] DC-BUG-006 PASS {weight:1}
  + [x] DC-BUG-007 PASS {weight:1}
  + [x] Regressão focada PASS {weight:1}

- ☑ DC-BUG-003 · Preset e seletor de Shadows · 4/4 · 100% · PESO 4
  - > RESPONSÁVEL · Setor de Interface e Experiência do Usuário
  - > APOIO · Setor de Qualidade e Testes
  - > EVIDÊNCIA · `TestLogs/Rework25D/Phase8/DC-BUG-003/`
  - ☑ Reprodução
  - ☑ Causa raiz
  - ☑ Sincronização da fonte de verdade
  - ☑ Teste visual e persistência

+ [x] DC-BUG-003 · Preset e seletor de Shadows · validado {weight:4}
  + [x] Reprodução {weight:1}
  + [x] Causa raiz {weight:1}
  + [x] Sincronização da fonte de verdade {weight:1}
  + [x] Teste visual e persistência {weight:1}

- ☑ DC-BUG-006 · Overflow de scouting/Doutrina · 5/5 · 100% · PESO 5
  - > RESPONSÁVEL · Setor de Interface e Experiência do Usuário
  - > APOIO · Setor de Qualidade e Testes
  - > EVIDÊNCIA · `TestLogs/Rework25D/Phase8/DC-BUG-006/`
  - ☑ Reprodução em 1280×720
  - ☑ Causa raiz de layout
  - ☑ Correção responsiva
  - ☑ Screenshots em 1280×720 e resolução principal
  - ☑ Regressão visual

+ [x] DC-BUG-006 · Overflow de scouting/Doutrina · validado {weight:5}
  + [x] Reprodução em 1280×720 {weight:1}
  + [x] Causa raiz de layout {weight:1}
  + [x] Correção responsiva {weight:1}
  + [x] Screenshots em 1280×720 e resolução principal {weight:1}
  + [x] Regressão visual {weight:1}

- ☑ DC-BUG-005 · Morto contado como sobrevivente · 5/5 · 100% · PESO 7
  - > RESPONSÁVEL · Setor de Dados e Balanceamento
  - > APOIO · Setor de Engenharia e Sistemas · Setor de Qualidade e Testes
  - > EVIDÊNCIA · `TestLogs/Rework25D/Phase8/DC-BUG-005/`
  - ☑ Reprodução com JSON real
  - ☑ Causa raiz: histórico confundido com sobreviventes
  - ☑ Correção na fonte autoritativa
  - ☑ Cenários de morte, empate, summon e Ghost
  - ☑ Regressão de telemetria

+ [x] DC-BUG-005 · Morto contado como sobrevivente · validado {weight:7}
  + [x] Reprodução com JSON real {weight:1}
  + [x] Causa raiz: histórico confundido com sobreviventes {weight:1}
  + [x] Correção na fonte autoritativa {weight:2}
  + [x] Cenários de morte, empate, summon e Ghost {weight:2}
  + [x] Regressão de telemetria {weight:1}

- ☑ DC-BUG-007 · RNG estável do Conselho · 6/6 · 100% · PESO 8
  - > RESPONSÁVEL · Setor de Engenharia e Sistemas
  - > APOIO · Setor de Programação de Gameplay · Setor de Qualidade e Testes
  - > EVIDÊNCIA · `TestLogs/Rework25D/Phase8/DC-BUG-007/`
  - ☑ Reprodução em processos A/B
  - ☑ Causa raiz
  - ☑ Correção determinística
  - ☑ Conselho I e II idênticos entre processos
  - ☑ Variedade entre seeds distintas
  - ☑ Regressão local

+ [x] DC-BUG-007 · RNG estável do Conselho · validado {weight:8}
  + [x] Reprodução em processos A/B {weight:1}
  + [x] Causa raiz {weight:1}
  + [x] Correção determinística {weight:2}
  + [x] Conselho I e II idênticos entre processos {weight:2}
  + [x] Variedade entre seeds distintas {weight:1}
  + [x] Regressão local {weight:1}

- ☑ DC-BUG-001 · Status periódico em frame longo · 6/6 · 100% · PESO 8
  - > RESPONSÁVEL · Setor de Programação de Gameplay
  - > APOIO · Setor de Engenharia e Sistemas · Setor de Qualidade e Testes
  - > EVIDÊNCIA · `TestLogs/Rework25D/Phase8/DC-BUG-001/`
  - ☑ Reprodução 3/3
  - ☑ Causa raiz
  - ☑ Correção temporal robusta
  - ☑ Teste original 3/3
  - ☑ Regressão de status
  - ☑ Runtime

+ [x] DC-BUG-001 · Status periódico em frame longo · validado {weight:8}
  + [x] Reprodução 3/3 {weight:2}
  + [x] Causa raiz {weight:1}
  + [x] Correção temporal robusta {weight:2}
  + [x] Teste original 3/3 {weight:1}
  + [x] Regressão de status {weight:1}
  + [x] Runtime {weight:1}

- ☑ DC-BUG-002 · Special após entrada em alcance · 6/6 · 100% · PESO 9
  - > RESPONSÁVEL · Setor de Programação de Gameplay
  - > APOIO · Setor de Engenharia e Sistemas · Setor de Qualidade e Testes
  - > EVIDÊNCIA · `TestLogs/Rework25D/Phase8/DC-BUG-002/`
  - ☑ Reprodução 3/3 preservada nos logs da Fase 7.5
  - ☑ Causa raiz
  - ☑ Correção
  - ☑ Teste original 3/3
  - ☑ Regressão local
  - ☑ Runtime

+ [x] DC-BUG-002 · Special após entrada em alcance · validado {weight:9}
  + [x] Reprodução 3/3 {weight:2}
  + [x] Causa raiz {weight:2}
  + [x] Correção {weight:2}
  + [x] Teste original 3/3 {weight:1}
  + [x] Regressão local {weight:1}
  + [x] Runtime {weight:1}

- ☑ DC-BUG-004 · Fratura e deslocamentos · 10/10 · 100% · PESO 10
  - > RESPONSÁVEL · Setor de Programação de Gameplay
  - > APOIO · Setor de Engenharia e Sistemas · Setor de Qualidade e Testes
  - > EVIDÊNCIA · `TestLogs/Rework25D/Phase8/DC-BUG-004/`
  - ☑ Reproduzir o defeito original antes da correção
  - ☑ Confirmar a causa raiz central de mudança de célula
  - ☑ Implementar correção mínima e orientada a evento
  - ☑ Extended01 PASS
  - ☑ Extended02 PASS
  - ☑ Extended03 PASS
  - ☑ Extended04 PASS
  - ☑ Extended05 PASS
  - ☑ Extended06 PASS
  - ☑ Regressão de ocupação e runtime PASS

+ [x] DC-BUG-004 · Fratura e deslocamentos · validado {weight:10}
  + [x] Reproduzir o defeito original antes da correção {weight:1}
  + [x] Confirmar a causa raiz central de mudança de célula {weight:1}
  + [x] Implementar correção mínima e orientada a evento {weight:1}
  + [x] Extended01 PASS {weight:1}
  + [x] Extended02 PASS {weight:1}
  + [x] Extended03 PASS {weight:1}
  + [x] Extended04 PASS {weight:1}
  + [x] Extended05 PASS {weight:1}
  + [x] Extended06 PASS {weight:1}
  + [x] Regressão de ocupação e runtime PASS {weight:1}

- ☑ Consolidar acompanhamento · 3/3 · 100% · PESO 3
  - > RESPONSÁVEL · Setor de Interface e Experiência do Usuário
  - > APOIO · Setor de Qualidade e Testes
  - ☑ Registrar regra curta no AGENTS.md
  - ☑ Verificar arquivos e ausência de gameplay alterado
  - ☑ Encerrar com relatório curto

- ☑ Validar painel no VS Code · 4/4 · 100% · PESO 6
  - > RESPONSÁVEL · Setor de Qualidade e Testes
  - > APOIO · Setor de Interface e Experiência do Usuário · Setor de Ferramentas, Build e Lançamento
  - ☑ Abrir as duas WebViews reais do workspace
  - ☑ Confirmar spinner CSS e barra ponderada nativa
  - ☑ Executar atualização controlada entre estados
  - ☑ Restaurar o estado real após o teste

- ☑ Estruturar painel NexPoint · 4/4 · 100% · PESO 4
  - > RESPONSÁVEL · Setor de Interface e Experiência do Usuário
  - > APOIO · Setor de Ferramentas, Build e Lançamento
  - ☑ Definir hierarquia compacta e compatível
  - ☑ Reorganizar o TODO sem perder a auditoria
  - ☑ Configurar atualização ao vivo do workspace
  - ☑ Conferir nomenclatura e leitura em sidebar estreita

- ☑ Identificar mecanismo real do spinner · 2/2 · 100% · PESO 2
  - > RESPONSÁVEL · Setor de Ferramentas, Build e Lançamento
  - ☑ Confirmar origem na WebView instalada, sem emoji ou polling
  - ☑ Confirmar sintaxe, pesos e atualização por watcher

- ☑ Fase 7.5 — Auditoria completa de bugs · 20/20 · 100% · PESO 134
  - > RESPONSÁVEL · Setor de Qualidade e Testes
  - > RESULTADO HISTÓRICO DA FASE 7.5 · 20 áreas auditadas · 7 bugs detectados; corrigidos posteriormente na Fase 8
  - > EVIDÊNCIA · `Docs/Rework25D/Phase7/Phase 7.5 - Bug Audit.md`
  - ☑ 01 — Auditoria estrutural e estática
  - ☑ 02 — Inicialização e estado da partida
  - ☑ 03 — Economia, loja, merge e Base
  - ☑ 04 — Mana e poderes de facção
  - ☑ 05 — Cobertura dos 40 Guerreiros
  - ☑ 06 — Doutrinas
  - ☑ 07 — Conselho de Guerra
  - ☑ 08 — Fratura Dimensional
  - ☑ 09 — Pareamento, revelação e scouting
  - ☑ 10 — Ghost e isolamento
  - ☑ 11 — Combate, dano da Base e ranking
  - ☑ 12 — Bots
  - ☑ 13 — Menu e configurações
  - ☑ 14 — Eliminação, espectador e resultados
  - ☑ 15 — Jogar Novamente e reset
  - ☑ 16 — Combinações adversariais
  - ☑ 17 — Determinismo
  - ☑ 18 — Stress e performance básica
  - ☑ 19 — Consolidação dos bugs
  - ☑ 20 — Auditoria final de cobertura
