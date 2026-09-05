---
tags:
  - dimensional-collision
  - rework25d
  - phase7
  - phase7c
  - matchmaking
---

# Phase 7C - Pareamento Scouting Ghost

> [!important] ESCOPO DOCUMENTAL
> Contrato planejado para a Fase 7C. **Nenhuma implementação da Fase 7 é declarada por esta nota.**

## Navegação

[[Rework 2.5D|Página central]] · [[Roadmap Rework 2.5D|Roadmap]] · [[Arquitetura 2.5D]] · [[Gameplay V2]]

[[Phase 7 - Overview|Overview]] · [[Phase 7A - Estrutura da Partida|7A]] · [[Phase 7B - Economia Cartas Base|7B]] · [[Phase 7C - Pareamento Scouting Ghost|7C]] · [[Phase 7D - Base Dano Ranking|7D]] · [[Phase 7E - Eventos Macro|7E]] · [[Phase 7F - Bots|7F]] · [[Phase 7G - Menu Eliminacao Resultados|7G]] · [[Phase 7H - E2E|7H]]

## Scouting sempre disponível

O scouting deve estar disponível a qualquer momento, inclusive durante:

- Preparação;
- Combate.

O jogador pode observar arenas de outros participantes vivos. A observação é estritamente somente leitura:

- não move unidades adversárias;
- não compra;
- não vende;
- não modifica o board adversário;
- não revela informações privadas, como a mão do adversário.

Enquanto o jogador observa outra arena, sua própria batalha continua normalmente. A interface deve fornecer uma ação clara de **Voltar para minha arena**.

## Pareamento automático

O jogador não escolhe manualmente seu adversário. O sistema deve:

- montar pareamentos automaticamente;
- evitar, quando possível, um adversário enfrentado recentemente;
- relaxar essa proteção quando restarem poucos participantes;
- produzir resultados determinísticos e reproduzíveis.

O método exato de histórico/seleção não está fechado nesta nota e não deve ser inventado como regra de design.

## Revelação do adversário

Durante quase toda a Preparação, o próximo adversário permanece oculto.

```text
últimos 5 segundos
↓
revelar próximo adversário
↓
reposicionamento continua permitido
↓
0 segundos
↓
board trava
↓
combate começa
```

Os `5 s` são regra fechada. O tempo total da Preparação permanece **PENDENTE DE PLAYTEST**.

Bots têm exatamente a mesma janela de informação: não podem conhecer o oponente antes da revelação. A paridade completa é definida em [[Phase 7F - Bots]].

## Número ímpar de jogadores vivos

Quando a quantidade de participantes vivos for ímpar, um deles enfrenta uma instância isolada que replica outro jogador vivo:

```text
Cópia de Combate
ou
Ghost Army
```

O nome final permanece **PENDENTE**. Essa pendência nominal não altera o contrato funcional.

## Contrato do Ghost

O Ghost:

- replica exército, formação e o estado necessário para o combate;
- existe apenas como instância isolada dessa simulação;
- não altera o estado real do jogador copiado.

Resolução:

- se o Ghost vencer, o jogador real derrotado pelo Ghost recebe dano normalmente;
- se o Ghost perder, nenhuma Base do lado Ghost recebe dano;
- empate total segue a regra geral de [[Phase 7D - Base Dano Ranking]]: nenhuma Base recebe dano.

## Isolamento obrigatório

O combate do Ghost não pode, para o dono copiado:

- gerar Gold;
- causar dano à Base;
- alterar Pressão real;
- alterar Eternidade real;
- alterar Mana real;
- alterar Doutrina;
- alterar Fratura;
- conceder recompensa;
- modificar estatísticas persistentes.

O Ghost é somente uma simulação paralela necessária para fechar o pareamento. Nenhum evento originado nessa cópia pode vazar de volta para o estado persistente do dono.

## Relação com scouting e espectador

Scouting observa somente informações públicas e não concede autoridade sobre outra arena. O modo espectador após eliminação pode reutilizar infraestrutura de câmera/seleção, mas suas permissões e fluxo pertencem a [[Phase 7G - Menu Eliminacao Resultados]]. Reuso técnico não pode misturar estado de scouting, Ghost e jogador ativo.

## Matriz de decisão

| Item | Estado |
| --- | --- |
| scouting durante Preparação e Combate | DESIGN FECHADO |
| scouting somente leitura / mão privada | DESIGN FECHADO |
| pareamento automático | DESIGN FECHADO |
| evitar revanche recente quando possível | DESIGN FECHADO |
| algoritmo/janela exata de histórico | NÃO DEFINIDO; NÃO INVENTAR |
| adversário revelado nos últimos 5 s | DESIGN FECHADO |
| tempo total de Preparação | PENDENTE DE PLAYTEST |
| Ghost para quantidade ímpar | DESIGN FECHADO |
| isolamento do dono copiado | DESIGN FECHADO |
| nome Cópia de Combate / Ghost Army | PENDENTE |

## Critério documental de aceite da 7C

A implementação futura deve provar pareamento reproduzível, janela de revelação, scouting sem escrita nem vazamento de informação privada e isolamento total do Ghost. Os fluxos completos pertencem a [[Phase 7H - E2E]].

