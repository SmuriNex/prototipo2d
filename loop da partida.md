# Loop da partida

## Início

1. Escolher `Terras do Faraó` ou `Era do Vapor`.
2. Criar 8 participantes com 100 de Vida.
3. Iniciar com 10 de Ouro, Base nível 1, 5 Soldados comuns e mão de 5 cartas.

## Rodada

1. **Preparação — 30 s:** completar a mão, posicionar/evoluir Guerreiros e consultar o adversário.
2. **Combate — 8 s:** bloquear input; exércitos buscam o inimigo mais próximo, movem e atacam automaticamente.
3. **Resultado — 4 s:** comparar sobreviventes e Vida restante, aplicar dano e atualizar a classificação.
4. Conceder 5 de Ouro a partir da segunda rodada e iniciar novo pareamento.

## Dano provisório

`Dano = 4 + (diferença de sobreviventes × 3)`

Se o derrotado estava defendendo, multiplicar por `1,5` e arredondar para cima. Empate em quantidade usa a soma da Vida; empate total não causa dano.

## Fim

Jogadores com Vida 0 são eliminados. Ao restar um participante, a partida termina e reinicia após 8 segundos no protótipo. Os sete adversários e seus confrontos externos ainda são simulados.
