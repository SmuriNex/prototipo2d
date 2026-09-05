# Log da IA

> [!warning] REGISTRO HISTÓRICO — PROTÓTIPOS ANTIGOS / BETA 2
> Preservado apenas para rastreabilidade. Para o estado atual, consulte [[Rework 2.5D]].

## 2026-07-21 — Esqueleto principal pronto

### Estado

O projeto Blueprint vazio foi convertido para um projeto C++ Unreal Engine 5.7. O módulo `MeuProjeto` compila e o `ANSGameMode` foi configurado como GameMode padrão. A estrutura solicitada existe em `Content/Core`, `Content/Blueprints/Units`, `Content/Blueprints/Cards`, `Content/Blueprints/Base` e `Content/UI`.

Validação concluída com build `MeuProjetoEditor Win64 Development` e teste automatizado `MeuProjeto.Core.Combat.RoundDamage` retornando sucesso (exit code 0).

### Implementado

- Partida autoritativa para até 8 jogadores.
- `ANSGameState` replicado com número do round e fases Waiting, Preparation, Combat, Resolution e Finished.
- `ANSPlayerState` replicado com 100 de Vida, Ouro, nível da Base, gasto/ganho de Ouro e evolução da Base.
- Base nível 1 fornece 5 soldados. As funções de quantidade e multiplicador de atributos já estão expostas a Blueprints para o futuro ator de spawn.
- Dano de derrota proporcional à diferença de sobreviventes, calculado sobre a Vida máxima.
- Penalidade adicional ao jogador que perde enquanto defendia, preservando a regra de `mecânicas do jogo.md`.
- Deck selecionado e embaralhado somente no servidor.
- Mão replicada apenas para o próprio jogador, limitada a 5 cartas e completada no início de cada preparação.
- Compra recicla o descarte quando o deck termina (decisão temporária).
- Tipos de carta: Guerreiro, Suporte e Campo. Cartas de Campo possuem a marca `bDefenseOnly`.
- Gasto de Ouro validado no servidor ao jogar uma carta.
- Combinação de duas cópias idênticas e do mesmo nível na mão, até o nível 4.
- Três cartas provisórias em C++ para permitir testes antes de existir um DataTable: `Guerreiro_Recruta`, `Suporte_GritoDeGuerra` e `Campo_Barricada`.
- Teste automatizado `MeuProjeto.Core.Combat.RoundDamage` cobrindo dano base, diferença de sobreviventes e penalidade defensiva.

### Decisões temporárias para revisão

Estes valores estão todos editáveis no GameMode/PlayerState e podem ser trocados sem reestruturar o código:

- Ouro inicial: **10**.
- Dano base por derrota: **5% da Vida máxima**.
- Dano adicional: **2% por unidade de diferença entre sobreviventes**.
- Multiplicador ao perder defendendo: **1,25x**.
- Upgrade da Base: **10 × nível atual** em Ouro.
- Base ganha **2 soldados** e **15% de atributos básicos** por nível acima do 1.
- Tamanho aceito do deck: **5 a 40 cartas**. Limites de cópias ainda não foram definidos.
- Cartas usadas vão ao descarte; quando o deck esvazia, o descarte é embaralhado novamente.
- Uma evolução feita na mão pertence à instância durante aquele ciclo. Ao ser usada e futuramente recomprada, a carta retorna ao nível 1. Precisamos decidir se upgrades devem ser permanentes durante a partida.

### Regras que ainda precisam ser definidas

- Ganho de Ouro por round, vitória/derrota, juros e limite de Ouro.
- Curva completa de níveis da Base, nível máximo e custo de cada upgrade.
- Tamanho oficial do deck e máximo de cópias de cada carta.
- Destino definitivo de cartas usadas: descarte reciclável, exílio até o fim do combate ou retorno imediato ao deck.
- Se combinar guerreiros em campo usa duas ou três cópias e como combinar uma carta da mão com uma unidade já posicionada.
- Empates e caso em que ambos terminam sem unidades vivas.
- Pareamento dos 8 jogadores e definição de quem ataca/defende a cada round.
- Momento exato e alvo permitido para cartas de Suporte e Campo. A flag defensiva já existe, mas a validação depende do futuro estado de arena/pareamento.
- O que acontece com um jogador em 0 de Vida e como é determinada a classificação final.

### Próximo bloco recomendado

Criar a arena 2D, o ator `Base`, o soldado simples e o componente de combate; depois conectar `GetSoldierSpawnCount()` e `GetSoldierStatMultiplier()` ao spawn no começo da fase Combat. Em seguida, criar o DataTable real de cartas e os widgets de Vida/Ouro/Mão.

### Assets FAB

Nenhum asset externo é necessário para este esqueleto. A direção visual registrada é 2D pixel art simples, próxima de WorldBox/9 Kings; para a primeira arena é preferível criar sprites provisórios próprios e evitar dependência prematura de pacotes 3D.

## 2026-07-21 — Vertical slice jogável

O projeto agora abre diretamente em uma partida testável. Foi implementada uma apresentação 2D provisória inteiramente em C++, sem dependência de assets externos: câmera ortográfica, arena, bases, soldados, guerreiros, barricadas, cores por equipe e barras de Vida.

### Loop disponível

