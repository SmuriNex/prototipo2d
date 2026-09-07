---
tags:
  - dimensional-collision
  - rework25d
  - gameplay-v2
  - faccoes-v2
---

# Pendências de Balanceamento

[[Rework 2.5D|← Página central]] · [[Gameplay V2]] · [[Sistema de Mana]] · [[Poderes de Facção]] · [[Phase7/Phase 7 - Overview|Fase 7]]

> [!warning] NÃO PREENCHER POR SUPOSIÇÃO
> Esta lista impede que valores provisórios sejam interpretados como decisões. Somente uma aprovação posterior pode fechá-los.

> [!danger] PROTOTYPE_TUNING / NOT_FINAL_BALANCE
> As Fases 6C e 6D-1/2/3/4 possuem números centralizados para tornar Mana, especiais, poderes e as quatro facções testáveis. Todo número listado como provisório abaixo **NÃO É BALANCEAMENTO FINAL** e não fecha nenhuma pendência de Guerreiro, poder ou roster.

## Globais

- dano, alcance, ritmo/cooldown e escalas individuais de ataques básicos;
- dano, cura, Escudo, duração, área, chance, intensidade e escalas dos especiais;
- percentuais de Crítico, Roubo de Vida, Defesa e modificadores;
- duração, stack, intensidade e interação numérica dos efeitos;
- regras numéricas de summons e deslocamentos quando não especificadas.

## Mana

- `ManaOnAttack` de cada Guerreiro;
- `ManaOnHitTaken` de cada Guerreiro;
- `PassiveManaRegen` de cada Guerreiro;
- intensidade e duração de Aceleração de Mana.

O intervalo `0–100`, custo `100`, retenção em 100 sem alvo válido e retorno a 0 após o especial **já estão fechados** e não são pendências.

### Valores provisórios em uso na Fase 6C

| Campo | PROTOTYPE_TUNING / NOT_FINAL_BALANCE |
| --- | ---: |
| `ManaOnAttack` genérico | `25` |
| `ManaOnHitTaken` genérico | `15` |
| `PassiveManaRegen` genérico | `5/s` |
| passo da regeneração | `0,25 s` |

Esses valores pertencem às fixtures genéricas de desenvolvimento da 6C. Os 40 Guerreiros V2 usam configurações individuais igualmente provisórias nos dados de seus cards.

## Especiais genéricos da Fase 6C

| Fixture | PROTOTYPE_TUNING / NOT_FINAL_BALANCE |
| --- | --- |
| `debug_damage_special` | dano base `80`, alcance lógico `10`, sem crítico |
| `debug_heal_special` | cura base `100`, alcance lógico `10`, sem crítico |

Eles continuam preservados como fixtures da infraestrutura. Os 40 Guerreiros usam seus especiais individuais nas **6D-1, 6D-2, 6D-3 e 6D-4 implementadas**. As fixtures genéricas não definem nenhum especial oficial do roster.

## Poderosa Família — PROTOTYPE_TUNING / NOT_FINAL_BALANCE da 6D-1

`MeuProjeto/Content/Data/Cards/powerful_family_cards.json` centraliza os valores individuais provisórios dos dez cards: stats, geração/regeneração de Mana, dano, alcance, crítico, duração, raio, deslocamento, Shield/Taunt, bônus contra `Marked`, fortalecimento do Don e Gold temporário do Contabile. Todos esses números são `PROTOTYPE_TUNING / NOT_FINAL_BALANCE` até aprovação posterior.

Permanecem regras canônicas fechadas, e não tuning:

- Mana mínima `0`, máxima/limiar `100` e custo `100`;
- um especial consome Mana somente depois da confirmação;
- Tiro ao Alvo é um cast com exatamente `3` hits;
- Extorsão tenta transferir exatamente `1` Gold real quando disponível e nunca permite saldo negativo;
- `EffectiveGoldForFortune = RealGold + TemporaryFortuneGoldBonus`, sem criar Gold gastável;
- roster oficial da Poderosa Família contém exatamente `10` Guerreiros.

Continuam pendentes de balanceamento, entre outros: fração de Defesa ignorada do Capo, magnitude/duração do Don, quantidade/duração do Contabile, valores e duração de Shield/Taunt, dano e distância do Executor, dano/ritmo dos dois Atiradores, raio/push do Rato do Beco, duração de `Marked` e a heurística provisória `HighestHealthEnemy` do Consigliere.

## Távola Redonda — PROTOTYPE_TUNING / NOT_FINAL_BALANCE da 6D-2

