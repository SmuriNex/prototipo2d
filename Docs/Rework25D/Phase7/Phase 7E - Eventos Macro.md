---
tags:
  - dimensional-collision
  - rework25d
  - phase7
  - design
---

# Phase 7E — Eventos Macro

> [!important] IMPLEMENTADA TECNICAMENTE — PROMPT 3/4
> Doutrinas, Conselho de Guerra e Fratura Dimensional estão integrados ao runtime canônico, com build, testes dirigidos, regressão e evidências visuais aprovados em 06/09/2026. Os valores numéricos continuam provisórios e configuráveis; 7A–7H e a Fase 7 estão implementadas tecnicamente.

## Navegação

[[Phase 7 - Overview|Overview]] · [[Phase 7A - Estrutura da Partida|7A Estrutura da Partida]] · [[Phase 7B - Economia Cartas Base|7B Economia, Cartas e Base]] · [[Phase 7C - Pareamento Scouting Ghost|7C Pareamento, Scouting e Ghost]] · [[Phase 7D - Base Dano Ranking|7D Base, Dano e Ranking]] · **[[Phase 7E - Eventos Macro|7E Eventos Macro]]** · [[Phase 7F - Bots|7F Bots]] · [[Phase 7G - Menu Eliminacao Resultados|7G Menu, Eliminação e Resultados]] · [[Phase 7H - E2E|7H E2E]]

Documentos canônicos relacionados: [[Rework 2.5D]], [[Roadmap Rework 2.5D]], [[Gameplay V2]], [[Facções V2]], [[Poderes de Facção]], [[Sistema de Mana]], [[Efeitos do Gameplay V2]] e [[Pendências de Balanceamento]].

## Estado técnico validado — Prompt 3/4

- Catálogo data-driven com `7 tópicos / 14 Doutrinas`, sem Enxame; escolha única, persistência, reset, snapshot e linha fixa de `Em Fila` validados.
- Conselhos I e II no caminho natural das rodadas `4` e `20`, somente para vivos, com `10 opções únicas`, ordem autoritativa, timeout determinístico e os `20` consumidores V1 ativos.
- Recompensas repetidas entre Conselhos preservam usos independentes em ordem FIFO, sem somar silenciosamente duas aquisições na mesma ação.
- Aviso da Fratura após a rodada `10` e ativação após a `11`; cada participante recebe três casas próprias, distintas e fora da área dos Soldados normais.
- Os oito bônus pertencem às casas: entrada aplica, saída remove e novo ocupante recebe. Igualdade ignora a camada temporária da Fratura ao escolher a referência.
- Arquivos de dados principais: `Content/Data/Strategy/doctrines.json`, `council_rewards.json` e `fracture_bonuses.json`.

Evidências atuais: `TestLogs/Rework25D/Phase7/Prompt3/EXECUCAO.md`, `RegressionDoctrineFix/Phase7EFTest.log`, `RegressionDoctrineFix/CouncilConsumerTest.log`, `RegressionDoctrineFix/FractureRuntimeTest.log` e screenshots A–H. Valores permanecem em [[Pendências de Balanceamento]].

## Escopo e posição no loop

Os três eventos macro desta entrega são:

```text
INÍCIO DA PARTIDA
→ Roleta / escolha da Doutrina

RODADA 4
→ Conselho de Guerra I

RODADA 10
→ aviso da Fratura Dimensional

RODADA 11
→ Fratura Dimensional ativa

RODADA 20
→ Conselho de Guerra II
```

As rodadas `4 / 11 / 20` são a configuração oficial inicial para playtest. Mudanças futuras dependem da duração observada em partidas completas; o baseline atual está documentado em [[Phase 7A - Estrutura da Partida]].

---

## Doutrina / Roleta

### Fluxo canônico

```text
Roleta
→ sorteia 1 tópico
→ apresenta as 2 Doutrinas desse tópico
→ jogador escolhe 1
→ efeito permanece até o fim da partida
```

A Doutrina deve moldar a estratégia da partida inteira. Um efeito trivial de apenas uma rodada não serve como regra principal de uma Doutrina.

O catálogo fechado possui:

```text
7 tópicos
14 Doutrinas
```

`Enxame` não é um tópico independente no design atual.

### Nomenclatura obrigatória

