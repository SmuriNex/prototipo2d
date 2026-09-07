---
tags:
  - dimensional-collision
  - rework25d
  - phase7
  - ui
---

# Phase 7G — Menu, Eliminação e Resultados

> [!important] IMPLEMENTADA TECNICAMENTE — 06/09/2026
> Menu, configurações suportadas, localização inicial, eliminação, spectator, resultado e replay foram implementados e validados no runtime. A direção futura da arena permanece apenas documentada e não autoriza um mapa novo neste checkpoint.

## Navegação

[[Phase 7 - Overview|Overview]] · [[Phase 7A - Estrutura da Partida|7A Estrutura da Partida]] · [[Phase 7B - Economia Cartas Base|7B Economia, Cartas e Base]] · [[Phase 7C - Pareamento Scouting Ghost|7C Pareamento, Scouting e Ghost]] · [[Phase 7D - Base Dano Ranking|7D Base, Dano e Ranking]] · [[Phase 7E - Eventos Macro|7E Eventos Macro]] · [[Phase 7F - Bots|7F Bots]] · **[[Phase 7G - Menu Eliminacao Resultados|7G Menu, Eliminação e Resultados]]** · [[Phase 7H - E2E|7H E2E]]

Documentos canônicos relacionados: [[Rework 2.5D]], [[Roadmap Rework 2.5D]], [[Arquitetura 2.5D]], [[Gameplay V2]], [[Facções V2]] e [[Pendências de Balanceamento]].

## Menu principal

A tela inicial deve ser redesenhada na Fase 7 com estas categorias principais:

```text
CAMPANHA
MULTIPLAYER
CONFIGURAÇÕES
SAIR
```

`Campanha` e `Multiplayer` podem aparecer como estrutura/opção preparada. A Fase 7 não inclui a implementação completa do conteúdo desses modos.

O caminho de partida usado pelo loop atual deve permitir chegar à escolha de facção sem console, cheat ou comando de debug. O fluxo completo de aceite está em [[Phase 7H - E2E]].

## Configurações

Configurações deve ser funcional e possuir três sub-abas:

```text
Áudio
Gráficos
Idioma
```

### Áudio

Preparar no mínimo:

- Volume Geral;
- Música;
- Efeitos Sonoros.

Os três canais possuem valores persistentes locais e aplicação real. Defaults e passos continuam ajustáveis por playtest, sem autoridade sobre gameplay.

### Gráficos

Usar preferencialmente os sistemas nativos do Unreal e adaptar as opções ao que o projeto realmente suporta:

- Resolução;
- Modo de tela;
- Qualidade geral;
- Sombras;
- Efeitos;
- Anti-aliasing;
- VSync;
- Limite de FPS.

As opções expostas usam `UGameUserSettings`, aplicam e persistem resolução, modo de tela, qualidade geral, sombras, efeitos, anti-aliasing, VSync e limite de FPS. Política futura de confirmação/reversão pode ser refinada sem alterar o contrato funcional atual.

### Idioma e localização

Preparar infraestrutura de localização para os idiomas iniciais:

```text
Português
Inglês
```

Um subsystem persistente aplica `pt-BR` ou `en`, e o menu/configurações possuem os dois caminhos iniciais. A tradução integral do restante do jogo permanece trabalho futuro de localização.

## Eliminação do jogador humano

Quando a Base do jogador humano chega a `0 HP`, ele é eliminado conforme [[Phase 7D - Base Dano Ranking]] e deve receber duas opções:

```text
ASSISTIR ATÉ O FIM

SAIR DA PARTIDA
```

O jogador eliminado não volta ao pareamento, ao Conselho, a futuras decisões de Fratura ou a qualquer decisão de gameplay.

### Assistir até o fim

`ASSISTIR ATÉ O FIM` entra em `Spectator Mode`.

O espectador pode:

- trocar entre arenas;
- observar jogadores vivos;
- acompanhar combates;
- acompanhar o ranking.

O espectador não pode:

- comprar;
- vender;
- posicionar;
- participar do Conselho;
- alterar qualquer estado de gameplay.

Reutilizar, quando possível, a infraestrutura de scouting/câmera definida em [[Phase 7C - Pareamento Scouting Ghost]]. Spectator continua sendo somente leitura.

### Sair da partida

`SAIR DA PARTIDA`:

- preserva e registra a posição final já determinada pela ordem de eliminação;
- retorna ao menu principal;
- não exige que o usuário continue observando os bots.

## Encerramento e resultado final