- Tela de escolha entre três decks iniciais.
- Um jogador local e sete oponentes controlados pelo jogo, todos exibidos no placar.
- Preparação cronometrada com mão, custos, Ouro, combinação de cartas e upgrade da Base.
- Alternância entre ataque e defesa; cartas de Campo são rejeitadas ao atacar.
- Combate automático com movimento, busca de alvo, intervalo de ataque, Vida e morte de unidades.
- Resolução do round, dano proporcional, penalidade defensiva, atualização dos oito participantes e próximo round automático.
- Vitória ao eliminar os sete adversários e derrota ao chegar a zero de Vida.

### Controles

- `1`, `2` ou `3`: escolher deck na tela inicial.
- `1` a `5`: jogar carta durante a preparação.
- `C`: combinar o primeiro par compatível da mão.
- `U`: evoluir a Base.
- `Espaço`: iniciar o combate imediatamente.

As instruções completas estavam em `Como_testar_o_prototipo.md`, nota obsoleta removida do Vault e recuperável pelo Git.

### Evidências de validação

- `MeuProjetoEditor Win64 Development`: build concluído.
- `MeuProjeto Win64 Development`: build concluído, confirmando ausência de dependência obrigatória do Editor.
- `MeuProjeto.Core.Combat.RoundDamage`: aprovado com exit code 0.
- Smoke test executado em runtime: deck selecionado, três tentativas de uso de carta processadas, combate observado com pelo menos 5 unidades de cada lado e round encerrado com resultado válido.
- Render offscreen 1280×720 inspecionado visualmente após o combate ser iniciado.

### Escopo de rede ainda pendente

O vertical slice usa sete adversários controlados pelo jogo para ser jogável imediatamente. Os dados principais já são autoritativos e replicados, mas múltiplos humanos ainda precisam de arenas e pareamentos independentes antes de o protótipo ser considerado uma experiência online completa para oito clientes.

## 2026-07-21 — Overhaul Auto-battler TFT-style

### Estado

O protótipo deixou de ser uma mesa estática de cartas. A partida agora usa uma arena 3D em perspectiva, grade de posicionamento, banco de cartas com drag & drop, prévia holográfica e unidades que recebem ordens reais de navegação durante o combate automático.

O mapa inicial passou a ser `Content/Core/L_AutoBattler.umap`. Ele contém o volume de NavMesh persistente usado pelo combate; o `ANSBoardActor` constrói a apresentação da arena e o GameMode controla o ciclo completo.

### Implementado

- `ANSBoardActor` com 7 colunas e 4 linhas por lado, metade azul para o jogador, metade vermelha para o inimigo e divisor central dourado.
- Piso texturizado com material nativo da Engine, bordas elevadas com aparência de madeira, grade sobreposta e iluminação direcional dinâmica com sombras.
- Lumen GI e Reflections habilitados nas configurações do projeto.
- Câmera em perspectiva, inclinada para leitura clara do tabuleiro e do volume das unidades.
- Banco/mão desenhado na parte inferior. Cartas são clicadas, seguradas e arrastadas; não são mais ativadas pelas teclas 1–5.
- Holograma local verde em slot válido e vermelho em posição inválida.
- Ao soltar, o servidor revalida fase, lado, ocupação, restrição de ataque/defesa e Ouro antes de remover a carta e criar o ator 3D.
- Guerreiros posicionados persistem entre rounds e reaparecem no mesmo slot.
- Base nível 1 cria automaticamente cinco soldados no começo da preparação; upgrade continua afetando quantidade e atributos.
- Fase de Preparação configurada em 30 segundos, com exército imóvel e posicionamento liberado.
- Fase de Combate bloqueia o drag & drop, ativa as unidades e usa `AIController` + NavMesh para buscar o inimigo mais próximo, mover, atacar e morrer automaticamente.
- Unidade provisória agora possui corpo, cabeça, arma, barra de Vida e cor emissiva por equipe. A barricada continua como volume defensivo provisório.
- A grade e o material são construídos em C++; portanto não há dependência externa obrigatória nem asset FAB para esta entrega.

### Decisões temporárias para revisão

- Grade: **7 × 4 slots para cada lado**, slot de 180 × 90 unidades Unreal.
- Guerreiros comprados persistem durante a partida. Soldados gratuitos da Base são recriados em cada preparação.
- Suporte arrastado a um slot aliado aplica seu bônus às unidades amigas daquele round.
- Campo só pode ser colocado quando o jogador está defendendo e dura o round atual.
- Slots ocupados não aceitam outra carta; o sistema de mover uma unidade já posicionada para outro slot fica para a próxima iteração.
- O visual usa material gratuito já distribuído com a Unreal (`/Engine/Engine_MI_Shaders/MI_Shader_BaseTileEx`). Nenhum download do FAB é necessário agora.

### Validação executada

- `MeuProjetoEditor Win64 Development`: sucesso.
- `MeuProjeto Win64 Development`: sucesso.
- Automação `MeuProjeto.Core.Combat.RoundDamage`: `Result={Success}`.
- Smoke test em runtime offscreen 1280×720: seleção de deck, posicionamento autoritativo de Guerreiro, persistência do registro, 6 × 7 unidades em combate, NavMesh válido, ordem `MoveToActor` aceita e resolução com dano; `AUTOBATTLER_SMOKE_TEST_SUCCESS`.
- Captura da preparação com holograma inspecionada em `MeuProjeto/Saved/Screenshots/AutoBattlerPlacement.png`.
- Captura do combate inspecionada em `MeuProjeto/Saved/Screenshots/AutoBattlerBoard.png`.

### Próximas decisões de design

