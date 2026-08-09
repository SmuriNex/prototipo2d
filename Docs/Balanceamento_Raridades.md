# Relatório de balanceamento de raridades

Os custos foram mantidos nesta passagem porque já formavam curvas econômicas jogáveis. A mudança principal foi de frequência: cada carta ativa participa do pool infinito pela raridade. “Antes” registra o custo da versão finita; “Agora” o custo atual. As linhas de Suporte continuam documentadas por serem definições preservadas, mas estão marcadas como `FutureContent` e não entram no pool atual.

| Facção | Carta | Raridade | Antes → Agora | Função estratégica |
|---|---|---:|---:|---|
| Faraó | Guarda Medjay | Comum | 2 → 2 | tanque barato e guarda da Base |
| Faraó | Riquezas do Nilo | Comum | 3 → 3 | conversão econômica situacional |
| Faraó | Areia Movediça | Comum | 3 → 3 | controle de entrada |
| Faraó | Assassina de Bastet | Incomum | 3 → 3 | pressão na retaguarda |
| Faraó | Arqueiro do Nilo | Incomum | 3 → 3 | dano à distância |
| Faraó | Vento do Deserto | Incomum | 3 → 3 | aceleração coletiva temporária |
| Faraó | Praga de Gafanhotos | Incomum | 3 → 3 | debuff ofensivo de área |
| Faraó | Sacerdote de Rá | Rara | 4 → 4 | sustentação em área |
| Faraó | Embalsamamento | Rara | 2 → 2 | escudo forte de alvo único |
| Faraó | Pilar de Hieróglifos | Rara | 4 → 4 | reposicionamento periódico |
| Faraó | Carruagem do Deserto | Épica | 5 → 5 | disruptor móvel de alto impacto |
| Faraó | Estátua Guardiã | Épica | 4 → 4 | núcleo defensivo de redução de dano |
| Vapor | Operário das Caldeiras | Comum | 2 → 2 | linha de frente eficiente |
| Vapor | Apito da Fábrica | Comum | 3 → 3 | preparação do próximo Guerreiro |
| Vapor | Morteiro a Vapor | Comum | 4 → 4 | artilharia lenta de área |
| Vapor | Fuzileiro de Pressão | Incomum | 3 → 3 | dano longo e perfurante |
| Vapor | Guarda-Chaves | Incomum | 3 → 3 | tanque pesado de proteção |
| Vapor | Engrenagens Lubrificadas | Incomum | 3 → 3 | mobilidade coletiva |
| Vapor | Torre de Tesla | Incomum | 4 → 4 | dano em cadeia |
| Vapor | Soldador Blindado | Rara | 3 → 3 | anti-tanque; bônus inato 35% virou sinergia de 10% |
| Vapor | Sobrecarga de Pressão | Rara | 3 → 3 | risco/recompensa de cadência |
| Vapor | Eletroímã Gigante | Rara | 4 → 4 | agrupamento e marca para Morteiro |
| Vapor | Colosso a Carvão | Épica | 6 → 6 | ápice resistente e ofensivo |
| Vapor | Canhão Ferroviário | Épica | 6 → 6 | disparo caro em linha |

Pesos de recrutamento por Base (Comum/Incomum/Rara/Épica): NV1 55/28/13/4, NV2 50/28/17/5, NV3 44/29/20/7, NV4 37/30/24/9 e NV5 30/30/28/12. O Soldador foi a única alteração direta de poder: `high_health_bonus` 1,35 → 1,00; seu +10% contra pesados agora existe apenas quando a condição de sinergia está ativa, tornando posicionamento e composição relevantes.
