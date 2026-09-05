---
aliases:
  - Tavola Redonda V2
tags:
  - dimensional-collision
  - rework25d
  - faccoes-v2
---

# Távola Redonda V2

> [!success] FASE 6D-2 — CONCLUÍDA
> Os 10 Guerreiros, seus ataques básicos, configurações individuais de Mana e especiais automáticos estão ativos no runtime. Identidade: **Mana / Adaptação**. Poder: **Igualdade**. Todos os números individuais permanecem `PROTOTYPE_TUNING / NOT_FINAL_BALANCE`.

[[Facções V2|← Índice de Facções]] · [[Poderes de Facção#Távola Redonda — Igualdade|Igualdade]] · [[Sistema de Mana]] · [[Efeitos do Gameplay V2]]

Todos possuem ataque básico, Mana de 0 a 100 e especial automático de custo 100 quando houver condição válida.

| # | Guerreiro | Papel | Ataque básico | Especial | Efeito aprovado | Observações |
| ---: | --- | --- | --- | --- | --- | --- |
| 1 | **Rei Arthur** | Duelista | corte com espada | **Por Camelot** | dispara um corte em linha que atravessa o campo; quanto mais inimigos atingir, maior o dano | fórmula pendente |
| 2 | **Sir Lancelot** | Duelista | corte com espada | **Lâmina Veloz** | executa ataques rápidos com espada e causa Sangramento | números pendentes |
| 3 | **Merlin** | Suporte | bola de fogo | **Confusão Mágica** | causa Cegueira e acelera a geração de Mana dos aliados | valores/duração pendentes |
| 4 | **Dama do Lago** | Suporte | bolhas de água | **Proteção das Águas** | cura aliados e concede Escudo | grandezas pendentes |
| 5 | **Sir Ector** | Tank | ataques com lança | **Lança do Rei** | arremessa a lança contra inimigo à frente e aplica Lentidão de Movimento e de Ataque | grandezas pendentes |
| 6 | **Sir Kay** | Tank | espada | **Escudo do Rei** | aplica Provocação nos inimigos | duração/área pendentes |
| 7 | **Sir Tristão** | Atirador | arco | **Caça ao Coelho** | dispara flechas certeiras que causam Sangramento | números pendentes |
| 8 | **Rei Pellinore** | Atirador | besta | **Disparo Venenoso** | dispara rapidamente projéteis venenosos em alvos aleatórios | quantidade/dano/intensidade pendentes |
| 9 | **Sir Gareth** | Assassino | adagas | **Velocidade Letal** | aumenta Velocidade de Ataque e Chance de Crítico | **não aplica Cegueira** |
| 10 | **Mernw, o Mestre da Ilusão** | Assassino | golpes com espada | **Invisibilidade** | fica invisível por um período e não pode ser escolhido como alvo | manter este nome para reduzir excesso de títulos “Sir” e “Rei”; duração pendente |

## Coerência do roster

A diversidade de atributos é intencional porque alimenta a decisão de referência de Igualdade. Não uniformizar os membros para “combinar” com a facção.

O roster runtime contém exatamente dois Tanks, dois Duelistas, dois Atiradores, dois Suportes e dois Assassinos. Os atributos fortes são deliberadamente variados. Trocar a referência de Igualdade remove a camada anterior antes de aplicar a nova, sem empilhamento e sem alterar atributos base.

## Contratos funcionais implementados

- Arthur aplica um único corte em linha, pode atingir múltiplos alvos e escala pelo número de inimigos efetivamente atingidos, sem duplicar o mesmo alvo;
- Lancelot executa um único cast multi-hit e aplica Sangramento;
- Merlin aplica Cegueira aos inimigos elegíveis e acelera as fontes normais de Mana dos aliados, sem conceder Mana instantânea;
- Dama do Lago cura aliados e concede Escudo, sem elevar Vida acima da Vida máxima;
- Ector arremessa a lança e aplica Lentidão de Movimento e Lentidão de Ataque;
- Kay aplica somente Provocação/Taunt; seu especial não causa dano;
- Tristão dispara múltiplas flechas e aplica Sangramento;
- Pellinore distribui projéteis venenosos entre alvos elegíveis usando o RNG determinístico do projeto;
- Gareth aumenta Velocidade de Ataque e Chance de Crítico; não aplica Cegueira;
- Mernw fica temporariamente invisível e inalvejável, invalida alvos inimigos atuais, permanece vivo/no board e volta a ser alvo após a expiração.

Os efeitos reutilizam os sistemas genéricos autoritativos de dano, cura, Escudo, Sangramento, Veneno, Cegueira, Provocação, lentidões e Invisibilidade. Não existem componentes paralelos exclusivos da facção.

## IDs runtime estáveis

| Guerreiro | `CardId` | `SpecialId` |
| --- | --- | --- |
| Rei Arthur | `round_table_king_arthur` | `round_table_por_camelot` |
| Sir Lancelot | `round_table_sir_lancelot` | `round_table_lamina_veloz` |
| Merlin | `round_table_merlin` | `round_table_confusao_magica` |
| Dama do Lago | `round_table_lady_of_the_lake` | `round_table_protecao_das_aguas` |
| Sir Ector | `round_table_sir_ector` | `round_table_lanca_do_rei` |
| Sir Kay | `round_table_sir_kay` | `round_table_escudo_do_rei` |
| Sir Tristão | `round_table_sir_tristan` | `round_table_caca_ao_coelho` |
| Rei Pellinore | `round_table_king_pellinore` | `round_table_disparo_venenoso` |
| Sir Gareth | `round_table_sir_gareth` | `round_table_velocidade_letal` |
| Mernw | `round_table_mernw` | `round_table_invisibilidade` |

`round_table_cards.json` e `round_table_deck.json` contêm exatamente esses dez IDs, sem os cinco cards runtime legados no pool ativo.

## Validação da Fase 6D-2

`RoundTableV2Test` passou com **218 checks**. As oito suítes da Fase 6C passaram novamente com **245 checks**, e `PowerfulFamilyV2Test` permaneceu verde com **222 checks**, incluindo as regressões de Fortuna, `Marked`, Gold e Mana.

Os cinco milestones visuais A–E passaram no mapa `/Game/Core/L_Board25D_Prototype`: roster 10/10, Arthur/Lancelot, Merlin/Igualdade/Mana, Invisibilidade de Mernw e combate completo. Evidências organizadas em `TestLogs/Rework25D/Phase6D2/`.

A galeria runtime da **fotografia histórica da Fase 6D-2** também passou com política de páginas `4/4/3/3`, contagem `50/54` (50 Guerreiros e 54 identidades globais ao incluir as 4 bases), 14 capturas e zero achados. Esses números e essa paginação registram exclusivamente o estado daquela subfase; não representam o roster global ativo atual. As três páginas históricas da Távola estão organizadas no mesmo diretório de evidências e terminam explicitamente em 10 Guerreiros.

## Estado consolidado após a Fase 6D-4

A implementação automatizada da Fase 6D foi completada posteriormente pela **Fase 6D-4**, com **40 Guerreiros ativos globais**: 10 da Poderosa Família, 10 da Távola Redonda, 10 da Era do Vapor e 10 das Terras do Faraó. Portanto, qualquer referência desta página a `50/54` ou à paginação `4/4/3/3` deve ser interpretada somente como evidência histórica da 6D-2.

O checkpoint documental pós-6D consolidou a **Fase 6D como concluída**. As contagens deste bloco permanecem uma fotografia histórica da 6D-2.

## Limites

Fórmulas de dano, duração, quantidade de projéteis, chances, geração de Mana, cura e Escudo permanecem em [[Pendências de Balanceamento]]. Igualdade nunca copia 100% de um atributo sem aprovação explícita. A apresentação continua em `PrototypePrimitive3D`; arte, animações e VFX finais pertencem à Fase 9 e deverão seguir uma única linguagem artística global.
