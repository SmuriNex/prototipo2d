# Menu principal e fluxo da partida

> [!note] ESCOPO ATUAL
> O fluxo implementado descrito abaixo continua sendo o ponto de entrada atual. A Fase 6D está **CONCLUÍDA** e 7A + 7B estão implementadas tecnicamente. O novo menu/resultados de [[Phase 7G - Menu Eliminacao Resultados|7G]] continua pendente.

## Estado implementado

O mapa padrão do jogo e o mapa inicial do Editor são `/Game/Core/L_MainMenu`. Ele usa `ANSMainMenuGameMode` e `UNSMainMenuWidget`, mantém o cursor ativo e apresenta o nome público **DIMENSIONAL COLLISION**. Assim, tanto o executável quanto abrir o `.uproject` e apertar Play começam pelo menu.

Entradas atuais:

- **Jogar**: abre `/Game/Core/L_Board25D_Prototype`, mapa atual do Rework, onde ocorre a seleção das quatro Facções.
- **Tutorial**: abre o tabuleiro com a opção `Tutorial=1` no fluxo atual.
- **Estatísticas**: apresenta o destino da telemetria local do protótipo; não substitui o resultado final planejado para a Fase 7.
- **Configurações**: apresenta o destino atual das opções; ainda não representa as configurações funcionais exigidas pela Fase 7G.
- **Créditos**: exibe os créditos do protótipo.
- **Sair**: encerra pelo fluxo normal da Unreal.

## Identidade visual

O menu deve permanecer coerente com o restante do produto e não introduzir linguagem visual isolada. A Art Bible final 3D ainda será fechada na Fase 9; a arquitetura vigente está em [[Arquitetura 2.5D]].

## Contrato planejado da Fase 7G — ainda não implementado

O redesenho da Fase 7 deve organizar a tela inicial nestas categorias principais:

```text
CAMPANHA
MULTIPLAYER
CONFIGURAÇÕES
SAIR
```

Campanha e Multiplayer podem aparecer como estrutura preparada, sem exigir o conteúdo completo desses modos nesta fase. Configurações deve ser funcional e oferecer as sub-abas Áudio, Gráficos e Idioma. O caminho normal da interface deve levar à escolha de facção sem console, cheat ou comando de debug.

## Teste

`-MainMenuFlowTest` valida título, seis ações, cursor e destino de Jogar, salva `Saved/Screenshots/MainMenu.png` e encerra com `MAINMENUFLOWTEST_SUCCESS`.

## Roadmap

A Fase 6C e a Fase 6D estão concluídas. A Fase 6D consolidou o roster oficial de `40 Guerreiros V2`. A Fase 7 está em andamento com 7A + 7B implementadas tecnicamente; 7C–7H continuam pendentes. Consulte [[Roadmap Rework 2.5D]] e [[Phase 7 - Overview]].