- Definir se reposicionar guerreiros já comprados é gratuito e se pode ocorrer ilimitadamente durante a preparação.
- Definir limite de unidades em campo separado do tamanho físico da grade.
- Definir regras de combinação entre banco e tabuleiro (duas ou três cópias) e se o nível persistirá ao reciclar cartas.
- Substituir as formas provisórias por um kit visual coerente quando a direção de arte estiver fechada; nessa etapa, documentar no GDD os assets gratuitos escolhidos no FAB.

## 2026-07-21 — Base mecânica funcional e alinhamento visual 2D

### Direção confirmada

A arte `Pasted image 20260721193422.png` foi usada como referência direta. O foco desta etapa deixou de ser expandir decks e passou a ser entregar uma base de jogo funcional. O construtor e as nove cartas existentes permanecem apenas como infraestrutura de teste; nenhuma nova carta ou regra de deck foi adicionada.

As unidades foram reconstruídas como recortes frontais simples feitos de formas achatadas: capuz escuro, rosto quadrado, dois olhos, braços, mãos e pernas. O recorte permanece voltado para a câmera enquanto a cápsula e a IA navegam livremente no mundo 3D. Guardião, Arqueiro e Berserker preservam silhuetas e armas distintas. Bases e barricadas receberam a mesma linguagem visual chapada, sem o brilho emissivo anterior.

O tabuleiro continua 3D porque isso beneficia a leitura do grid, as sombras, o Lumen e o NavMesh. Essa combinação segue o GDD: personagens 2D muito simples, com o impacto visual concentrado em luzes e efeitos de ataque.

### Loop funcional entregue

- Preparação de 30 segundos com exército parado.
- Compra e drag & drop da mão para slots válidos do lado azul.
- Fantasma verde/vermelho durante o arrasto.
- Reposicionamento de Guerreiros já comprados.
- Venda com reembolso de 50% do Ouro investido.
- Fusão de duas unidades iguais até o nível 4.
- Base com cinco soldados no nível 1; upgrades aumentam quantidade e atributos.
- Economia com renda base, juros, sequência e recompensa de vitória/derrota.
- Combate automático com NavMesh, busca do alvo mais próximo, movimento, ataque, Vida e morte.
- Dano proporcional aos sobreviventes, classificação de oito participantes, eliminação, vitória/derrota e reinício.
- Sete oponentes simulados com economia, evolução de Base, forças e estratégias próprias.

### Validação final executada

- `MeuProjetoEditor Win64 Development`: sucesso.
- `MeuProjeto Win64 Development`: sucesso.
- `MeuProjeto.Core.Cards.Archetypes`: `Result={Success}`.
- `MeuProjeto.Core.Combat.RoundDamage`: `Result={Success}`.
- Smoke visual 1280×720: colocar, mover, fundir, vender, NavMesh, `MoveToActor`, combate e resolução; `AUTOBATTLER_SMOKE_TEST_SUCCESS`.
- Soak completo: 24 rounds, sete rivais eliminados e vitória; `AUTOBATTLER_SOAK_TEST_SUCCESS`.
- Reinício após a vitória: Vida 100, Ouro 10, Base 1 e round 0; `AUTOBATTLER_RESTART_TEST_SUCCESS`.
- Cook, stage, pak e archive Windows: `BUILD SUCCESSFUL`.
- Executável empacotado testado diretamente: `AUTOBATTLER_SMOKE_TEST_SUCCESS`.

Build jogável: `MeuProjeto/Builds/Windows/MeuProjeto.exe`.

Capturas atuais: `MeuProjeto/Saved/Screenshots/AutoBattlerPlacement.png` e `MeuProjeto/Saved/Screenshots/AutoBattlerBoard.png`.

### Decisão ainda aberta, sem bloquear esta base

O protótipo é hoje uma partida local completa contra sete adversários simulados. Estado de partida, Vida, Ouro, mão e atores já usam autoridade e replicação, mas oito clientes humanos reais ainda exigem arenas independentes, pareamento de rede e fluxo de lobby. Isso fica registrado como o próximo grande bloco, não como parte necessária desta base jogável solicitada.

## 2026-07-21 — Reset completo solicitado

O autor rejeitou a direção do protótipo anterior e solicitou que o jogo fosse completamente limpo para ser reconstruído aos poucos.

Estado deixado dentro de `MeuProjeto`:

- `Content` vazio, com zero assets e zero mapas;
- removidos Board, Cards, Core, Gameplay, Tests e UI;
- removidos builds empacotados, código de importação e artes geradas;
- removidas configurações de GameMode, mapa inicial, input, navegação e renderização específica;
- mantidos somente `MeuProjeto.uproject`, configuração mínima e o módulo C++ vazio;
- o módulo vazio foi compilado com sucesso e o projeto foi carregado sem referências aos sistemas removidos.

Por segurança, o ambiente não permitiu exclusão recursiva definitiva. O material antigo foi isolado fora de `MeuProjeto` e depois enviado para a Lixeira do Windows. Ele não permanece no workspace e ainda pode ser recuperado pela Lixeira, caso necessário.

## 2026-07-22 — Primeira reconstrução: tabuleiro 2D

### Escopo respeitado

Foi criada somente a fundação visual do campo. Não foram adicionados bonecos, cartas funcionais, decks, combate, formas 3D, iluminação ou sistemas avançados.

### Estrutura criada

