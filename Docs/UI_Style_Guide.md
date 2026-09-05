# Guia de Estilo da UI — Dimensional Collision

> [!note] ESCOPO DA UI
> Os padrões funcionais de legibilidade continuam úteis. Qualquer regra dependente da antiga arte 2D é legado; a estrutura atual é arena fullscreen com HUD overlay, conforme [[Arquitetura 2.5D]]. A Fase 6D está concluída e 7A + 7B estão implementadas tecnicamente; 7C–7H seguem pendentes. A Art Bible final será fechada somente na Fase 9.

Contratos funcionais da interface planejada: [[Phase 7E - Eventos Macro|Doutrina, Conselho e Fratura]], [[Phase 7C - Pareamento Scouting Ghost|pareamento e scouting]] e [[Phase 7G - Menu Eliminacao Resultados|menu, configurações e resultados]].

## Princípios

- O tabuleiro é o foco. A interface só cobre a arena durante uma decisão obrigatória.
- A leitura tem três níveis: partida sempre visível, decisão imediata e detalhe sob demanda.
- Azul-carvão é a base global. Ouro envelhecido indica decisão importante; teal indica estratégia; verde, âmbar e vermelho comunicam estado.
- Usar contorno escuro estável, cantos discretos e preenchimentos chapados. Não usar foto, PBR, vidro realista, gradiente complexo ou painel cinza de ferramenta.
- Cor de facção aparece em elementos locais; ela não recolore o HUD inteiro.

## Tokens centrais

Os tokens vivem em `UI/Style/NSUIStyle` e substituem cores e tamanhos repetidos nos widgets.

| Token | Uso |
| --- | --- |
| `Ink` | fundo de modal obrigatório e contorno profundo |
| `Panel`, `PanelRaised`, `PanelSoft` | superfícies globais em três níveis |
| `Text`, `MutedText` | texto principal e secundário |
| `Gold` | decisão importante, Conselho e destaque |
| `Teal` | estratégia, confirmação e jogador em turno |
| `Success`, `Warning`, `Danger` | positivo, alerta e risco |
| `CategoryColor(CategoryId)` | acento data-driven de Doutrina e Conselho |

Texto primário não deve cair abaixo de 9 pt lógico em 1280×720. Hierarquia vem de tamanho, espaço e contraste, não de caixas aleatórias.

## HUD persistente

A barra superior mostra rodada, fase/cronômetro, Vida, Ouro, jogadores vivos e o estado do próximo adversário. A identidade do adversário permanece **oculta durante quase toda a Preparação** e só é revelada nos **últimos 5 segundos**. Durante essa janela, o reposicionamento continua permitido; em `0`, o board trava e o combate começa. Vida e Ouro pulsam brevemente quando mudam. O cronômetro entra em alerta aos 10 segundos e em estado crítico aos 5.

A lateral mostra os oito participantes, posição, Vida e estado. Jogador local, observado, atual no Conselho, já escolhido e eliminado possuem rótulo e aparência distintos. O rótulo de adversário só pode identificar alguém depois da revelação autorizada nos 5 segundos finais. O badge de Doutrina só aparece após uma escolha pública.

## Doutrina de Guerra

A roleta apenas revela a categoria já sorteada pelo backend. Ela nunca chama RNG, cria opção ou altera seed.

1. Os sete tópicos canônicos giram por cerca de 2–3 segundos.
2. O ponteiro revela a categoria real.
3. Aparecem as duas variantes reais.
4. O primeiro clique destaca; o segundo confirma pelo `GameMode`.
5. A tela passa ao estado de espera até a transição normal.

Cartas mostram categoria, nome, descrição e duração em linguagem humana. Tags, IDs, seed e pesos de bot não são texto de jogo.

## Conselho de Guerra V2

Cada Conselho apresenta `10 opções únicas` selecionadas do pool geral, a ordem de escolha e o jogador atual. Cada participante escolhe exatamente `1` recompensa entre as opções ainda disponíveis; após a escolha, ela desaparece para os demais. As famílias do pool usam estilo data-driven, sem reutilizar quantidades ou grades antigas como regra funcional. Uma recompensa consumida informa quem a escolheu; uma sinergia local recebe badge humano.

Uma carta só é interativa na vez local e enquanto estiver disponível. A confirmação em dois cliques encaminha apenas o índice para a validação autoritativa. Não existe recusa da recompensa; se o timer expirar, o jogo escolhe uma das opções restantes conforme [[Phase 7E - Eventos Macro]]. O backdrop bloqueia o tabuleiro e não fecha por ESC ou clique fora.

## Resultado, inspeção e Base

O resultado de uma rodada é uma ficha compacta no topo da arena, com vitória/derrota, MVP, métricas e expansão curta. Ele nunca deve cobrir o tabuleiro inteiro nem bloquear input após a fase. Esse feedback intermediário não substitui a tela de resultado final da partida definida para a Fase 7G.

A inspeção usa o retrato já resolvido pelo `VisualId`, Vida/Escudo, atributos, ação, desempenho, sinergias e efeitos. Estados vazios ocupam uma linha compacta. A UI não inventa arte ou metadados ausentes.

A Base permanece integrada ao cenário. O tooltip contextual mostra nível, soldados, força, raridades, custo e confirmação, sempre limitado à viewport.

## Responsividade e movimento

Microanimações de 120–300 ms explicam mudança de estado: elevação no hover, pulso de valor, entrada de modal e toast. Não usar movimento decorativo permanente.

Todo layout deve ser validado em 1280×720 e 1920×1080. `FNSBoardScreenLayout` continua sendo a geometria compartilhada entre HUD e controle de input.

## Checklist

- A informação importante está legível sem painel extra?
- O widget usa o design system central?
- O estado vem de uma fonte existente e não de regra duplicada no widget?
- Há tag, ID ou termo técnico exposto? Se houver, remover.
- O painel funciona em 720p e não deixa clique atravessar modal obrigatório?
- Qualquer arte futura mantém a linguagem visual global coerente e segue a Art Bible final quando ela for aprovada?
