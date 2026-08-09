# Loop da partida

## Início

1. Escolher `Terras do Faraó` ou `Era do Vapor`.
2. Criar 8 participantes com 100 de Vida.
3. Iniciar com 10 de Ouro, Base nível 1, 5 Soldados comuns e mão de 5 cartas.

## Rodada

1. **Preparação — 30 s:** completar a mão, posicionar/evoluir Guerreiros, usar Campos permitidos e consultar o adversário. A renda normal é concedida a partir da segunda rodada; efeitos recorrentes do Conselho, quando existirem, são aplicados nesta entrada de Preparação.
2. **Combate — 8 s:** bloquear input; exércitos buscam o inimigo mais próximo, movem e atacam automaticamente.
3. **Resultado — 4 s:** comparar sobreviventes e Vida restante, aplicar dano, atualizar a classificação e persistir os tabuleiros.
4. **Conselho de Guerra — 40 s, somente após as rodadas 3, 6, 9 e 12:** cada participante vivo recebe três Diretivas próprias. O jogador confirma uma delas ou recebe um autopick seguro quando o tempo acaba; bots resolvem suas escolhas pelo mesmo sistema. Depois da confirmação, começa a Preparação da rodada seguinte.
5. Nas rodadas sem Conselho, o Resultado segue diretamente para a Preparação seguinte e para o novo pareamento.

O Mercado de Guerra não é uma etapa ativa do loop.

## Dano provisório

`Dano = 4 + (diferença de sobreviventes × 3)`

Se o derrotado estava defendendo, multiplicar por `1,5` e arredondar para cima. Empate em quantidade usa a soma da Vida; empate total não causa dano.

## Fim

Jogadores com Vida 0 são eliminados. Ao restar um participante, a partida termina e reinicia após 8 segundos no protótipo. Os sete adversários mantêm tabuleiro e estado estratégico persistentes; confrontos externos ainda usam uma resolução abreviada baseada nesses estados.

## Estado de validação

O Conselho de Guerra já está descrito como a etapa pretendida no código do Marco 3, mas seu fluxo completo ainda requer validação automatizada e visual antes de ser considerado aprovado. Ver [[Docs/Conselho_de_Guerra]].
