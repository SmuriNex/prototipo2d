# Como testar o protótipo

## Abrir o produto pelo começo

1. Execute o projeto sem informar mapa. O mapa padrão deve ser `/Game/Core/L_MainMenu`, não o tabuleiro.
2. Confira o título **DIMENSIONAL COLLISION**, o cursor e as seis ações.
3. Clique em **Jogar** para abrir a seleção das quatro Facções no tabuleiro.
4. Automação: `-MainMenuFlowTest -ForceRes -ResX=1280 -ResY=720` gera `Saved/Screenshots/MainMenu.png` e o marker `MAINMENUFLOWTEST_SUCCESS`.

## Evoluções ramificadas NV3/NV5

1. Funda quatro cópias do mesmo Guerreiro até NV3. A escolha de dois caminhos deve abrir; você pode decidir ou minimizar e reabrir durante a Preparação.
2. Escolha um caminho e confira a mudança real de atributos/habilidade na ficha. A carta e o Actor devem mostrar o mesmo nome de especialização.
3. Tente fundir dois NV3 de caminhos diferentes: a ação deve ser rejeitada sem consumir carta/Ouro. Com caminhos iguais, evolua até NV5 e confirme **Poder Máximo** ativo.
4. Testes: `-SpecializationGameplayTest`, `-SpecializationPersistenceTest`, `-SpecializationMergeRulesTest`, `-SpecializationBotTest`, `-FourFactionSpecializationTest`, `-CapstoneRuntimeTest` e `-SpecializationUXTest -TestDeck=Steam`.
5. Evidências: [[Docs/Checkpoints/2026-08-09_Productization_DE_Specializations]].

## Productização visual: sprites, ficha, Conselho e Base

- `-EntityInspectionUXTest -TestDeck=Steam -ForceRes -ResX=1280 -ResY=720` captura a ficha real. Repita em 1280x800, 1920x1080 e 2560x1080.
- `-StrategicUITest=CouncilTarget -TestDeck=Steam` captura a escolha de alvo com retrato e dados.
- `-BaseInteractionVisualTest -TestDeck=Steam` captura o tooltip contextual e a confirmação de upgrade sem duplicar a arte da Base.
- Evidências do Marco C: `Docs/Checkpoints/2026-08-09_Productization_C_Inspection_Council_Base.md`.

## Correções de sprite e inspeção

1. Durante o Combate, observe unidades derrotadas: barras e marcas desaparecem imediatamente e o corpo dissipa sem pés, armas ou capacetes soltos.
2. Deixe um lado sem Soldados e Guerreiros. O Combate deve encerrar corretamente quando a última unidade for eliminada.
3. Clique em uma unidade para abrir as informações e depois clique em um slot vazio ou na mão. O painel deve fechar.

Testes automatizados correspondentes: `-SpriteIntegrityTest`, `-UnitCombatTest` e `-EntityInspectionTest`.

1. Abra `MeuProjeto/MeuProjeto.uproject` no Unreal Engine 5.7 e execute `Content/Core/L_Board2D` em PIE.
2. Escolha uma Facção com o mouse e confirme que o cursor continua visível.
3. Observe mãos iniciais diferentes entre execuções; nenhuma carta de Suporte deve aparecer.
4. Na Preparação, arraste Guerreiros. O quinto Guerreiro deve ser rejeitado sem gasto.
5. Funda Guerreiros iguais e de mesmo nível. A fusão na mão é gratuita; ao arrastar a cópia da mão sobre um Guerreiro implantado, confira que o custo da cópia é descontado. Guerreiro chega ao NV5; Suportes estão suspensos do pool jogável.
6. Clique com o botão direito numa carta da mão e confirme o descarte por `+0 Ouro`. Clique com o botão direito num Guerreiro implantado e confirme a venda imediata com reembolso. Tente novamente no Combate e confirme o bloqueio.
7. Clique em outro participante na lista durante a Preparação. A mão deve sumir e nenhuma interação deve alterar o tabuleiro observado; clique em você para voltar.
8. Aguarde uma rodada de defesa e uma de ataque. Na invasão, confirme mudança para o cenário do defensor, formação espelhada, Soldados/Guerreiros viajando e sua Base ficando em casa.
9. Confirme sinergias aproximando os pares descritos em [[Docs/Inspecao_Sinergias]]. O rótulo deve aparecer uma vez e sumir ao separar.

## Resultado esperado

- Compras infinitas mostram raridade e não reduzem contador de monte.
- Ouro, mão e Actors permanecem intactos após qualquer ação inválida.
- Soldados no mesmo slot lógico movem-se e atacam individualmente.
- O combate considera somente Soldados e Guerreiros vivos ao determinar sobreviventes e dano da rodada.
- Depois da invasão, o tabuleiro local reaparece sem unidades duplicadas.
- Vida e classificação são atualizadas ao final da rodada.

## Impacto, painel e áudio inicial

1. Coloque um Guerreiro de ataque à distância em combate. No disparo, a barra de Vida do alvo deve permanecer igual; ela muda apenas quando o projétil chega.
2. Clique em uma unidade. A ficha deve trazer identidade, função, Vida/Escudo, atributos, combate recente, sinergias/efeitos e valor de venda sem esconder a maior parte do tabuleiro. Clique em um espaço vazio para fechá-la.
3. Com o som do sistema ativo, observe ataques, impactos, críticos, cura/escudo, evolução e morte. Os sons devem ser curtos, discretos e sincronizados ao evento apresentado; rajadas repetidas não devem virar ruído contínuo.
4. Observe ao menos dois bots por algumas rodadas. Seus Guerreiros, Ouro e Base devem evoluir e persistir como os do jogador; a estratégia pode diferir, mas não pode obter recursos ou cartas fora das regras.

## Automação

Os testes obrigatórios e regressões estão listados no [[README]]. `BoardVisualTest -TestDeck=Pharaoh|Steam` grava `MeuProjeto/Saved/Screenshots/Board2D.png`. Testes de hitbox/drag devem usar renderização real (`-RenderOffscreen`), não `-NullRHI`. As regressões desta camada são `-BotParityTest`, `-UnitCombatTest`, `-EntityInspectionTest` e `-AudioLayerTest`.

Mudanças de classes refletidas C++ exigem recompilação completa; Live Coding não substitui reinício para toda alteração de layout/UCLASS.