```text
GUERREIROS
= cards/unidades compráveis, posicionáveis e evoluíveis

SOLDADOS NORMAIS
= unidades automáticas ligadas à Base
```

Não usar `Soldado` genericamente ao descrever um Guerreiro/card. Esta separação também rege [[Phase 7B - Economia Cartas Base]] e [[Phase 7D - Base Dano Ranking]].

### Vanguarda

#### Escudo Humano

Se existir apenas **um** Guerreiro na primeira linha, ele recebe `Shield` calculado com base em:

- sua própria Vida;
- sua própria Defesa.

Se um segundo Guerreiro entrar na primeira linha, o efeito é desativado. O runtime atual usa a fórmula provisória e data-driven `Shield = Vida Máxima × 0,08 × (1 + Defesa × 1,0)`. Ela existe para tornar o contrato funcional e testável; coeficientes e fórmula final continuam **PENDENTES DE BALANCEAMENTO**.

#### Velocista

Se existir apenas **um** Guerreiro na segunda linha, ele recebe bônus fixo/configurável de Velocidade de Ataque. Se a condição deixar de ser verdadeira, o bônus deixa de se aplicar. Valor: **PENDENTE DE BALANCEAMENTO**.

### Retaguarda

#### Atirador de Elite

Guerreiros com o papel `Atirador`, quando posicionados exclusivamente na última linha (`PlayerBackColumn`), recebem Chance de Crítico adicional. A penúltima linha não satisfaz esta condição. Valor: **PENDENTE DE BALANCEAMENTO**.

#### Concentração

Guerreiros posicionados nas duas linhas traseiras recebem maior geração/regeneração de Mana. Valor: **PENDENTE DE BALANCEAMENTO**. A regra geral de Mana continua em [[Sistema de Mana]].

### Legião

#### Unidos

Quanto mais próximos os Guerreiros estiverem uns dos outros, maior o fortalecimento. A fórmula de proximidade e os valores são **PENDENTES DE BALANCEAMENTO**.

#### Em Fila

Ao escolher a Doutrina, uma linha horizontal é sorteada **uma única vez**. Essa mesma linha permanece válida até o fim da partida; Guerreiros posicionados nela recebem o bônus. A linha não muda entre rodadas. Tipo e valor do bônus: **PENDENTES DE BALANCEAMENTO**.

### Dispersão

#### Dividir e Conquistar

Quanto mais separados os Guerreiros estiverem, maior o fortalecimento. O runtime atual mede a distância Manhattan até o Guerreiro aliado mais próximo: adjacência não concede bônus; cada casa vazia entre os dois concede `+4% de Ataque`, até o teto provisório de `+16%`. Magnitude, teto e fórmula final continuam **PENDENTES DE BALANCEAMENTO**.

#### Linhas Rompidas

`Linhas Rompidas` é o nome canônico atual. Se nenhum Guerreiro estiver alinhado horizontalmente ou verticalmente com outro Guerreiro, o exército recebe fortalecimento. Qualquer par compartilhando a mesma linha **ou** a mesma coluna invalida a condição para todo o exército. O tipo e o valor do fortalecimento são **PENDENTES DE BALANCEAMENTO**.

### Elite

#### Convocação

Aumenta a chance de Guerreiros de raridade superior aparecerem na oferta. Não cria um pool limitado e não consome cópias de um estoque global. O pool de cards permanece ilimitado conforme [[Phase 7B - Economia Cartas Base]]. Intensidade: **PENDENTE DE BALANCEAMENTO**.

#### Poder Comum

Fortalece Guerreiros de raridade baixa, especialmente os Comuns. Atributos e valores: **PENDENTES DE BALANCEAMENTO**.

### Economia

#### Ganancioso

Aumenta a geração de Ouro durante a partida. Fórmula e valores: **PENDENTES DE BALANCEAMENTO**.

#### Cupom de Economia

Reduz o custo de compra de Guerreiros/cartas. Não afeta Soldados normais da Base. Percentual, arredondamento e demais valores: **PENDENTES DE BALANCEAMENTO**.

### Base

#### Mais Soldados

Afeta exclusivamente os Soldados normais automáticos da Base:

- a Base começa com mais Soldados normais que o padrão;
- cada evolução fornece `+1 Soldado normal adicional` em relação à progressão padrão.

