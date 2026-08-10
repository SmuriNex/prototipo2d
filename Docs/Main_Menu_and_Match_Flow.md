# Menu principal e fluxo da partida

## Estado implementado

O mapa padrão do jogo e o mapa inicial do Editor são `/Game/Core/L_MainMenu`. Ele usa `ANSMainMenuGameMode` e `UNSMainMenuWidget`, mantém o cursor ativo e apresenta o nome público **DIMENSIONAL COLLISION**. Assim, tanto o executável quanto abrir o `.uproject` e apertar Play começam pelo menu.

Entradas atuais:

- **Jogar**: abre `/Game/Core/L_Board2D`, onde ocorre a seleção das quatro Facções.
- **Tutorial**: abre o tabuleiro com a opção `Tutorial=1`, preparada para o Marco H.
- **Estatísticas**: apresenta o destino da telemetria local; integração completa pertence ao Marco M.
- **Configurações**: apresenta o destino das opções; persistência pertence ao Marco I.
- **Créditos**: exibe os créditos do protótipo.
- **Sair**: encerra pelo fluxo normal da Unreal.

## Identidade visual

O menu segue o contrato [[Docs/Direcao_de_Arte_2D]]: formas 2D simples, fundo azul-marinho, dourado discreto e quatro filetes com as cores das Facções. Ele não introduz personagens ou cenários de outro estilo.

## Teste

`-MainMenuFlowTest` valida título, seis ações, cursor e destino de Jogar, salva `Saved/Screenshots/MainMenu.png` e encerra com `MAINMENUFLOWTEST_SUCCESS`.

## Próxima entrega do mesmo marco

A introdução **Preparando Colisão**, a contagem 3–2–1 e a tela final persistente ainda estão em implementação. O Marco F não deve ser marcado como concluído antes desses itens e dos testes `MatchIntroScreenTest` e `MatchEndScreenTest`.