- mapa vazio dedicado em `Content/Core/L_Board2D.umap`;
- `ANSBoardGameMode`, responsável apenas por iniciar o HUD 2D;
- `ANSBoardHUD`, que desenha a composição diretamente em Canvas;
- campo superior com bordas em pixel art e pequenos detalhes de terreno;
- grade inicial 4×3;
- slot da Base destacado na coluna 1, linha 2;
- slot dos Soldados destacado na coluna 3, linha 2;
- área livre à direita reservada para evolução futura;
- cinco espaços visuais para a mão;
- deck visual separado à direita.

O layout usa apenas retângulos 2D, cores chapadas e texto. Ele escala de acordo com a resolução para manter a leitura próxima de jogos como 9 Kings e WorldBox.

### Decisões provisórias

- Grade: 4×3, seguindo diretamente a nova referência do Obsidian.
- A área de expansão ainda não possui slots; ela serve para validarmos depois como a evolução do mapa deve funcionar.
- Os cinco espaços da mão e o deck são somente marcadores visuais nesta etapa.
- Nenhum asset externo ou FAB foi utilizado.

### Testes executados

- `MeuProjetoEditor Win64 Development`: sucesso.
- `MeuProjeto Win64 Development`: sucesso.
- carregamento de `/Game/Core/L_Board2D`: sucesso.
- seleção de `NSBoardGameMode`: sucesso.
- teste visual 1280×720: sucesso.
- teste visual 1024×768: sucesso, sem sobreposição.
- marcador runtime: `BOARD_2D_VISUAL_TEST_SUCCESS`.

Captura atual: `MeuProjeto/Saved/Screenshots/Board2D.png`.

Por solicitação do autor, capturas serão compartilhadas durante cada nova etapa visual antes de avançar para sistemas maiores.

## 2026-07-22 — Primeira reconstrução: tabuleiro 2D

Foi lida a nova referência `Pasted image 20260722202324.png` e a nota `estilo do tabuleiro do jogo.md`. Conforme solicitado, esta etapa não adiciona bonecos, decks funcionais, combate nem qualquer forma 3D.

### Estrutura implementada

- `Content/Core/L_Board2D.umap`: mapa vazio dedicado ao protótipo.
- `NSBoardGameMode`: GameMode mínimo responsável por apresentar o tabuleiro.
- `NSBoardHUD`: desenho 2D responsivo feito diretamente no Canvas da Unreal.
- Campo superior com borda de madeira, terreno verde e grade 4×3.
- Slot da Base destacado em amarelo na primeira coluna da linha central.
- Slot dos Soldados destacado em azul na terceira coluna da linha central.
- Área de expansão à direita, com caminho e detalhes simples de terreno.
- Cinco espaços vazios para a futura mão de cartas.
- Espaço separado para o futuro deck.

### Direção visual

Foi escolhida uma linguagem de cores chapadas, pixels retangulares, bordas grossas e ausência de suavização, inspirada na simplicidade de 9 Kings e WorldBox. Nenhum asset externo ou material 3D foi utilizado.

### Validação

- `MeuProjetoEditor Win64 Development`: compilação concluída com sucesso.
- `MeuProjeto Win64 Development`: compilação concluída com sucesso.
- Runtime abriu `/Game/Core/L_Board2D` usando `NSBoardGameMode`.
- Testes visuais em 1280×720 e 1024×768 concluídos com `BOARD_2D_VISUAL_TEST_SUCCESS`.
- Capturas inspecionadas visualmente; grade, mão e deck permaneceram legíveis e sem sobreposição nas duas proporções.

Captura atual: `MeuProjeto/Saved/Screenshots/Board2D.png`.

### Próximo passo sugerido

Aprovar ou ajustar o formato do tabuleiro antes de criar qualquer boneco. Depois da aprovação, criar apenas o primeiro soldado 2D simples e testar sua escala dentro de um slot.

## 2026-07-22 — Arena ampliada para ataque e defesa

O autor aprovou a base visual, mas identificou que o campo anterior mostrava apenas a área do jogador. A arena foi ampliada para permitir acompanhar tanto as unidades aliadas quanto os inimigos que avançam para atacar a Base.

### Alterações

- Grade substituída de 4×3 para 7×8, inspirada no espaço de combate do TFT.
- Quatro linhas superiores formam o lado inimigo/entrada dos atacantes.
- Quatro linhas inferiores formam o campo do jogador/defesa.
- Linha dourada central separa e conecta os dois lados.
- Base reposicionada na última linha inferior, primeira coluna.
- Soldados reposicionados uma linha à frente, terceira coluna.
- Borda superior recebeu marcadores que indicam a direção da invasão.
- Mão e deck foram reduzidos para uma faixa compacta no rodapé.
- O tabuleiro agora utiliza quase toda a área visível da tela.

Essa disposição permite usar a mesma arena quando o jogador ataca ou defende: o jogador permanece visualmente na metade inferior e o oponente na metade superior.

### Validação

- `MeuProjetoEditor Win64 Development`: sucesso.
- `MeuProjeto Win64 Development`: sucesso.
- Runtime 1280×720: `BOARD_2D_VISUAL_TEST_SUCCESS`.
- Runtime 1024×768: `BOARD_2D_VISUAL_TEST_SUCCESS`.
- Capturas inspecionadas sem sobreposição entre arena, mão e deck.

Captura principal: `MeuProjeto/Saved/Screenshots/BoardArenaFull.png`.

## 2026-07-22 — Planejamento dos dois decks iniciais