`MeuProjeto/Content/Data/Cards/round_table_cards.json` centraliza os valores provisórios dos dez cards: stats, geração/regeneração de Mana, dano por hit, escalas, alcance, projéteis, duração/intensidade de status, cura, Escudo, buffs e Invisibilidade. Nenhum desses números é balanceamento final.

Permanecem contratos funcionais fechados: roster exatamente `10`, dois Guerreiros de cada papel, Mana `0–100`/custo `100`, Kay sem dano, Gareth sem Cegueira, Merlin sem ganho instantâneo de Mana, Pellinore usando RNG determinístico do projeto e Mernw permanecendo vivo/no board durante Invisibilidade. Magnitudes, durações, quantidades e fórmulas continuam pendentes.

## Era do Vapor — PROTOTYPE_TUNING / NOT_FINAL_BALANCE da 6D-3

`MeuProjeto/Content/Data/Cards/steam_cards.json` centraliza stats, Mana e parâmetros provisórios dos dez Guerreiros. Permanecem fechados: roster `10`; Mana `0–100`/custo `100`; Descarga Múltipla sem repetição e salto somente a distância estritamente menor que duas casas; Mini Robôs cria exatamente dois `NonRosterSummon`; Imunidade não bloqueia dano comum; escolha determinística do agrupamento de Bliss. Magnitudes, duração, área, dano, cura, Vida dos summons, Pressão e buffs continuam pendentes de balanceamento.

## Terras do Faraó — PROTOTYPE_TUNING / NOT_FINAL_BALANCE da 6D-4

`MeuProjeto/Content/Data/Cards/pharaoh_cards.json` centraliza stats, Mana e parâmetros provisórios dos dez Guerreiros. Permanecem fechados: roster `10`; Mana `0–100`/custo `100`; Sobek alcança até duas casas; Bastet escolhe menor Vida absoluta, continua somente após morte causada pelo golpe anterior e usa guard de visitados/limite seguro; Anúbis executa em `<=20%` de Vida percentual e só recebe Escudo se a execução matar; Heka desempata deterministicamente; Embalsamador aplica três DoTs independentes sem burst alto; Hórus converte recuperação efetiva em Regeneração de aliado; Sentinela converte a própria recuperação em Escudo próprio. Todos os números não explicitamente fechados continuam pendentes.

## Poderes de facção

### Pressão

- limite/cap;
- ganho em função do dano recebido;
- consumo ao fortalecer um especial;
- multiplicadores e conversão por tipo de especial.

`PROTOTYPE_TUNING / NOT_FINAL_BALANCE` em uso: contribuição `dano × 1,0`, cap `100`, scalar `1 + Pressão × 0,005` e consumo de `100%` após confirmação.

### Eternidade

- regra definitiva de seleção do receptor da Alma;
- natureza, intensidade, acúmulo e duração do fortalecimento;
- limites e demais números.

`PROTOTYPE_TUNING / NOT_FINAL_BALANCE` em uso: política `StableFirstEligible`, cap de `5` Almas e `+0,03` de Defesa efetiva por Alma. A infraestrutura é genérica; Defesa não foi aprovada como efeito final.

### Igualdade

- fórmula e percentual compartilhado;
- critério exato de “atributo mais forte” e desempate;
- limites/caps e duração do benefício.

`PROTOTYPE_TUNING / NOT_FINAL_BALANCE` em uso:

- fração compartilhada `0,15`;
- ordem/atributos elegíveis: Vida máxima, Ataque, Defesa, Velocidade de Ataque, Movimento, Alcance, Chance de Crítico, Dano Crítico e Roubo de Vida;
- referências de normalização: `1000`, `100`, `0,50`, `2`, `2`, `8`, `0,50`, `2,5`, `0,50`, respectivamente;
- a ordem acima desempata scores iguais;
- grandezas multiplicativas usam `1 + (valor/referência) × 0,15`; grandezas aditivas usam `valor × 0,15`.

### Fortuna

- thresholds/faixas de Ouro;
- multiplicadores;
- caps;
- atributo ou efeito exato concedido por faixa/nível.

`PROTOTYPE_TUNING / NOT_FINAL_BALANCE` em uso: curva linear `0 Ouro → 1,00`, `10 → 1,05`, `20 → 1,10`, `40+ → 1,20`, aplicada provisoriamente ao Ataque.

## Validação técnica e visual concluída na Fase 6C

Estes resultados comprovam a infraestrutura, mas **não fecham nenhuma pendência de balanceamento**:

