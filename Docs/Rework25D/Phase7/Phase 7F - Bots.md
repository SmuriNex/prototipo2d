---
tags:
  - dimensional-collision
  - rework25d
  - phase7
  - bots
---

# Phase 7F — Bots

> [!important] IMPLEMENTADA TECNICAMENTE — PROMPT 3/4
> A tomada de decisão heurística dos sete bots está integrada ao runtime canônico, sob as mesmas regras econômicas e fronteiras de informação do jogador humano. Build, testes dirigidos, regressão e runtime foram aprovados em 06/09/2026. Os pesos continuam provisórios para balanceamento; 7A–7H e a Fase 7 estão implementadas tecnicamente.

## Navegação

[[Phase 7 - Overview|Overview]] · [[Phase 7A - Estrutura da Partida|7A Estrutura da Partida]] · [[Phase 7B - Economia Cartas Base|7B Economia, Cartas e Base]] · [[Phase 7C - Pareamento Scouting Ghost|7C Pareamento, Scouting e Ghost]] · [[Phase 7D - Base Dano Ranking|7D Base, Dano e Ranking]] · [[Phase 7E - Eventos Macro|7E Eventos Macro]] · **[[Phase 7F - Bots|7F Bots]]** · [[Phase 7G - Menu Eliminacao Resultados|7G Menu, Eliminação e Resultados]] · [[Phase 7H - E2E|7H E2E]]

Documentos canônicos relacionados: [[Rework 2.5D]], [[Roadmap Rework 2.5D]], [[Gameplay V2]], [[Facções V2]], [[Poderes de Facção]], [[Sistema de Mana]] e [[Pendências de Balanceamento]].

## Estado técnico validado — Prompt 3/4

- `UNSBotStrategyDirector` pontua compra/composição, as 14 Doutrinas, as 20 recompensas do Conselho, as oito casas da Fratura e alvos dos quatro poderes de facção.
- Os bots compram, guardam Gold, fundem até NV4, pagam implantação pendente, vendem de forma conservadora, evoluem a Base e respeitam a proteção por derrotas.
- Formação usa papel, composição, Doutrina e Fratura. O reposicionamento estratégico é limitado a uma decisão por rodada entre Fratura e reação ao adversário.
- `RevealCurrentOpponent` impõe a fronteira autoritativa dos cinco segundos finais; uma chamada antecipada não revela o board nem aciona reação.
- O caminho de produção do Ghost remove mão, descarte, cards implantados e descobertas privadas, remapeia identidades/referências e mantém carteira e mutação isoladas da fonte.
- Os `99` pesos efetivamente consumidos correspondem exatamente aos `99` valores em `Content/Data/Balance/gameplay_balance.json`; não há tuning disperso para essas decisões.
- Decisões relevantes emitem telemetria sem polling ou spam por Tick.

Evidências atuais: `TestLogs/Rework25D/Phase7/Prompt3/BotStrategyTest_doctrine_contract_fixes.log` (**115 verificações**), `BotParityTest_doctrine_contract_fixes.log`, a matriz consolidada em `RegressionDoctrineFix/`, a captura F `Phase7_BotFracture_20260906_204327.png` e a evidência H do Shield derivado. Relatório: `TestLogs/Rework25D/Phase7/Prompt3/EXECUCAO.md`.

## Princípio central

Bots seguem as mesmas regras do jogador e não trapaceiam.

Eles não podem acessar:

- mão privada do jogador;
- RNG futuro;
- Fratura antes do próprio sorteio;
- adversário antes dos últimos cinco segundos da Preparação;
- qualquer informação que um jogador humano não possa acessar naquele momento.

O bot pode avaliar informações públicas pelas mesmas vias lógicas disponibilizadas ao jogador, inclusive scouting somente leitura. As regras completas de visibilidade, revelação do adversário e Ghost estão em [[Phase 7C - Pareamento Scouting Ghost]].

## Modelo de decisão

O sistema deve usar **heurísticas**, não Machine Learning.

Os bots não precisam jogar de forma perfeita. Precisam ser competentes, tomar decisões válidas e reagir ao estado disponível sem violar as regras. Pesos, limiares e desempates heurísticos estão implementados como configuração provisória e continuam **PENDENTES DE BALANCEAMENTO/PLAYTEST**.

## Sistemas que o bot precisa operar

O bot deve conseguir lidar com:

- Gold disponível;
- renda de vitória e derrota;
- proteção econômica de lose streak;
- compra de Guerreiros;
- merge até NV4;
- custo de implantação de unidades evoluídas;
- venda;
- evolução da Base;
- formação e reposicionamento;
- escolha e manutenção da Doutrina;
- escolha no Conselho de Guerra;
- casas e bônus individuais da Fratura Dimensional;
- poder da própria facção;
- scouting lógico de informações públicas;
- pareamento automático e adversário revelado;
- participação em combate contra uma Ghost Army;
- operação como participante copiado sem receber efeitos persistentes indevidos do Ghost.