Antes de implementar bonecos e cartas, foram planejados dois decks iniciais completos em `decks iniciais.md`.

### Estrutura provisória escolhida

- 18 cartas por deck.
- 8 cópias do Guerreiro principal, permitindo alcançar o nível 4.
- 4 cópias do especialista, permitindo alcançar o nível 3.
- 2 cópias do elite, permitindo alcançar o nível 2.
- 2 cartas de Suporte e 2 cartas de Campo.
- Custos iniciais: 2, 3 e 5 de Ouro para as três categorias de Guerreiro; 2 para Suporte e Campo.
- Suportes e Campos não evoluem no primeiro protótipo.

### Decks planejados

- **Bastião da Aurora:** Escudeiro, Arqueiro da Muralha, Guardião do Bastião, Formação Fechada e Barricada de Madeira. Identidade defensiva.
- **Horda da Brasa:** Saqueador, Lanceiro da Brasa, Berserker, Grito de Guerra e Armadilha de Espinhos. Identidade ofensiva.

O Bastião deve ser favorecido ao defender e a Horda ao atacar, sem criar um resultado automático. Ouro, evolução, nível da Base e posicionamento continuam sendo decisivos.

### Decisões temporárias que exigirão teste

- Multiplicadores de evolução: 100%, 170%, 280% e 460%.
- Guerreiros persistem entre rodadas e reaparecem após morrer em combate.
- Suportes e Campos usados entram no descarte e podem voltar quando o deck for reembaralhado.
- Cartas de Campo compradas durante um ataque permanecem ocupando espaço na mão.

Nenhum código de cartas foi implementado nesta etapa; o trabalho foi somente de Game Design e documentação.

## 2026-07-25 — Arena horizontal compacta

O formato vertical anterior não atendia à leitura estratégica desejada. O tabuleiro foi reorganizado com inspiração principal no TFT, mas com o fluxo de batalha girado para a horizontal, mantendo a apresentação simples e inteiramente 2D.

### Alterações

- Grade alterada para 8 colunas por 7 linhas.
- As quatro colunas da esquerda agora são o campo do jogador; as quatro da direita são o campo inimigo.
- A separação central passou a ser vertical e recebeu destaque dourado.
- A Base foi movida para uma baia externa na extremidade esquerda.
- A entrada dos atacantes foi movida para uma baia externa na extremidade direita.
- Os cinco Soldados iniciais foram alinhados na primeira coluna aliada, entre a Base e o restante do campo.
- Arena, mão e deck foram reduzidos e centralizados para evitar que o tabuleiro ocupe excessivamente a tela.
- Foram preservados espaços claros para acompanhar tanto a defesa quanto o avanço inimigo.

### Validação

- `MeuProjetoEditor Win64 Development`: compilação concluída com sucesso.
- `MeuProjeto Win64 Development`: compilação concluída com sucesso.
- Runtime 1280×720: `BOARD_2D_VISUAL_TEST_SUCCESS`.
- Runtime 1024×768: `BOARD_2D_VISUAL_TEST_SUCCESS`.
- Captura 16:9 inspecionada sem sobreposição: `MeuProjeto/Saved/Screenshots/BoardHorizontalCompact.png`.
- Captura 4:3 inspecionada sem sobreposição: `MeuProjeto/Saved/Screenshots/BoardHorizontalCompact_4x3.png`.

### Regra temporária para revisão

Foi mantida uma divisão simétrica de quatro colunas para cada lado. Quando iniciarmos o posicionamento e o movimento das unidades, será necessário testar se a linha inicial de cinco Soldados deve permanecer na primeira coluna ou permitir formações distribuídas nas duas primeiras colunas.

## 2026-07-25 — Cursor e base de interação

O cursor desaparecia ao clicar no viewport porque o projeto ainda utilizava a captura permanente padrão da Unreal.

### Alterações

- Criado `NSBoardPlayerController` como controlador próprio do tabuleiro.
- Cursor configurado para permanecer sempre visível.
- Eventos de clique e passagem do mouse habilitados.
- Modo de entrada definido como `GameAndUI`, permitindo a futura interação entre cartas e campo.
- Captura do cursor durante o clique desativada.
- Travamento do cursor ao viewport desativado.
- `NSBoardGameMode` atualizado para usar o novo controlador.
- `DefaultInput.ini` alterado de `CapturePermanently` para `NoCapture`.

### Validação

- `MeuProjetoEditor Win64 Development`: compilação concluída com sucesso.
- Runtime 1280×720 concluído com `BOARD_2D_VISUAL_TEST_SUCCESS`.
- O controlador confirmou em runtime: `BOARD_MOUSE_INPUT_READY: Cursor=Visible Capture=Disabled Mode=GameAndUI`.

Essa configuração é a fundação para clicar, segurar e arrastar uma carta da mão até um slot do campo na próxima etapa.

## 2026-07-25 — Primeiro deck de teste

Foi criado o primeiro deck funcional do protótipo, sem definir ainda artes, atributos ou efeitos finais.

### Composição

- 5 Guerreiros diferentes, chamados `Guerreiro 1` até `Guerreiro 5`.
- 8 cópias de cada Guerreiro, totalizando 40 cartas e permitindo evolução até o nível 4.
- 6 cartas diferentes de Suporte, chamadas `Suporte 1` até `Suporte 6`.
- 4 cartas diferentes de Campo, chamadas `Campo 1` até `Campo 4`.
- Total: 50 cartas.

### Implementação