| Gate automatizado | Resultado |
| --- | --- |
| build `MeuProjetoEditor Win64 Development` com `-WaitMutex -NoUBA -MaxParallelActions=1 -NoSharedPCH` | **SUCCESS** |
| suítes novas | **8/8 SUCCESS, 245 checks** |
| regressões das Fases 2–5 e gameplay herdado | **17/17 SUCCESS** |
| `FactionE2E` | **4/4 SUCCESS** |
| runtime automatizado | **SUCCESS** em `/Game/Core/L_Board25D_Prototype` |
| matriz visual específica | **SUCCESS**, sete capturas atuais |

Evidências:

- `TestLogs/Rework25D/Phase6C/20260823-2240-final-verification/`;
- `TestLogs/Rework25D/Phase6C/20260823-2244-regression-final/`;
- `TestLogs/Rework25D/Phase6C/20260823-2246-gameplay-regression-final/`;
- `TestLogs/Rework25D/Phase6C/20260823-2242-e2e-final/`;
- `TestLogs/Rework25D/Phase6C/20260823-visual-final/` e `MeuProjeto/Saved/TestLogs/Phase6CVisual/`.

## Validação funcional e visual concluída na Fase 6D-1

Estes resultados aprovam a implementação da Poderosa Família, mas **não fecham nenhuma pendência de balanceamento**:

| Gate | Resultado |
| --- | --- |
| build | **SUCCESS** |
| `PowerfulFamilyV2Test` | **SUCCESS — 222 checks** |
| matriz de regressão do escopo | **20/20 SUCCESS** — 8 suítes 6C, suíte da Família e 11 regressões de gameplay |
| runtime | **SUCCESS** em `/Game/Core/L_Board25D_Prototype` |
| milestones visuais A–D | **SUCCESS** — roster, `Marked`, economia/Fortuna e combate/Mana/especiais |

Evidências: `TestLogs/Rework25D/Phase6D1/20260824-audit-fixes/`, `TestLogs/Rework25D/Phase6D1/20260824-regression-final/`, `TestLogs/Rework25D/Phase6D1/20260824-visual-final/` e as quatro imagens finais em `TestLogs/Rework25D/Phase6D1/`.

## Validação funcional e visual concluída na Fase 6D-2

Estes resultados aprovam a implementação da Távola Redonda, mas **não fecham nenhuma pendência de balanceamento**:

| Gate | Resultado |
| --- | --- |
| build | **SUCCESS** |
| `RoundTableV2Test` | **SUCCESS — 218 checks** |
| regressão da infraestrutura 6C | **8/8 SUCCESS — 245 checks** |
| regressão da Poderosa Família | **SUCCESS — 222 checks** |
| dados/roster/status no fechamento histórico da 6D-2 | **SUCCESS** — 50 ativos, `15/15/10/10`, 17 status genéricos |
| galeria runtime | **SUCCESS** — 54/54 identidades, páginas `4/4/3/3`, zero achados |
| runtime | **SUCCESS** em `/Game/Core/L_Board25D_Prototype` |
| milestones visuais A–E | **SUCCESS** — roster, especiais, Igualdade/Mana, Invisibilidade e combate completo |

Evidências: `TestLogs/Rework25D/Phase6D2/`.

## Validação funcional e visual concluída na Fase 6D-3

Estes resultados aprovam a implementação da Era do Vapor, mas **não fecham nenhuma pendência de balanceamento**: build `SUCCESS`, `SteamV2Test` com `207` checks, regressões integradas, galeria ativa e seis milestones A–F. Evidências: `TestLogs/Rework25D/Phase6D3/`.

## Validação funcional e visual concluída na Fase 6D-4

Estes resultados aprovam a implementação de Terras do Faraó e o fechamento técnico dos 40, mas **não fecham nenhuma pendência de balanceamento**:

| Gate | Resultado |
| --- | --- |
| build | **SUCCESS** |
| `PharaohV2Test` | **SUCCESS — 272 checks** |
| roster global | **SUCCESS — 40 ativos, `10/10/10/10`, sem legado/duplicidade** |
| regressão integrada | **18/18 SUCCESS** |
| galeria runtime | **SUCCESS — 44/44 identidades, 12 capturas, páginas `3/3/3/3`, zero achados** |
| milestones visuais A–F | **SUCCESS — 6 capturas atuais** |

Evidências: `TestLogs/Rework25D/Phase6D4/`.

## Fechamento pós-6D

A matriz técnica e visual está concluída, e o checkpoint documental pós-6D registra **Fase 6D = CONCLUÍDA**. Esse fechamento não transforma números marcados `PROTOTYPE_TUNING / NOT_FINAL_BALANCE` em balanceamento final.

## Limitações técnicas conhecidas

Estas limitações futuras não convertem tuning provisório em balanceamento final:

- ampliar, se necessário, telemetria persistida de solicitação/rejeição/início/fim de especial além dos delegates atuais;
- definir a estratégia de replicação completa do estado dos poderes para multiplayer futuro.

