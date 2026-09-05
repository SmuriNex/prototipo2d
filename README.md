# Dimensional Collision — Rework 2.5D

Auto-battler em Unreal Engine 5.7. O gameplay continua lógico e baseado em board/grid, enquanto a apresentação atual usa mundo 3D com leitura 2.5D.

> A fonte de verdade da versão atual está em [Rework 2.5D](Docs/Rework25D/Rework%202.5D.md). A produção 2D anterior é Beta 2 / `Legacy2D` e não representa a direção final.

## Estado atual

- Fases 0–5 concluídas: freeze da Beta 2, arquitetura, arena fullscreen, câmera/HUD, primitives 3D, interação espacial e combate 2.5D;
- Gameplay V2 e Facções V2 com design fechado;
- Fases 6A–6D concluídas: Gameplay V2, Facções V2, Mana, quatro poderes e 40 Guerreiros V2 (`10/10/10/10`) com 40 ataques básicos e 40 especiais;
- Fase 7 em andamento: **7A + 7B implementadas tecnicamente**; 7C–7H ainda pendentes;
- personagens finais/arte 3D somente na Fase 9;
- filosofia atual: **funcionalidade primeiro, arte e polish depois**.

Consulte o [roadmap canônico](Docs/Rework25D/Roadmap%20Rework%202.5D.md).

## Abrir e compilar

1. Abra `MeuProjeto/MeuProjeto.uproject` no Unreal Engine 5.7.
2. O fluxo inicia em `/Game/Core/L_MainMenu`.
3. **Jogar** leva ao mapa atual do Rework, `/Game/Core/L_Board25D_Prototype`.
4. `/Game/Core/L_Board2D` permanece apenas como mapa legado da Beta 2.

Build do Editor:

```powershell
& 'C:\Program Files\Epic Games\UE_5.7\Engine\Build\BatchFiles\Build.bat' MeuProjetoEditor Win64 Development 'D:\NexStudio\projetos\prototipo2d\MeuProjeto\MeuProjeto.uproject' -WaitMutex -NoUBA
```

## Arquitetura visual

- `Legacy2D`: preservado para Beta 2/regressão;
- `PrototypePrimitive3D`: backend atual do protótipo 2.5D;
- `FinalCharacter3D`: futuro;
- `VisualId`: identidade estável, independente da representação;
- `BoardPosition → Mapper → World Space`: conversão do grid lógico para o mundo.

A arena ocupa a viewport inteira. O HUD fica sobreposto ao mundo, com Standings à esquerda, controles/cartas nas bordas e o centro livre para gameplay. Detalhes em [Arquitetura 2.5D](Docs/Rework25D/Arquitetura%202.5D.md).

## Gameplay V2 — Fase 6 concluída

Cada um dos 40 Guerreiros V2 possui:

```text
Ataque Básico + Mana (0–100) + Especial de custo 100
```

Os quatro poderes canônicos são Pressão, Eternidade, Igualdade e Fortuna. Consulte [Gameplay V2](Docs/Rework25D/Gameplay%20V2.md), [Sistema de Mana](Docs/Rework25D/Sistema%20de%20Mana.md) e [Facções V2](Docs/Rework25D/Facções%20V2.md).

A Fase 6C provou a infraestrutura inicialmente com Combat Dummies e fixtures genéricas; a 6D conectou os 40 Guerreiros oficiais. Todo número temporário continua marcado `PROTOTYPE_TUNING / NOT_FINAL_BALANCE` e **NÃO É BALANCEAMENTO FINAL**. Valores ainda não aprovados estão centralizados em [Pendências de Balanceamento](Docs/Rework25D/Pendências%20de%20Balanceamento.md).

O contrato da próxima etapa está em [Phase 7 - Overview](Docs/Rework25D/Phase7/Phase%207%20-%20Overview.md). Ele documenta o loop completo, mas não declara qualquer implementação da Fase 7.

## Documentação e histórico

O repositório inteiro é o Vault do Obsidian (`.obsidian` na raiz). A matriz [DocumentationAudit](Docs/Rework25D/DocumentationAudit.md) distingue notas atuais, runtime congelado e registros históricos.