Economia, cartas, merge e Base são definidos em [[Phase 7B - Economia Cartas Base]]. Pareamento, scouting e Ghost são definidos em [[Phase 7C - Pareamento Scouting Ghost]]. Vida, dano, ranking e eliminação são definidos em [[Phase 7D - Base Dano Ranking]].

## Heurísticas de Doutrina

O bot deve tentar respeitar a Doutrina escolhida ao comprar, formar e reposicionar o exército.

Exemplos canônicos:

```text
Escudo Humano
→ tentar deixar 1 Guerreiro na primeira linha

Atirador de Elite
→ Atiradores somente na última linha, nunca na penúltima

Em Fila
→ tentar utilizar a linha sorteada no início

Dividir e Conquistar
→ preferir separações progressivamente maiores

Linhas Rompidas
→ evitar compartilhar tanto linha quanto coluna
```

As demais Doutrinas devem receber heurísticas coerentes com suas condições documentadas em [[Phase 7E - Eventos Macro]]. Não se deve inventar efeitos adicionais para tornar a decisão do bot mais fácil.

## Heurísticas de Fratura

Cada bot analisa somente as três casas e os três bônus que recebeu.

Exemplos canônicos:

```text
Defesa
→ favorecer Tank

Chance de Crítico
→ favorecer unidade ofensiva

Mana
→ favorecer unidade com Special importante
```

O bot deve considerar que o buff pertence à casa, é removido quando o ocupante sai e pode ser transferido a outro Guerreiro pela ocupação. Células reservadas aos Soldados normais não participam da decisão porque nunca são elegíveis para Fratura.

## Heurísticas de Conselho

O bot escolhe entre as opções ainda disponíveis quando chegar sua vez. A prioridade deve reagir ao estado atual.

Exemplo conceitual:

```text
HP baixo
→ Recuperação ↑

Gold baixo
→ Economia ↑

board fraco
→ Exército ↑

oportunidade de merge
→ Manipulação de Cartas ↑
```

Os pesos exatos e a avaliação comparativa entre recompensas são **PENDENTES DE PLAYTEST**. O bot continua sujeito ao mesmo timer e, se ele expirar, à mesma escolha aleatória entre opções restantes prevista em [[Phase 7E - Eventos Macro]].

## Economia e progressão

O bot deve respeitar os contratos canônicos:

- não existem juros por Gold guardado;
- não existe cap máximo de Gold;
- vitória rende mais que derrota;
- a partir da terceira derrota consecutiva, a proteção iguala a renda à de uma vitória enquanto a sequência de derrotas continuar;
- uma vitória zera a lose streak e encerra a proteção;
- não existe bônus econômico adicional por win streak;
- o pool de cartas é ilimitado;
- raridades válidas: Comum, Incomum e Rara;
- merge: `2 NV1 → NV2`, `2 NV2 → NV3`, `2 NV3 → NV4`;
- uma unidade evoluída criada na mão paga, ao ser implantada, o equivalente ainda não pago de suas cópias NV1;
- Base e Soldados normais seguem a progressão aprovada.

O bot não recebe Gold, descontos, cópias ou upgrades que um humano no mesmo estado não receberia.

## Informação, scouting e adversário

- scouting do bot usa somente informação pública;
- mão adversária permanece privada;
- o próximo adversário permanece oculto durante quase toda a Preparação;
- somente nos últimos cinco segundos o bot pode reagir à identidade revelada;
- ao chegar a zero, o board trava e o combate começa, como para o humano;
- enfrentar um Ghost não revela nem modifica estado privado ou persistente do dono copiado.

## Poderes de facção

Bots devem conseguir usar o poder da facção sob o mesmo contrato dos jogadores. Eles podem avaliar Pressão, Eternidade, Igualdade e Fortuna apenas a partir do estado autorizado e das regras de [[Poderes de Facção]]. Não recebem previsão do RNG, Mana artificial, Gold artificial ou seleção automática impossível ao jogador humano.

## Limites de competência

O requisito é comportamento válido e competente, não jogo perfeito. Este checkpoint não define:

- níveis de dificuldade;
- bônus ocultos de dificuldade;
- pesos numéricos das heurísticas;
- tempo exato entre decisões;
- taxa-alvo de vitória;
- estratégia ótima por composição.

Bônus ocultos que violem a paridade com o humano são proibidos. Os demais itens permanecem **PENDENTES DE DESIGN/PLAYTEST**.

## Critérios documentais de aceite da 7F

- mesmas regras e custos do jogador humano;
- zero leitura de informação privada ou futura;
- decisões por heurísticas, sem Machine Learning;
- suporte a economia, compra, merge, venda, Base e formação;
- suporte a Doutrina, Conselho, Fratura e poderes de facção;
- suporte a scouting público, revelação tardia do adversário e Ghost;
- comportamento competente sem exigir perfeição;
- parâmetros não aprovados mantidos como pendência.

A comprovação no runtime integra os cenários de [[Phase 7H - E2E]].

Estado do gate técnico em 06/09/2026: **todos os critérios documentais acima foram comprovados no Prompt 3/4**. Níveis de dificuldade, balanceamento orientado por partidas e o E2E final da 7H permanecem posteriores.
