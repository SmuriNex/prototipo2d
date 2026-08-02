# Conselho de Guerra

## Agenda e fluxo

O Conselho acontece após as rodadas 3, 7 e 11, configuradas em `gameplay_balance.json`. A fase pausa o loop normal, apresenta três Diretivas sem repetição — ao menos uma da facção e uma genérica — e mantém somente a escolhida. O timeout escolhe uma opção válida e nunca bloqueia a partida. Bots usam composição, soldados, Campos, Campeão e economia para pontuar as opções.

Uma Diretiva repetida evolui até Tier 3. Estado, Tier, cargas, alvo por `InstanceId` e rodada de aquisição persistem no tabuleiro estratégico de cada um dos oito participantes.

## Suportes migrados

Os seis IDs antigos continuam no catálogo como `FutureContent`, mas não entram no pool nem na mão. Seus conceitos agora são Diretivas:

- Vento do Deserto: movimento permanente; invasores também recebem velocidade de ataque.
- Ritual de Embalsamamento: Guerreiro vinculado inicia com escudo proporcional à Vida.
- Riquezas do Nilo: +4/+5/+6 Ouro imediato e renda periódica por Tier.
- Sobrecarga de Pressão: alvo ganha velocidade de ataque e sofre desgaste não letal.
- Engrenagens Lubrificadas: movimento dos aliados e menor intervalo dos Campos.
- Apito da Fábrica: primeiro Guerreiro colocado ou evoluído na rodada recebe Ataque no combate seguinte.

Vínculos usam `InstanceId` e acompanham evolução, ataque, defesa e snapshots. Vender o alvo limpa o vínculo sem afetar a transação.

## Diretivas genéricas

- Pelotão Veterano: Vida e Ataque dos soldados normais.
- Doutrina de Cerco: dano adicional somente contra Campos/estruturas.
- Fortificações Reforçadas: Vida e Defesa para Campos estruturais; magias ofensivas não recebem Vida.
- Cofres de Campanha: reembolso de venda em 55%, 60% ou 65%.
- Caçadores de Campeões: bônus somente quando o Campeão ataca o Campeão inimigo.
- Olho do Estrategista: autoriza informações estratégicas adicionais no scouting; a apresentação completa será ligada na fase de UI.

## Autoridade e dados

As definições e valores ficam em `Content/Data/Strategy/war_systems.json`. `UNSStrategicCatalogSubsystem` valida os dados; `UNSWarCouncilComponent` controla opções, escolha, Tier, renda, Selo, efeitos de unidade/Campo e reembolso. O `GameMode` apenas inicia e encerra a fase e aplica a recompensa imediata.

## Estado atual

Efeitos de atributos, escudo, desgaste, Cerco, Fortificações, Cofres, renda, Selo e Apito estão conectados ao gameplay. O painel visual com três opções, seleção de alvo e painel lateral de Diretivas ainda pertence à fase de interface.