- Criados os tipos de carta `Warrior`, `Support` e `Field`.
- Cada instância registra ID, nome, tipo, custo, nível e quantidade de cópias representadas.
- Criado `NSDeckComponent`, responsável por construir, embaralhar e comprar cartas.
- A partida começa com uma mão aleatória de 5 cartas e 45 cartas restantes no monte.
- A HUD agora exibe nome, nível e custo das cinco cartas compradas.
- Guerreiros, Suportes e Campos possuem cores provisórias diferentes para facilitar os testes.
- A validação automática verifica 40 Guerreiros, 6 Suportes, 4 Campos, oito cópias de cada Guerreiro, mão com 5 e monte com 45.

### Decisões temporárias

- Cada Suporte e Campo é uma carta única, pois não foi solicitada quantidade de cópias para esses tipos.
- Todas as cartas custam provisoriamente 2 de Ouro.
- Os efeitos de Suporte e Campo serão definidos depois do posicionamento básico dos Guerreiros.

### Validação

- `MeuProjeto Win64 Development`: compilação concluída com sucesso, incluindo UHT, tipos, componente do deck, controlador, GameMode e HUD.
- A compilação do módulo do Editor e o teste visual runtime aguardam o Live Coding da sessão aberta. A sessão do autor foi preservada e não será encerrada pela IA.
- Para aplicar as mudanças sem fechar o Unreal, usar `Ctrl+Alt+F11` no Editor.

Documento detalhado: [[deck de teste]].

## 2026-07-26 — Loop de partida com 8 participantes

Foi implementada a primeira partida cíclica do protótipo. A faixa cinza atrás da Base agora apresenta os oito participantes no estilo de leitura do TFT, e esses dados estão conectados a um estado real de partida em vez de serem apenas elementos decorativos.

### Arquitetura

- Criado `NSMatchGameState`, replicável, contendo os 8 participantes, Vida, eliminações, rodada, fase, cronômetro, adversário e resultado.
- `NSBoardGameMode` permanece como autoridade e controla pareamentos, transições e aplicação de dano.
- Essa separação permite substituir futuramente os sete oponentes simulados por conexões reais sem reconstruir a HUD.

### Loop implementado

- Preparação: 30 segundos.
- Combate: 8 segundos.
- Resultado: 4 segundos.
- Fim da partida: 8 segundos antes do reinício automático do protótipo.
- A mão é completada até 5 no início da Preparação.
- Participantes vivos são pareados a cada rodada.
- O jogador local alterna entre defender e atacar.
- A partida termina quando o jogador local é eliminado ou se torna o último sobrevivente.

### Dano provisório

- Fórmula: `4 + (diferença de unidades sobreviventes × 3)`.
- Derrota defendendo multiplica o dano por 1,5.
- Atributos reais das unidades substituirão a simulação de 0 a 8 sobreviventes quando o combate visual existir.

### Interface

- Oito retratos procedurais na lateral esquerda.
- Valor e barra de Vida para cada participante.
- Destaque dourado para `VOCÊ`, vermelho para o adversário atual e marca de eliminação para Vida 0.
- Barra superior com rodada, vivos, fase, cronômetro, ataque/defesa e adversário.
- Resultado e dano apresentados no cabeçalho da arena.

### Validação

- `MeuProjeto Win64 Development`: compilação concluída com sucesso.
- Espelho isolado `MeuProjetoEditor Win64 Development`: compilação concluída com sucesso sem encerrar a sessão principal do autor.
- Teste visual 1280×720: 8 participantes, mão 5/5, deck 45, duas rodadas e dano aplicado; sucesso.
- Teste visual 1024×768: layout sem sobreposição; sucesso.
- Teste integral acelerado: 9 rodadas, dano, eliminação local, fase de fim, reinício e retorno dos 8 jogadores; `MATCH_FULL_LOOP_VALIDATION_SUCCESS`.
- A instância principal do Unreal do autor permaneceu aberta durante todo o processo.
- Logs preservados em `MeuProjeto/Saved/Logs/MatchLoopAutomation.log` e `MeuProjeto/Saved/Logs/MatchFullLoopAutomation.log`.

Capturas:

- `MeuProjeto/Saved/Screenshots/MatchLoop8Players.png`.
- `MeuProjeto/Saved/Screenshots/MatchLoop8Players_4x3.png`.

### Decisões temporárias para revisão

- Durações 30/8/4 segundos para Preparação/Combate/Resultado.
- Dano-base 4, mais 3 por unidade sobrevivente de diferença.
- Multiplicador de 1,5 ao perder defendendo.
- Reinício automático 8 segundos após o fim, adequado ao protótipo mas substituível por uma tela de resultado.
- Retratos são rostos pixelados gerados pela HUD; artes finais poderão substituí-los depois.

Documento detalhado: [[loop da partida]].

## 2026-07-26 — Cartas ampliadas, drag-and-drop e unidades 2D

As cartas foram ampliadas e conectadas ao tabuleiro. Guerreiros agora saem da mão por arrasto, consomem Ouro, tornam-se atores 2D persistentes e participam do auto-combate junto aos cinco Soldados da Base.

### Cartas e interação

- A faixa da mão passou de 19% para 27% da altura da tela.
- Cartas usam 84% da faixa, com nomes, nível e custo maiores.
- Hitboxes acompanham o layout responsivo em 16:9 e 4:3.
- Clique, arrasto contínuo e soltura implementados no `NSBoardPlayerController`.
- Apenas Guerreiros podem ser posicionados nesta etapa.
- Slots aliados livres aceitam a carta; lado inimigo, área externa e slots ocupados cancelam.
- Durante o arrasto, o slot recebe destaque verde e holograma da unidade.
- A interação é bloqueada fora da Preparação.