## Estado de implementação

As quatro facções usam rosters oficiais de 10, Mana individual e especiais individuais. Não existe roster transitório no pool V2. `PrototypePrimitive3D` e as fixtures genéricas da 6C permanecem apenas como infraestrutura de desenvolvimento; personagens e arte final pertencem à Fase 9. A [[Phase7/Phase 7 - Overview|Fase 7]] está em andamento: 7A–7F estão implementadas tecnicamente e 7G/7H permanecem pendentes.

## Pendências abertas da Fase 7

As decisões estruturais descritas nas notas 7A–7H estão aprovadas. Somente os pontos abaixo continuam abertos; não devem ser preenchidos por suposição.

### Doutrinas

- valores e fórmulas finais das 14 Doutrinas, incluindo Shield, Attack Speed, Critical Chance, Mana, proximidade, dispersão, raridade, economia e progressão dos Soldados normais; os coeficientes provisórios executáveis não constituem balanceamento aprovado;
- regra quantitativa final para `Unidos`, `Dividir e Conquistar`, `Poder Comum`, `Ganancioso`, `Cupom de Economia`, `Mais Soldados` e `Mais Poder`; `Dividir e Conquistar` usa provisoriamente distância Manhattan, `+4%` por casa vazia e teto de `+16%`;
- validação por playtest da convivência entre Doutrinas, poderes de facção e composição.

### Estrutura e eventos macro

- duração total da Preparação;
- duração do timer de escolha do Conselho;
- valores e durações das 20 recompensas do pool V1 do Conselho;
- valores dos oito tipos de bônus da Fratura Dimensional;
- confirmar em runtime que Igualdade ignora buffs temporários da Fratura ao calcular o atributo mais forte;
- reavaliar as rodadas `4 / 11 / 20` somente depois de partidas completas;
- definir duração-alvo, média de rodadas e ritmo de partida a partir do baseline de `25` rodadas em `28 min 06 s`.

### Economia, cartas e Base

- valores finais da renda; primeiro candidato de playtest: vitória `3`, derrota `2`, terceira derrota consecutiva ou posterior `3`;
- tuning futuro dos custos `3 / 5 / 7` apenas se playtest justificar;
- tuning da Vida inicial da Base (`100 HP`) e do dano `4 + diferença de sobreviventes × 3`;
- política exata de contabilização do valor de implantação já pago em todas as origens possíveis de NV2–NV4;
- nenhuma pendência reabre juros, cap de Gold, pool limitado, raridades Épica/Lendária ou merge acima de NV4: esses pontos estão fechados fora do design atual.

### Pareamento, ranking, bots e interface

- tamanho da janela de adversários recentes e regra exata de relaxamento quando restarem poucos jogadores;
- nome final de `Cópia de Combate / Ghost Army`;
- desempate definitivo da classificação quando duas ou mais Bases chegarem a `0 HP` no mesmo instante lógico; o Prompt 2/4 usa lote + índice crescente apenas como política técnica `PROVISIONAL / DESIGN PENDING`, sem aprovação final de design;
- balanceamento final dos 99 pesos e limiares data-driven já consumidos pelas heurísticas dos bots para economia, compra, merge, Base, formação, Doutrina, Conselho, Fratura e scouting público;
- defaults, faixas, persistência e suporte real das opções de Áudio, Gráficos e Idioma;
- disponibilidade efetiva de cada estatística final conforme a telemetria implementada;
- limites de gameplay da futura arena fullscreen integrada ao cenário.

## Pendências específicas dos rosters

- Capo dei Capi: percentual de Defesa ignorada;
- Contabile: forma e duração do aumento temporário do Ouro considerado;
- Guarda Blindado: duração da Imunidade durante/após a investida;
- Médica de Campanha: escala da cura com a própria Vida;
- Mecânico de Campo: Vida/escala dos Mini Robôs e demais números do summon;
- Assassina de Bastet: números de dano/alcance e eventual limite de balanceamento; o guard funcional de visitados e o limite seguro já estão implementados;
- Embalsamador: intensidades de Sangramento, Veneno e Queimadura;
- Olho de Hórus: proporções de Roubo de Vida e conversão em Regeneração;
- Sentinela da Necrópole: proporções de Vida roubada e Escudo;
- todas as grandezas não explicitamente aprovadas nos 40 ataques básicos e especiais.

## Pendências de arte — não são balanceamento

A Art Bible final 3D ainda não está fechada. Estilo concreto, polycount, shader, base mesh e skeleton serão tratados na Fase 9. A única regra já firme é a consistência artística global: todos os elementos devem parecer parte do mesmo jogo.