Quando restar apenas um jogador vivo, ele é o campeão e a partida exibe a tela final.

### Ranking final

A tela deve apresentar:

```text
Ranking 1º–8º
```

A classificação dos eliminados é definida pela ordem de eliminação, e o último jogador vivo ocupa o primeiro lugar. O contrato completo está em [[Phase 7D - Base Dano Ranking]].

### Estatísticas da partida

Preparar suporte para, pelo menos:

- posição final;
- facção;
- Doutrina;
- rodadas sobrevividas;
- tempo de partida;
- vitórias;
- derrotas;
- dano total causado;
- dano total recebido;
- dano causado às Bases;
- Gold ganho;
- Gold gasto;
- Guerreiros comprados;
- maior nível alcançado;
- nível final da Base;
- jogadores eliminados.

Os valores exibidos precisam vir de estado ou telemetria reais. Quando a telemetria atual não fornecer um campo, sua instrumentação é pendência de implementação; não se devem inventar dados impossíveis de obter.

### Histórico de eliminações

Registrar eventos no formato conceitual:

```text
Rodada X
Jogador A eliminou Jogador B
```

A tela final deve poder mostrar quem eliminou quem.

### Ações finais

```text
VOLTAR AO MENU

JOGAR NOVAMENTE
```

`JOGAR NOVAMENTE` retorna à tela de escolha de facção. Não inicia automaticamente outra partida com a mesma facção.

## Direção futura da arena

> [!warning] DIREÇÃO DOCUMENTADA — NÃO IMPLEMENTAR MAPA NOVO AGORA
> Esta seção registra uma intenção para etapa futura no caminho até os personagens 3D finais. Não faz parte da alteração documental atual nem autoriza rework visual do mapa.

### Cenário como campo de batalha

A arena 2.5D atual ainda parece um tabuleiro dentro de um espaço vazio. A direção desejada é que o próprio cenário seja o campo de batalha e ocupe visualmente a tela inteira.

O jogador deve sentir que entrou naquela dimensão, não que foi colocado sobre um tabuleiro flutuante.

### Board lógico preservado

Mesmo em um cenário fullscreen, o grid lógico continua existindo. Visualmente, ele pode ficar:

- integrado ao chão;
- mais discreto;
- exposto principalmente quando necessário.

A autoridade do gameplay permanece no board/grid, conforme [[Arquitetura 2.5D]].

### Limites invisíveis de gameplay

Habilidades como:

```text
Push
Pull
Charge
Jump
```

não podem mandar unidades para fora da área jogável, sob o HUD ou para fora do mapa.

Uma etapa futura deve criar conceito equivalente a `Gameplay Bounds` / `Invisible Arena Boundary`. A geometria visual não deve ser responsável pela regra de gameplay.

### Momento futuro

O rework de arena deve ser planejado em etapa futura, antes ou como parte do caminho para os personagens 3D finais. Este checkpoint não decide mapa, geometria, arte, dimensões, bounds concretos ou cronograma além dessa direção.

## Pendências não bloqueantes

- refinamento futuro dos defaults por playtest;
- tradução integral além do menu/configurações;
- campos adicionais de telemetria ainda indisponíveis;
- design e implementação futuros da arena fullscreen integrada;
- dimensões e política concreta de `Gameplay Bounds`.

## Evidência técnica atual

- suíte dirigida: `TestLogs/Rework25D/Phase7/Phase7GHTest.log`;
- E2E: `TestLogs/Rework25D/Phase7/E2E_7H_*.log`;
- regressão: `TestLogs/Rework25D/Phase7/RegressionFinal/`;
- capturas inspecionadas: `TestLogs/Rework25D/Phase7/screenshots/`.

**7G = IMPLEMENTADA TECNICAMENTE.** O teste manual de Smuri Nex permanece recomendado antes da Fase 7.5.

## Critérios documentais de aceite da 7G

- menu com Campanha, Multiplayer, Configurações e Sair;
- Campanha/Multiplayer tratados apenas como estrutura preparada nesta fase;
- configurações funcionais de Áudio, Gráficos e Idioma;
- infraestrutura inicial para Português e Inglês;
- eliminação humana oferecendo Assistir ou Sair;
- Spectator somente leitura, com troca de arenas e ranking;
- saída preservando a colocação já definida;
- resultado final com ranking `1º–8º`, estatísticas e histórico de eliminações;
- Jogar Novamente retornando à escolha de facção;
- direção futura da arena registrada sem implementar mapa novo.

Os fluxos verificáveis correspondentes estão em [[Phase 7H - E2E]].