### Entidades e combate

- Criado `NSBoardUnit`, ator replicável com equipe, tipo, slot, posição visual, Vida, dano, velocidade e nível.
- Cinco Soldados comuns aparecem automaticamente na primeira coluna.
- Cada Guerreiro do deck possui cor, atributos e detalhe visual provisórios próprios.
- Inimigos vermelhos aparecem pela última coluna no início do Combate.
- Unidades procuram o inimigo mais próximo, caminham, atacam e podem morrer.
- O resultado local agora usa sobreviventes reais e Vida restante; somente os confrontos entre oponentes simulados continuam abstratos.

### Economia

- Criado `NSBoardPlayerState` replicável.
- Ouro inicial: 10.
- Posicionamento custa os 2 de Ouro mostrados na carta.
- Renda provisória: 5 de Ouro a partir da segunda rodada.

### Validação

- `MeuProjeto Win64 Development`: compilação concluída com sucesso.
- `MeuProjetoEditor Win64 Development` no espelho isolado: compilação concluída com sucesso.
- Arrasto automatizado percorreu as mesmas hitboxes do mouse, moveu uma carta da mão ao slot e criou uma entidade.
- Estado após posicionamento: mão 4, cartas implantadas 1, Ouro 8 e 6 unidades aliadas.
- Soltura inválida preserva mão e Ouro.
- Auto-combate confirmou unidades em movimento, ataques realizados e resultado calculado pelo tabuleiro.
- Layout visual validado em 1280×720 e 1024×768 sem sobreposição.
- Teste final confirmou `InvalidDropPreserved=true`, `EntitySpawned=true`, `TEST_DECK_VALIDATION_SUCCESS` e `BOARD_2D_VISUAL_TEST_SUCCESS`.
- Compilação final do alvo `MeuProjeto Win64 Development` concluída novamente após todas as alterações (`Result: Succeeded`).
- Logs de evidência preservados em `MeuProjeto/Saved/Logs/CardDragAutomation.log` e `MeuProjeto/Saved/Logs/UnitCombatAutomation.log`.

Capturas:

- `MeuProjeto/Saved/Screenshots/CardsLarge_DragPlaced.png`.
- `MeuProjeto/Saved/Screenshots/UnitsAutoCombat.png`.
- `MeuProjeto/Saved/Screenshots/CardsLarge_DragPlaced_4x3.png`.
- `MeuProjeto/Saved/Screenshots/CardsLarge_DragPlaced_Final.png`.

### Decisões temporárias para revisão

- Atributos dos cinco Guerreiros descritos em [[unidades e posicionamento]].
- Inimigos começam com cinco unidades e ganham até duas conforme as rodadas.
- Aliados recuperam Vida e voltam ao slot original no início de cada Preparação.
- Renda provisória de 5 de Ouro por rodada.
- Figuras são procedurais; sprites e VFX serão adicionados por cima depois.

Documento detalhado: [[unidades e posicionamento]].

## 2026-07-26 — Grade de 20 slots e pelotão da Base

O campo foi reduzido de 28 para 20 slots por lado. Como a arena está girada na horizontal, cada exército possui quatro colunas de profundidade com cinco slots verticais, deixando as células maiores sem perder a leitura de frente e retaguarda.

### Estrutura e soldados

- Criado `NSBoardGrid.h` como fonte única para as dimensões: 5 linhas, 4 colunas por lado e 8 colunas totais.
- Os cinco Soldados separados foram substituídos por um único ator `NSBoardUnit` de pelotão.
- O pelotão ocupa linha 2, coluna 3: centro da coluna frontal aliada, no lado oposto à Base.
- O slot do pelotão continua ocupado para o drag-and-drop.
- A HUD desenha os integrantes juntos e mostra a quantidade `xN`.
- Vida é agregada por integrante; o dano do pelotão diminui quando Soldados morrem.
- O cálculo de sobreviventes continua contando cada Soldado, embora exista apenas um ator de formação.

### Evolução preparada

- `UpgradeBase()` foi exposto a Blueprint para o futuro botão/sistema de economia.
- Base nível 1 mantém 5 Soldados.
- Decisão provisória: cada nível adicional acrescenta 1 Soldado no mesmo slot.
- Teste de Base nível 2 confirmou 6 Soldados, sem criar outro ator ou ocupar outro slot.

### Validação

- `MeuProjeto Win64 Development` e `MeuProjetoEditor Win64 Development` compilados com sucesso.
- Grade confirmada por runtime: `Rows=5`, `ColumnsPerSide=4`, `SlotsPerSide=20`.
- Drag-and-drop confirmado na nova geometria, incluindo rejeição do lado inimigo.
- Auto-combate confirmou movimento, ataque e resultado real do tabuleiro com o pelotão.
- Upgrade automatizado confirmou `BaseLevel=2 SoldierCount=6 SameSlot=true`.
- Logs: `MeuProjeto/Saved/Logs/Board20SlotsAutomation.log`, `Board20SlotsCombatAutomation.log` e `BaseUpgradeAutomation.log`.

Capturas:

- `MeuProjeto/Saved/Screenshots/Board20Slots_SoldierSquad.png`.
- `MeuProjeto/Saved/Screenshots/Board20Slots_SquadCombat.png`.
- `MeuProjeto/Saved/Screenshots/Board20Slots_BaseLevel2.png`.

## 2026-07-27 — Dois decks oficiais e tela de seleção

A partida agora abre em uma tela provisória de escolha. Nenhuma rodada, compra ou spawn de Soldados começa antes de o jogador selecionar `Terras do Faraó` ou `Era do Vapor`.

### Decks

- Cada deck possui 50 cartas: 5 Guerreiros × 8 cópias, 3 Suportes × 2 cópias e 4 Campos × 1 cópia.
- A mão inicial garante provisoriamente pelo menos 3 Guerreiros.
- Terras do Faraó usa `Pirâmide Incompleta`; Era do Vapor usa `Casa de Máquinas`.
- Nomes, descrições, custos, IDs de habilidade e nomes curtos de HUD foram incorporados aos dados das cartas.
- As dez unidades receberam atributos iniciais alinhados aos seus papéis.
- Protótipos já ativos: crítico da Bastet, defesa do Medjay perto da Base, cura do Sacerdote de Rá, empurrão da Carruagem, dano adicional do Arqueiro e perfis distintos das cinco unidades da Era do Vapor.
- Efeitos completos de Suportes e Campos permanecem como a próxima camada de gameplay.

### Seleção e fluxo

- Nova fase replicada `DeckSelection`.
- Dois painéis clicáveis mostram Base, identidade, Guerreiros e composição.
- O clique utiliza hitboxes reais da HUD e inicia a partida com apenas o deck escolhido.
- O nome do deck aparece no rodapé; a Base muda de nome e cor conforme a seleção.
- Reinícios preservam a escolha e reconstroem o mesmo deck.

### Evolução gráfica futura

- Cada carta recebe `VisualId` igual à sua identidade estável.
- A unidade criada preserva e replica esse `VisualId`.
- Bases possuem IDs próprios para futuras artes e estágios de evolução.
- Regras, atributos e renderer estão separados; sprites, animações e VFX poderão substituir as figuras atuais sem reescrever o Core.

### Obsidian

- A nota [[decks]] foi preenchida como índice oficial.
- Criadas as antigas notas Terras do Faraó e Era do Vapor; os rosters atuais estão em [[Facções V2]].
- [[decks iniciais]] foi atualizado para remover o planejamento antigo.

### Validação

- Tela isolada: `DECK_SELECTION_SCREEN_VALIDATION_SUCCESS`, duas opções e partida ainda não iniciada.
- Fluxo Faraó: escolha por hitbox, 50 cartas, Pirâmide, drag-and-drop e validação do deck; sucesso.
- Fluxo Vapor: escolha por hitbox, 50 cartas, Casa de Máquinas, drag-and-drop e validação do deck; sucesso.
- Auto-combate após a seleção: movimento, ataque e resultado real do tabuleiro; sucesso.
- Loop integral após a seleção: 9 rodadas, eliminação, reinício e reconstrução do mesmo deck; `MATCH_FULL_LOOP_VALIDATION_SUCCESS`.
- Compilações `MeuProjeto` e `MeuProjetoEditor` concluídas com sucesso.

Capturas:

- `MeuProjeto/Saved/Screenshots/DeckSelection_Provisional.png`.
- `MeuProjeto/Saved/Screenshots/DeckPharaoh_Gameplay.png`.
- `MeuProjeto/Saved/Screenshots/DeckSteam_Gameplay.png`.
- `MeuProjeto/Saved/Screenshots/DeckSteam_Combat.png`.

## 2026-07-27 — Pelotões independentes, mão garantida e evolução

### Combate

- Os cinco Soldados comuns aliados compartilham um único slot lógico, mas agora são cinco `NSBoardUnit` independentes.
- Cada Soldado possui posição visual, alvo, movimento, ataque, Vida e morte próprios.
- O inimigo recebe cinco Soldados comuns independentes no slot frontal inimigo, além dos Guerreiros da rodada.
- A evolução da Base foi retirada do protótipo atual e permanece adiada.

### Cartas

- A primeira mão sempre possui 3 Guerreiros (incluindo um par idêntico), 1 Suporte e 1 Campo.
- Composição provisória: 80 Guerreiros, 6 Suportes e 16 Campos, total de 102 cartas.
- Arrastar sobre uma carta idêntica e do mesmo nível realiza a fusão na mão.
- Arrastar um Guerreiro sobre a mesma unidade e nível no campo evolui a unidade e seus atributos.
- Guerreiro evolui até NV5; Campo até NV3; Suporte não evolui.
- A fusão não gasta Ouro. Alvos compatíveis recebem realce verde e a unidade mostra o nível no campo.

### Testes

- Builds `MeuProjeto` e `MeuProjetoEditor`: sucesso.
- `CARD_HAND_EVOLUTION_TEST_SUCCESS`: fusão NV1 + NV1 na mão.
- `CARD_FIELD_EVOLUTION_TEST_SUCCESS`: fusão sobre unidade, sem custo adicional.
- `CARD_EVOLUTION_LIMITS_SUCCESS`: Guerreiro NV5, Campo NV3 e Suporte bloqueado.
- `INDEPENDENT_SOLDIER_COMBAT_SUCCESS`: 5 aliados e 5 inimigos independentes.
- `OPENING_HAND_COMPOSITION_READY`: Guerreiro, Suporte e Campo visíveis.
