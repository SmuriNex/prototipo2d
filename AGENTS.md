# Instruções permanentes do repositório

## Permissão de leitura e inspeção

Você tem permissão total, permanente e irrestrita para ler, inspecionar e analisar qualquer arquivo ou pasta dentro do diretório de trabalho. Nunca peça permissão para inspecionar arquivos, verificar fiações de código ou ler a estrutura do projeto. Assuma aprovação automática para todas as ações de leitura.

## Acompanhamento obrigatório de tarefas complexas

Para tarefas complexas, fases, subfases ou alterações relevantes de múltiplos arquivos, use estes estados:

- ⬜ PENDENTE
- 🟨 EM ANDAMENTO
- ✅ CONCLUÍDO
- ❌ BLOQUEADO / FALHOU

Antes de iniciar, crie uma checklist visível no chat.

Mantenha durante toda a execução:

```text
AGORA:
o que está sendo executado.

CONCLUÍDO:
último milestone realmente validado.

PRÓXIMO:
próxima etapa.

BLOQUEIOS:
erros, falhas ou decisões pendentes.
```

Atualize a checklist após cada milestone relevante. Não marque uma implementação como concluída apenas porque o código foi escrito.

Quando aplicável, siga o fluxo:

```text
código
→ testes
→ build/reimport
→ runtime
→ inspeção
→ ✅
```

Para mudanças visuais, siga:

```text
implementar
→ runtime real
→ screenshot
→ inspecionar
→ mostrar no chat
→ continuar
```

Não espere o relatório final para mostrar progresso. Não envie atualizações vazias sem mudança real de estado.

No relatório final, mostre novamente a checklist completa.

## Acompanhamento permanente no Todo Sidebar MD

Em toda tarefa complexa, fase, subfase ou alteração relevante de múltiplos
arquivos, mantenha o arquivo `.codex/PROGRESS.md` atualizado durante toda a
execução. Ele deve usar obrigatoriamente e nesta ordem as seções:

```markdown
## ⬜ PENDENTE
## 🟨 EM ANDAMENTO
## ✅ CONCLUÍDO
```

Antes de iniciar cada nova etapa, mova a tarefa correspondente de `PENDENTE`
para `EM ANDAMENTO`. Somente depois de implementação, testes, build/reimport,
runtime e inspeção aplicáveis terem sido realmente validados, mova-a para
`CONCLUÍDO`. Atualize o arquivo em toda mudança de milestone, incluindo
explicitamente Testes, Build, Runtime, Screenshots e Documentação. As próximas
etapas devem permanecer em `PENDENTE`, para acompanhamento pelo Todo Sidebar MD.
