# Log da IA — estado vigente

O histórico das iterações antigas foi movido para `_Arquivo/2026-07-prototipos-antigos/Log_da_IA.md` para evitar que regras substituídas sejam confundidas com o GDD atual.

## 2026-07-28 — Limpeza e consolidação

- GDD reduzido aos documentos vigentes e reescrito sem regras contraditórias.
- Notas de deck substituídas e diário vazio arquivados.
- Canvas renomeado para `Mapa do GDD.canvas`; artes de referência preservadas.
- Projeto Unreal preserva somente fontes, configurações, mapa, script de criação e binários necessários.
- Resultados antigos de automação, caches e intermediários regeneráveis foram selecionados para remoção.

## Estado funcional preservado

- 8 participantes, 100 de Vida e fases Preparação/Combate/Resultado.
- Dois decks de 102 cartas, mão inicial com os três tipos.
- Cinco Soldados independentes por lado compartilhando um slot lógico por equipe.
- Evolução de Guerreiro na mão/campo até NV5; Campo até NV3; Suporte sem evolução.
- Evolução da Base adiada.

## Próximas prioridades

1. Implementar efeitos e posicionamento de Suporte/Campo.
2. Substituir figuras procedurais por sprites e animações 2D.
3. Revisar economia e balanceamento após os efeitos estarem jogáveis.

## Resultado da limpeza

- Cerca de 4,5 GB de `Intermediate`, além de `DerivedDataCache` e resultados antigos de `Saved`, foram retirados do workspace.
- Por segurança, os diretórios anteriores estão temporariamente recuperáveis em `D:/NexStudio/_CleanupTrash_prototipo2d_20260728`.
- `Saved` mantém somente 5 logs relevantes e 2 capturas atuais.
- O projeto principal agora contém apenas `Binaries`, `Config`, `Content`, `Saved`, `Scripts`, `Source` e o `.uproject`.
- Teste pós-limpeza aprovado: seleção de deck, composição da mão, fusão NV1→NV2, grade e pelotão independente.
- Captura vigente: `MeuProjeto/Saved/Screenshots/CurrentPrototype.png`.
- Log vigente: `MeuProjeto/Saved/Logs/PostCleanupValidation.log`.
