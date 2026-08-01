# Como testar o protótipo

## Correções de sprite, Campos e inspeção

1. Durante o Combate, observe unidades derrotadas: barras e marcas desaparecem imediatamente e o corpo dissipa sem pés, armas ou capacetes soltos.
2. Deixe um lado sem Guerreiros, mas com uma estrutura ou magia de Campo. O Combate deve continuar até o último Campo ser destruído.
3. Clique em uma unidade ou Campo para abrir as informações e depois clique em um slot vazio ou na mão. O painel deve fechar.

Testes automatizados correspondentes: `-SpriteIntegrityTest`, `-CombatFieldPersistenceTest` e `-EntityInspectionTest`.

1. Abra `MeuProjeto/MeuProjeto.uproject` no Unreal Engine 5.7 e execute `Content/Core/L_Board2D` em PIE.
2. Escolha uma Facção com o mouse e confirme que o cursor continua visível.
3. Observe mãos iniciais diferentes entre execuções; nenhuma carta de Suporte deve aparecer.
4. Na Preparação, arraste Guerreiros e Campos. O quinto Guerreiro e terceiro Campo devem ser rejeitados sem gasto.
5. Funda cartas iguais e de mesmo nível na mão e sobre Actors implantados. Guerreiro chega ao NV5 e Campo ao NV3; Suportes estão suspensos do pool jogável.
6. Pressione `C` sobre um Guerreiro: a estrela de Campeão aparece e a moeda some.
7. Pressione `Delete` duas vezes sobre Guerreiro/Campo: primeiro aparece o valor, depois ocorre a venda. Tente novamente no Combate e confirme o bloqueio.
8. Clique em outro participante na lista durante a Preparação. A mão deve sumir e nenhuma interação deve alterar o tabuleiro observado; clique em você para voltar.
9. Aguarde uma rodada de defesa e uma de ataque. Na invasão, confirme mudança para o cenário do defensor, formação espelhada, Soldados/Guerreiros viajando e seus Campos/Base ficando em casa.
10. Confirme sinergias aproximando os pares descritos em [[Docs/Campeao_Venda_Sinergias]]. O rótulo deve aparecer uma vez e sumir ao separar.

## Resultado esperado

- Compras infinitas mostram raridade e não reduzem contador de monte.
- Ouro, mão e Actors permanecem intactos após qualquer ação inválida.
- Soldados no mesmo slot lógico movem-se e atacam individualmente.
- Campo defensivo pode afetar a luta e ser atacado quando bloqueia passagem.
- Depois da invasão, o tabuleiro local reaparece sem unidades duplicadas.
- Vida e classificação são atualizadas ao final da rodada.

## Automação

Os dez testes obrigatórios e regressões estão listados no [[README]]. `BoardVisualTest -TestDeck=Pharaoh|Steam` grava `MeuProjeto/Saved/Screenshots/Board2D.png`. Testes de hitbox/drag devem usar renderização real (`-RenderOffscreen`), não `-NullRHI`.

Mudanças de classes refletidas C++ exigem recompilação completa; Live Coding não substitui reinício para toda alteração de layout/UCLASS.
