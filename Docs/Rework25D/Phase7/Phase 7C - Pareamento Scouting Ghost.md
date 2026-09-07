---
tags:
  - dimensional-collision
  - rework25d
  - phase7
  - phase7c
  - matchmaking
---

# Phase 7C - Pareamento Scouting Ghost

> [!important] IMPLEMENTADA TECNICAMENTE — PROMPT 2/4
> Pareamento, revelação, scouting e Ghost passaram por build, testes e cenários de runtime no mapa canônico. O checkpoint canônico atual inclui 7A–7H e a Fase 7 implementadas tecnicamente. **AGUARDANDO TESTE MANUAL DE SMURI NEX.**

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

O checkpoint do Prompt 2/4 validou pareamento reproduzível, janela de revelação, scouting sem escrita nem exposição da mão privada e isolamento do Ghost nos cenários descritos abaixo. A aceitação integral de menu a resultado final pertence a [[Phase 7H - E2E]].

## Implementação técnica — Prompt 2/4

- `NSMatchPairingComponent` é autoritativo, independente da interface e aceita de 8 a 2 vivos. Quantidade par gera apenas pares reais; ímpar gera um confronto adicional com cópia de outro vivo, nunca do próprio adversário.
- Política **TÉCNICA PROVISÓRIA**: minimizar rematches imediatos, diversificar histórico, alternar destinatário/fonte do Ghost e usar RNG com seed/rodada para desempates. Repetição inevitável é permitida com poucos vivos. Não define balanceamento definitivo do algoritmo.
- Timer autoritativo revela uma única vez nos últimos 5 s. A Preparação continua editável nessa janela e trava em 0 s, saindo da observação para iniciar o combate.
- Preparação usa cópias públicas de apresentação. Combate observa os atores reais do confronto escolhido. Os demais confrontos continuam simulando, inclusive movimento, Mana, especiais e dano da própria arena.
- Cada confronto possui coordenador e atores próprios; a troca altera visibilidade/colisão de apresentação, não Round, Pairing ou resultado. Batalhas encerradas congelam seu resultado antes do cleanup sem parar as restantes.
- Eliminados não podem agir nem ser alvos normais de observação. O modo espectador completo continua fora deste prompt.

## Snapshot e ciclo de vida do Ghost

A fonte pública é copiada por valor no começo do combate: formação, Guerreiros, Soldados, níveis, modificadores e estado de poderes/seleções relevantes. GUIDs de unidades e referências estratégicas são remapeados. Mão, descarte e coleções privadas não são transportados para a cópia de apresentação.

A identidade sintética (faixa reservada a partir de 1000) não entra no roster real. Carteira, Fortuna, Pressão, Eternidade, Igualdade, Mana e invocações pertencem à instância isolada. Ela é removida com seus atores e registros ao limpar os confrontos. Eventos e telemetria identificam explicitamente o combate Ghost.

O dono ainda disputa seu **próprio confronto real**, cujos efeitos são legítimos. Testes de isolamento distinguem esses efeitos dos causados pela cópia; não se deve concluir vazamento apenas porque o dono perdeu Vida em sua luta real.

Nome de apresentação configurável em `MeuProjeto/Config/DefaultGame.ini`, seção `DimensionalCollision.Presentation`, chave `GhostDisplayName`. Valor atual: `CÓPIA DE COMBATE`; nome final permanece pendente.

## Evidências e limites

- `TestLogs/Rework25D/Phase7/Prompt2/Phase7CDExpandedTest.log`: 1.151 verificações, incluindo 2–8 vivos, vinte seeds, histórico, remapeamento e atores NV4/poderes das quatro facções.
- Capturas A–E e seus logs comprovam ocultação, revelação, troca/retorno somente leitura, movimento da própria batalha durante scouting e composição do Ghost.
- `CD_GhostWins_acceptance.log` e `CD_GhostLoses_acceptance.log`: resultado aplicado pelo código de produção, isolando na fixture somente a resolução do Ghost; dano apenas ao participante real e economia/Vida do dono preservadas.
- Índice detalhado, falhas intermediárias e comandos: `TestLogs/Rework25D/Phase7/Prompt2/EXECUCAO.md`.

Fixtures aceleradas antigas de loop/Conselho preservam simulação resumida apenas para seus testes. O runtime normal usa confrontos reais simultâneos. Este checkpoint não declara IA estratégica completa da 7F nem playtest natural integral de uma partida de 8 até 1 vivo.