A quantidade inicial adicional, se distinta do incremento já definido, continua **PENDENTE DE BALANCEAMENTO**. A progressão padrão da Base permanece em [[Phase 7B - Economia Cartas Base]].

#### Mais Poder

Mantém a quantidade padrão de Soldados normais. Cada upgrade da Base fortalece esses Soldados mais do que a progressão padrão. Os valores exatos são **PENDENTES DE BALANCEAMENTO**.

### Matriz canônica das Doutrinas

| Tópico | Doutrina 1 | Doutrina 2 |
| --- | --- | --- |
| Vanguarda | Escudo Humano | Velocista |
| Retaguarda | Atirador de Elite | Concentração |
| Legião | Unidos | Em Fila |
| Dispersão | Dividir e Conquistar | Linhas Rompidas |
| Elite | Convocação | Poder Comum |
| Economia | Ganancioso | Cupom de Economia |
| Base | Mais Soldados | Mais Poder |

---

## Conselho de Guerra

### Frequência, força e participantes

Existem exatamente dois Conselhos por partida:

```text
Conselho I  → rodada 4
Conselho II → rodada 20
```

Ambos têm a mesma força. Não existe escalonamento automático do Conselho II. Somente jogadores ainda vivos participam.

### Momento dentro da rodada

```text
combate
→ resultado
→ dano da Base
→ ranking atualizado
→ Conselho
→ próxima Preparação
```

As regras autoritativas de dano e ranking estão em [[Phase 7D - Base Dano Ranking]].

### Ordem de escolha

A prioridade é resolvida nesta ordem:

1. menor Vida da Base;
2. em empate, melhor posição no ranking;
3. permanecendo empate, RNG determinístico.

### Oferta e exclusividade

Cada Conselho apresenta `10 opções únicas`, selecionadas de um pool geral. Quando uma opção é escolhida, ela desaparece para os demais jogadores.

- a mesma recompensa não pode aparecer duas vezes no mesmo Conselho;
- uma recompensa pode reaparecer no outro Conselho da mesma partida;
- não existe opção de recusar a recompensa.

### Timer e escolha automática

O jogador tem tempo limitado para escolher. O tempo exato é **PENDENTE DE PLAYTEST**.

Se o tempo acabar, o jogo escolhe uma das opções ainda disponíveis usando o RNG determinístico da partida. Duração, seed derivada, escolha e telemetria estão centralizadas no fluxo autoritativo; o valor de duração continua configurável e sujeito a playtest.

### Pool V1 / provisório

O pool atual possui `20 recompensas provisórias` em cinco famílias:

```text
Economia
Exército
Formação
Recuperação
Manipulação de Cartas
```

Estas recompensas podem virar finais ou ser substituídas posteriormente. Portanto, o catálogo abaixo é explicitamente **POOL V1 / PROVISÓRIO**.

#### Economia

| Recompensa | Efeito aprovado |
| --- | --- |
| Cofres Abertos | concede Ouro imediatamente |
| Pagamento Adiantado | concede Ouro extra na próxima Preparação |
| Liquidação Militar | concede pequeno desconto temporário em Guerreiros |
| Negócio Favorável | aplica desconto maior a uma compra |

#### Exército

| Recompensa | Efeito aprovado |
| --- | --- |
| Fúria de Guerra | pequeno bônus de Ataque no próximo combate |
| Reforço de Aço | pequeno bônus de Defesa no próximo combate |
| Preparados para Lutar | Guerreiros começam o próximo combate com Mana adicional |
| Veteranos | pequeno bônus permanente de Vida |

#### Formação

| Recompensa | Efeito aprovado |
| --- | --- |
| Linha Fortificada | primeira linha começa o próximo combate com `Shield` |
| Cobertura Traseira | duas linhas traseiras recebem pequena Defesa no próximo combate |
| Ataque Coordenado | Guerreiros adjacentes recebem pequeno bônus ofensivo no próximo combate |
| Posições Preparadas | Guerreiros que mantêm sua posição inicial recebem pequeno bônus no próximo combate |

#### Recuperação

| Recompensa | Efeito aprovado |
| --- | --- |
| Reparos de Emergência | recupera Vida da Base imediatamente |
| Barreira de Reserva | reduz o dano da próxima derrota |
| Reforços da Base | concede Soldados normais adicionais na próxima batalha |
| Último Recurso | cura maior da Base quando ela estiver abaixo de determinado percentual |

