# Como testar o protótipo

1. Abra `MeuProjeto/MeuProjeto.uproject` no Unreal Engine 5.7.
2. Abra `Content/Core/L_Board2D` e execute em PIE.
3. Escolha um dos dois decks com o mouse.
4. Confirme que a mão contém 3 Guerreiros, 1 Suporte e 1 Campo.
5. Na Preparação, arraste um Guerreiro para um slot aliado livre.
6. Arraste uma cópia idêntica NV1 sobre outra na mão ou sobre a unidade para formar NV2.
7. Aguarde o Combate e confirme cinco Soldados inimigos entrando e cada Soldado se movendo individualmente.

## Resultado esperado

- Cursor permanece visível.
- Ouro é cobrado somente no primeiro posicionamento.
- Guerreiro evolui até NV5; Campo até NV3; Suporte não evolui.
- Input de posicionamento fica bloqueado no Combate.
- Resultado da rodada atualiza Vida e classificação.

Para código C++ alterado com o Editor aberto, use Live Coding (`Ctrl+Alt+F11`) ou reabra o projeto quando for conveniente.
