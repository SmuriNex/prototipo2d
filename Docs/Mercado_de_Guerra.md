# Mercado de Guerra

## Agenda

O Mercado de Guerra acontece após as rodadas 5, 9 e 13. A agenda, duração de 75 segundos, atraso visual dos bots e composição das ofertas ficam em `gameplay_balance.json`.

## Ofertas compartilhadas

Cada Mercado cria oito ofertas compartilhadas:

- cinco reforços de Guerreiro NV1;
- um Campo NV1;
- um pacote de 6 de Ouro;
- uma recompensa especial: Vale de Base ou Reserva de Ouro.

As cartas são resolvidas para a Facção de quem as escolhe. Com a mão cheia, a recompensa entra em uma fila e ocupa o primeiro espaço livre, sem ultrapassar o limite de cinco cartas.

O Vale concede 4 de desconto na próxima evolução válida da Base e só é consumido quando a evolução acontece. A Reserva de Ouro concede Ouro imediatamente.

## Ordem e bots

Somente participantes vivos escolhem. Menor Vida escolhe primeiro; em empate, usa-se a posição/seed determinística provisória. Cada oferta é consumida uma vez, e bots fazem sua escolha com atraso visual. Ao terminar todos os turnos, a partida volta à Preparação.

## Valores iniciais

- ofertas: 8;
- Guerreiros: 5;
- Campos: 1;
- Ouro: 6;
- desconto do Vale: 4;
- duração: 75 segundos;
- atraso de bot: 0,65 segundo.