#### Manipulação de Cartas

| Recompensa | Efeito aprovado |
| --- | --- |
| Requisição Militar | recebe um Guerreiro aleatório |
| Escolha do Arsenal | escolhe um Guerreiro entre algumas opções |
| Renovar Estoque | atualização gratuita da oferta |
| Pedido Prioritário | a próxima oferta aumenta a chance de raridade superior |

### Escala e duração

Uma recompensa pode ser:

```text
IMEDIATA
PRÓXIMA RODADA
PERSISTENTE LEVE
```

A Doutrina continua sendo o sistema permanente de maior impacto. O Conselho não deve competir com ela. Todos os valores, o percentual de ativação do `Último Recurso`, quantidades não fechadas e durações não explicitadas acima continuam **PENDENTES DE BALANCEAMENTO/PLAYTEST**.

---

## Fratura Dimensional

### Ativação

```text
rodada 10 → aviso
rodada 11 → ativação
```

A partir da rodada 11, três casas especiais surgem para **cada** jogador e permanecem até o fim da partida.

### Sorteio individual

O sorteio não é igual para todos. Cada participante recebe:

```text
suas próprias 3 casas
+
seus próprios 3 bônus
```

A sorte faz parte da mecânica, e o jogador deve adaptar sua estratégia ao resultado recebido.

### Regras das casas

- são sempre três posições diferentes;
- uma posição não pode receber dois bônus;
- os bônus podem se repetir entre as três posições;
- somente casas válidas para Guerreiros entram no sorteio;
- casas ou áreas reservadas aos Soldados normais nunca são elegíveis.

Exemplo válido:

```text
Casa A → Ataque
Casa B → Ataque
Casa C → Ataque
```

### O bônus pertence à casa

O bônus não pertence permanentemente ao Guerreiro:

```text
Guerreiro entra → buff ativo
Guerreiro sai → buff removido
outro Guerreiro entra → novo Guerreiro recebe
```

A casa permanece especial até o fim da partida.

### Pool atual de bônus

```text
Ataque
Defesa
Vida Máxima
Velocidade de Ataque
Chance de Crítico
Roubo de Vida
Mana Inicial
Geração de Mana
```

Todos os valores são **PENDENTES DE BALANCEAMENTO**.

### Igualdade × Fratura

A regra canônica recomendada atual é:

> Igualdade não deve usar o buff temporário da Fratura para determinar o `Strongest Attribute`.

Isso evita que a Fratura multiplique indiretamente a Igualdade pelo exército inteiro. O runtime aplica essa separação por fontes nomeadas, e o teste dirigido atual confirmou que a referência da Igualdade não é inflada pela Fratura.

---

## Pendências declaradas

Não estão fechados neste checkpoint:

- valores e fórmulas numéricas finais das 14 Doutrinas; as fórmulas provisórias executáveis não constituem balanceamento aprovado;
- tempo de escolha do Conselho;
- números e eventuais durações ainda não explicitadas do pool V1;
- valores dos oito bônus da Fratura;
- ajustes das rodadas `4 / 11 / 20` após novas partidas completas;
- tuning definitivo da ponderação dos efeitos estratégicos no fallback e nas decisões dos bots.

Nenhuma dessas lacunas autoriza inferir uma regra nova. Elas devem permanecer em [[Pendências de Balanceamento]] até decisão ou playtest.

## Critérios documentais de aceite da 7E

- `7 tópicos / 14 Doutrinas`, sem `Enxame` independente;
- escolha de uma Doutrina permanente entre duas do tópico sorteado;
- Conselhos nas rodadas `4` e `20`, com mesma força;
- ordem de escolha e `10 opções únicas` documentadas;
- pool V1 com 20 recompensas provisórias;
- aviso da Fratura na rodada `10` e ativação na `11`;
- três casas e três bônus sorteados individualmente por jogador;
- células de Soldados normais excluídas;
- buff pertencente à casa;
- interação Igualdade × Fratura registrada para validação.

Os fluxos executáveis correspondentes fazem parte do gate em [[Phase 7H - E2E]].

Estado do gate técnico em 06/09/2026: **todos os critérios documentais acima foram comprovados no Prompt 3/4**. O teste manual de Smuri Nex e o E2E final da 7H continuam necessários.
