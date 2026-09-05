# Log da IA — histórico do projeto

> [!warning] REGISTRO CRONOLÓGICO, NÃO FONTE DE VERDADE
> Este log preserva decisões e validações de várias etapas, inclusive a Beta 2. Para o estado atual, consulte [[Rework 2.5D]]; para o design vigente, consulte [[Gameplay V2]], [[Sistema de Mana]] e [[Poderes de Facção]].

## 2026-08-30 — Fase 7 Prompt 1/4: 7A + 7B implementadas tecnicamente

- O loop passou a usar estados explícitos de MatchSetup até PostRound, com oito participantes, Doutrina antes da Preparação 1, incremento único e MatchEnd somente com um sobrevivente.
- Hooks estruturais foram centralizados em `4 / 10 / 11 / 20`; o conteúdo futuro de 7C–7H não foi antecipado.
- Economia `3/2/3`, proteção desde a terceira derrota, Gold sem juros/cap e sincronização com Fortuna foram conectados ao runtime.
- O runtime usa somente Comum/Incomum/Rara (`3/5/7`), pool infinito, fusão NV1–NV4 e crédito persistente do valor de implantação já pago.
- Base NV1–NV5, 40 Guerreiros, Gameplay V2 e as quatro facções permaneceram verdes nas regressões.
- Build aprovada; suíte 7A/7B com `74` checks; partida completa com oito jogadores e `33` rodadas; seis screenshots atuais inspecionadas.
- Estado honesto: **7A + 7B IMPLEMENTADAS TECNICAMENTE, AGUARDANDO TESTE MANUAL; 7C–7H PENDENTES; FASE 7 NÃO CONCLUÍDA**.
- Evidências: `TestLogs/Rework25D/Phase7/final/` e `TestLogs/Rework25D/Phase7/screenshots/README.md`.

## 2026-08-30 — checkpoint documental pós-Fase 6D

- A Fase 6D foi formalmente marcada **CONCLUÍDA**, preservando as validações técnicas e visuais já registradas para os 40 Guerreiros V2.
- A Fase 7 foi consolidada em nove notas canônicas: Overview e subfases 7A–7H, cobrindo loop, economia/cartas/Base, pareamento/scouting/Ghost, dano/ranking, Doutrinas/Conselho/Fratura, bots, menu/eliminação/resultados e E2E.
- Roadmap, página central, README e documentos ativos foram alinhados: Fase 7 é a próxima fase e **ainda não foi implementada**; Fase 8 continua futura.
- Regras antigas incompatíveis foram corrigidas ou isoladas como história: Conselho `3/6/9/12`, raridade Épica, Guerreiro NV5, defensor `×1,5`, scouting restrito à Preparação e direção final 2D.
- `Docs/Conselho_de_Guerra.md` foi removido porque seu contrato inteiro foi substituído por [[Phase7/Phase 7E - Eventos Macro|Fase 7E]]; o histórico permanece nos checkpoints e neste log.
- Esta rodada alterou somente Markdown/documentação. Nenhum C++, Blueprint, mapa, asset, JSON de gameplay, teste ou runtime foi modificado.
- Auditoria detalhada: [[DocumentationAudit]].

## 2026-08-27 — Fase 6D-4 e fechamento técnico dos 40 Guerreiros V2

- Terras do Faraó foi promovida de 15 cards transitórios para seus 10 IDs oficiais. O runtime global passou a `10/10/10/10 = 40` Guerreiros V2, com 40 ataques básicos, 40 especiais e quatro poderes de facção integrados.
- Foram implementadas as dez estratégias Faraó, incluindo cadeia segura de Bastet, limiar percentual de Anúbis, três DoTs independentes do Embalsamador, sustain distinto de Hórus/Sentinela e Shield/Taunt de Nakhtu-Aa.
- A sinergia ativa que ainda apontava para o Medjay removido foi corrigida para a dupla V2 real **Nakhtu-Aa + Arqueiro de Rá**; fixtures automatizadas restantes foram auditadas e atualizadas sem alterar os contratos visuais históricos isolados.
- Build `MeuProjetoEditor Win64 Development` aprovada. `PharaohV2Test` passou com `272` checks; as quatro suítes individuais somam `919` e, com as oito suítes 6C (`245`), totalizam `1164` checks nomeados.
- A regressão integrada passou `18/18`; os dez testes diretamente afetados pela auditoria de IDs/sinergia também passaram `10/10`, incluindo a repetição final de `BoardLimits`, `PermanentBuff` e das 13 etapas de `SpriteArtifactReproduction` por marcadores internos.
- Seis milestones A–F foram capturados no runtime atual; a galeria final validou `44/44` identidades, 12 capturas e política `3/3/3/3`.
- Toda apresentação permanece `PrototypePrimitive3D` e todo número não fechado permanece `PROTOTYPE_TUNING / NOT_FINAL_BALANCE`. Arte futura deverá usar uma única linguagem global e anatomia/equipamentos logicamente possíveis.
- Estado honesto: **FASE 6D — 40 GUERREIROS V2 IMPLEMENTADOS, AGUARDANDO TESTE MANUAL FINAL DO USUÁRIO**. A Fase 7 não foi iniciada.
- Evidências: `TestLogs/Rework25D/Phase6D4/`; matriz final: [[Fase 6D - Matriz dos 40 Guerreiros V2]].

## 2026-08-25 — Fase 6D-2: Távola Redonda V2 implementada

- O roster runtime antigo da Távola Redonda foi substituído pelos 10 IDs oficiais V2, com exatamente dois Tanks, dois Duelistas, dois Atiradores, dois Suportes e dois Assassinos. O runtime ativo passou a `15/15/10/10 = 50` Guerreiros na ordem Faraó/Vapor/Távola/Família.
- Os dez ataques básicos, configurações individuais de Mana e especiais automáticos foram conectados ao registry extensível: Arthur, Lancelot, Merlin, Dama do Lago, Ector, Kay, Tristão, Pellinore, Gareth e Mernw.
- Igualdade reutiliza o coordenador global da 6C, sem hooks individuais; atributos variados sustentam a escolha de referência, e a troca remove a camada anterior antes de aplicar a nova, sem stacking.
- Os especiais reutilizam dano, cura, Escudo, Sangramento, Veneno, Cegueira, Provocação/Taunt e Lentidão de Movimento. Lentidão de Ataque e Invisibilidade foram adicionadas ao mesmo componente genérico de status.
- Invisibilidade torna Mernw inalvejável, invalida targets inimigos atuais, mantém a unidade viva/no board e restaura a elegibilidade ao expirar. Merlin acelera as fontes normais de Mana sem conceder Mana instantânea; Kay não causa dano; Gareth não aplica Cegueira; Pellinore usa RNG determinístico do projeto.
- Build `MeuProjetoEditor Win64 Development` aprovada. `RoundTableV2Test` encerrou com **218 checks**; as oito suítes 6C passaram novamente com **245 checks** e `PowerfulFamilyV2Test` permaneceu verde com **222 checks**, cobrindo Fortuna, `Marked`, Gold e Mana.
- Dados e roster foram validados com `50` ativos (`15/15/10/10`), 10 cards/deck da Távola e 15 status genéricos.
- Cinco milestones visuais A–E foram produzidos na execução atual do mapa `/Game/Core/L_Board25D_Prototype`: roster 10/10, Arthur/Lancelot, Merlin/Igualdade/Mana, Mernw/Invisibilidade e combate completo. Evidências organizadas em `TestLogs/Rework25D/Phase6D2/`.
- Todos os números individuais permanecem **`PROTOTYPE_TUNING / NOT_FINAL_BALANCE`**. A apresentação continua `PrototypePrimitive3D`; não é arte final. Toda produção futura deverá preservar uma única linguagem artística para que unidades, cartas, arena, UI e VFX pareçam pertencer ao mesmo jogo.
- Era do Vapor e Terras do Faraó — 20 Guerreiros e 20 especiais — continuam pendentes; a Fase 6D completa permanece aberta.
- Estado honesto: **FASE 6D-2 — TÁVOLA REDONDA IMPLEMENTADA, AGUARDANDO TESTE MANUAL DO USUÁRIO**.

## 2026-08-23 — Fase 6C: infraestrutura implementada; validações técnica e visual aprovadas

- Foi adicionada a infraestrutura comum da Fase 6C sem substituir o roster runtime nem os Combat Dummies: `UNSManaComponent`, tipos/contextos/camadas de Gameplay V2, tuning central, `UNSGameplayV2CoordinatorComponent` e uma suíte isolada com oito testes reconhecidos pelo runner.
- Mana está armazenada por Guerreiro `ModularV2`, limitada a `0–100`, replicada e observável. Ataque básico só gera Mana depois de dano aplicado; hits diretos válidos geram Mana no receptor; status não usa essas fontes. Regeneração usa passos fixos. Auto-cast preserva `100` sem alvo/condição válida e só gasta após um efeito realmente aplicado.
- Os únicos especiais atuais são fixtures genéricas de dano e cura. A seleção é determinística e o contexto de poder é construído antes da execução. Os 40 especiais individuais e a configuração individual de Mana ficam explicitamente para a **Fase 6D**.
- Pressão registra dano válido da Era do Vapor, congela o receptor escolhido na Preparação e só consome o contexto após cast confirmado. Eternidade gera uma Alma por morte Faraó e usa uma política temporária/substituível de receptor. Igualdade seleciona referência, normaliza nove atributos e substitui a camada anterior. Fortuna reage por evento a ganho/gasto de Ouro e a mudanças de unidade.
- Eternidade, Igualdade e Fortuna usam modificadores nomeados/removíveis, separados de stats base e progressão; Pressão usa contexto genérico de especial. O fim do combate remove recursos/camadas temporárias para impedir stacking entre rodadas.
- A UI temporária mostra Mana na inspeção e o estado do poder no painel de Sinergias. Durante a Preparação, unidade selecionada + `F` define Receptor da Pressão ou Referência da Igualdade quando aplicável.
- Todos os números temporários ficam em `NSGameplayV2Tuning` e estão marcados **`PROTOTYPE_TUNING / NOT_FINAL_BALANCE`**. **NÃO SÃO BALANCEAMENTO FINAL.** O inventário completo está em [[Pendências de Balanceamento]].
- Build aprovada para `MeuProjetoEditor Win64 Development` com `-WaitMutex -NoUBA -MaxParallelActions=1 -NoSharedPCH`.
- As oito suítes novas passaram na matriz final do runtime: Mana `32`, Special Ability `18`, Pressão `28`, Eternidade `29`, Igualdade `34`, Fortuna `18`, Round Reset `39` e Integration `47` checks. Total: **8/8 SUCCESS, 245 checks, 0 falhas**. Evidência final: `TestLogs/Rework25D/Phase6C/20260823-2240-final-verification/`.
- Regressões: **17/17 SUCCESS**, repetidas na verificação final e divididas entre `20260823-2244-regression-final/` (arquitetura fullscreen, primitives, board espacial/lifecycle, combate/projétil Fase 5, targeting e dados das quatro facções) e `20260823-2246-gameplay-regression-final/` (drag, reposicionamento, merge, venda, scouting, formações/transição de ataque, combate e loop completo).
- Os quatro `FactionE2E` normais passaram — Steam, Pharaoh, RoundTable e PowerfulFamily — cobrindo seleção, Doutrina, Preparação, deploy, merge, reposicionamento, inspeção, combate, dano e resolução. Evidência final: `TestLogs/Rework25D/Phase6C/20260823-2242-e2e-final/`.
- A validação visual runtime específica foi concluída em `/Game/Core/L_Board25D_Prototype`, com logs em `TestLogs/Rework25D/Phase6C/20260823-visual-final/` e capturas atuais em `MeuProjeto/Saved/TestLogs/Phase6CVisual/`: `Steam_ManaGainPressure_639231311889860000.png`, `Steam_ManaFullNoTarget_639231312361580000.png`, `Steam_AutoSpecial_639231312524460000.png`, `Pharaoh_EternitySoul_639231312687330000.png`, `RoundTable_EqualityReference_639231312852990000.png`, `PowerfulFamily_FortuneGold10_639231322658170000.png` e `PowerfulFamily_FortuneGold4_639231322980410000.png`.
- Fortuna ficou registrada nos dois lados da mudança real de Ouro: Ouro `10` → scalar `×1,05` → Ataque `110,7`; após gasto real de deploy/merge, Ouro `4` → scalar `×1,02` → Ataque `107,5`.
- Todas as execuções finais carregaram `/Game/Core/L_Board25D_Prototype` e encerraram com os respectivos marcadores de sucesso, sem marcador de falha nos lotes finais.
- Documentação canônica atualizada: [[Rework 2.5D]], [[Roadmap Rework 2.5D]], [[Gameplay V2]], [[Sistema de Mana]], [[Poderes de Facção]], [[Efeitos do Gameplay V2]], [[Facções V2]], os quatro rosters, [[Pendências de Balanceamento]] e [[DocumentationAudit]], além dos callouts de estado ativos do vault. Nenhum documento obsoleto/removido foi recuperado.
- Estado honesto desta rodada: build, testes, runtime automatizado e validação visual específica estão aprovados. **FASE 6C — VALIDAÇÕES TÉCNICA E VISUAL CONCLUÍDAS; APROVAÇÃO MANUAL DO USUÁRIO PENDENTE.** O tuning continua provisório e roster/especiais individuais continuam fora do escopo até a Fase 6D.

## 2026-08-13 — Fundação Combat V2: auditoria e validação

- Auditoria registrada em `Docs/Checkpoints/Antes_Combat_Rework_V2.md`: commit base `ea4221b`, alterações locais preservadas e mapa das dependências V1.
- A fundação incremental Combat V2 está presente: versão de design, três raridades públicas, nove atributos, cinco papéis, uma Action por Guerreiro, catálogo de 13 status e compatibilidade explícita com V1.
- Compilação aprovada: `MeuProjetoEditor Win64 Development -NoUBA -NoUnity -NoPCH -WaitMutex` (`Result: Succeeded`).
- Testes headless aprovados: `RarityV2Test`, `BaseRarityProgressionTest`, `RarityRandomDrawTest`, `RecruitmentFocusRarityTest`, `WarriorStatsV2Test`, `WarriorRolesV2Test`, `SingleActionRuleTest`, positivos/negativos, Sangramento, Veneno, Cego, Provocado, Escudo, Crítico, Roubo de Vida, deslocamento e targeting.
- `CombatV2UITest` também passou e gerou `Saved/Screenshots/CombatV2UI.png`. A carta `Fixture` exibida nessa captura é exclusiva do teste e nunca é adicionada ao pool jogável; seu retrato de fallback é esperado. A validação integrada subsequente, `EntityInspectionVisualTest -TestDeck=Pharaoh`, passou com Nakhtu-Aa em uma partida real e gerou `Saved/Screenshots/EntityInspectionUI.png`.
- Corrigida uma falha concreta de interação: `TryDeployWarrior` concluía a transação válida, mas retornava `false`. Agora retorna sucesso ao final da implantação. As fixtures de automação também passaram a usar IDs ativos dos dados V2, em vez de IDs V1 removidos.
- Não foram inventados nem redesenhados novos Guerreiros nesta fundação. A migração individual dos Guerreiros permanece dependente do design fornecido pelo jogador.

## 2026-08-12 — Elenco V2: 60 Guerreiros

- Pool ativo atualizado para 15 Guerreiros e 4 Campos por facção: 60 Guerreiros e 16 Campos no total.
- Papéis globais: 12 Tanks, 12 Duelistas, 12 Assassinos, 12 Suportes e 12 Atiradores; raridades: 20 Comuns, 20 Incomuns e 20 Raras.
- Testes aprovados: `DataLoadTest` (76 cartas/4 facções) e `WarriorRosterValidationTest` (papéis 12/12/12/12/12).
- Corrigidos dano associado a Push/Pull e prioridade de retaguarda para ambos os lados da arena.
- Cada Guerreiro usa `VisualId` único. A próxima fase troca os atlas sob o contrato de arte, sem misturar estilos.
- Primeiro teste de atlas Faraó foi inspecionado e **reprovado**: o arquivo aparentava transparência, mas continha fundo quadriculado RGB e tamanho 1024x1536, fora do contrato 4xN de células 320px com alpha. O arquivo foi removido do projeto; nenhum visual inconsistente foi importado.
- `NewWarriorVisualIntegrityTest` deixou de testar uma lista fixa de 20 e agora consulta o catálogo ativo. Resultado aprovado: **60/60** retratos, animações, correspondência carta/tabuleiro, flipbooks e efeitos; 240/240 células utilizáveis e sem fallback nos personagens ativos.

## 2026-08-09 — correção da marca pública

- Corrigida a autoria exibida nos Créditos de `NexStudio` para **NexPoint**. O diretório físico `D:/NexStudio/...` foi preservado intencionalmente, pois é apenas o caminho local do workspace e renomeá-lo quebraria referências e ferramentas.

## 2026-08-09 — productização, Marco F em andamento: Main Menu

- Criado `/Game/Core/L_MainMenu` como mapa padrão, com GameMode e widget C++ próprios. O jogo não abre mais diretamente no tabuleiro.
- Correção de integração após teste do usuário: `EditorStartupMap` também passou de `L_Board2D` para `L_MainMenu`. Antes disso, o executável standalone abria corretamente no menu, mas abrir o projeto no Unreal continuava mostrando o tabuleiro e escondia visualmente o trabalho novo.
- O menu mostra **DIMENSIONAL COLLISION** e as seis entradas solicitadas: Jogar, Tutorial, Estatísticas, Configurações, Créditos e Sair. Jogar abre o tabuleiro e preserva a seleção dinâmica das quatro Facções.
- A identidade pública foi atualizada em `DefaultGame.ini` e no `.uproject`; o módulo C++ continua `MeuProjeto`.
- Build `MeuProjetoEditor -NoUnity -NoPCH` passou. A execução sem mapa explícito abriu `/Game/Core/L_MainMenu` e terminou com `MAINMENUFLOWTEST_SUCCESS`; captura enviada no chat em `Saved/Screenshots/MainMenu.png`.
- O Marco F permanece **em andamento**: introdução da partida, contagem e tela final persistente ainda não foram declaradas prontas. Ver [[Docs/Main_Menu_and_Match_Flow]].

## 2026-08-09 — productização, Marcos D/E: evolução ramificada e IA

- A evolução de Guerreiros agora exige a escolha de um entre dois caminhos no NV3. A escolha funciona na mão e no campo, pode ser adiada durante a Preparação e é persistida no tabuleiro/snapshot.
- Fusões NV3/NV4 exigem cartas do mesmo caminho. Caminhos diferentes são rejeitados sem consumir carta ou Ouro. O NV5 ativa modificadores e parâmetros reais de Capstone; o rollback também remove corretamente qualquer bônus temporariamente aplicado.
- As 80 especializações dos 40 Guerreiros foram validadas. Cartas e ficha mostram nomes públicos, caminho e Poder Máximo, preservando o mesmo retrato/atlas e o contrato artístico StyleLocked.
- Bots escolhem especializações legalmente de forma determinística, carregam o ramo no estado persistente e têm sua força abreviada calculada com bônus de ramo/Capstone.
- Build `MeuProjetoEditor Win64 Development -NoUnity -NoPCH` passou. Passaram os seis testes obrigatórios de especialização, a ficha NV5 e as regressões de evolução, bots, catálogo de quatro Facções e Conselho.
- Evidência e comandos: [[Docs/Checkpoints/2026-08-09_Productization_DE_Specializations]].

## 2026-08-09 — productização, Marco C: ficha, Conselho e Base

- A ficha de entidade foi ampliada sem alterar o estilo artístico: retrato do mesmo atlas usado no card/tabuleiro, Vida e Escudo em barras separadas, atributos em duas colunas, detalhes com rolagem e nomes públicos para sinergias e fontes de efeitos. As seções de Especialização e Poder Máximo já estão preparadas para o Marco D.
- O Conselho de Guerra ganhou cartões com categoria, Tier, escopo e valores legíveis. A escolha de alvo agora mostra o retrato real do Guerreiro, função, nível, posição, Campeão, especialização e efeitos; cartões com poucos alvos ficam centralizados em vez de preencher todo o modal.
- A Base deixou de receber um painel permanente sobre sua arte. O hitbox continua igual, mas os dados e a confirmação de dois cliques aparecem somente em tooltip contextual no hover/confirmação/pulso de evolução.
- O Editor foi recompilado com `-NoUnity -NoPCH`. Passaram `EntityInspectionUXTest` em 1280x720, 1280x800, 1920x1080 e 2560x1080, `CouncilPortraitTargetTest`, `BaseInteractionVisualTest`, `EntityInspectionTest`, `BaseUpgradeTest`, `WarCouncilDataTest`, `WarCouncilFlowTest` e `DataLoadTest`.
- As capturas foram inspecionadas e enviadas no chat. O checkpoint técnico completo está em [[Docs/Checkpoints/2026-08-09_Productization_C_Inspection_Council_Base]].

## 2026-08-08 — auditoria de integração: pool, bot e interface visível

- A auditoria confirmou uma diferença entre o executável Game validado e o PIE que estava aberto: o Game/stage possuía as mudanças recentes, mas o Editor carregava `UnrealEditor-MeuProjeto.dll` de **04/08**. Portanto, os painéis cinza e a lógica antiga vistos no PIE não eram prova de que a versão nova estivesse integrada naquela sessão.
- Corrigido também um erro real de dados: cada Facção tinha 10 Guerreiros definidos como ativos, embora o GDD vigente previsse somente 5. Agora o manifesto é a fonte única do pool: 5 Guerreiros + 4 Campos ativos por Facção. Sekhmet, Anúbis, Thoth, Khepri, Sobek e os cinco equivalentes da Era do Vapor foram preservados como `FutureContent` e não podem entrar na mão, compras, bots ou Mercado.
- A validação de pool passou a sortear 20.000 cartas e rejeita qualquer ID fora das 9 cartas permitidas da Facção. A validação de bot também verifica o manifesto em mão, campo, descarte e recompensas, além de registrar o livro-caixa da Preparação (`StartGold`, `Spent`, `Refund`) para impedir Ouro artificial na Rodada 1.
- A ficha de unidade ganhou fallback legível para Soldados da Base e invasores, eliminando `None | NV 1`. O resumo de resultado foi reduzido a uma ficha curta no topo da arena, preservando o botão de detalhes sem cobrir o tabuleiro.
- A correção foi recompilada e validada em pacote novo `ValidationStage/20260808_IntegrationAuditR2/Windows`: `FACTIONPOOLTEST_SUCCESS` (20.000 sorteios, somente 18 cartas ativas permitidas), `BOT_PARITY_TEST_SUCCESS` (incluindo livro-caixa da Rodada 1), `RARITYBALANCETEST_SUCCESS`, `SUPPORTPOOLREMOVALTEST_SUCCESS` e `ENTITYINSPECTIONTEST_SUCCESS`.
- A captura renderizada `CombatSummaryUI.png` confirma o resumo compacto no topo, com a arena visível. A DLL do Editor foi recompilada integralmente em **08/08 12:16** (`MeuProjetoEditor Win64 Development: Succeeded`) e contém os textos da ficha nova (`COMBATE ATUAL`) e do resumo compacto. Como o Editor estava fechado durante a compilação, a próxima abertura do projeto carregará esta DLL atualizada.
- Execução separada pelo alvo do Editor confirmou `ENTITYINSPECTIONTEST_SUCCESS`, `STRATEGIC_UI_TEST_SUCCESS: Mode=Summary` e `BOT_PARITY_TEST_SUCCESS` com `ActiveManifestOnly=true`; portanto a DLL que o PIE abrirá também recebeu, de fato, as mudanças de interface e paridade.
- A auditoria foi reforçada com `-EntityInspectionVisualTest`: o teste seleciona uma carta ativa da Facção em combate, exige que a ficha UMG real esteja visível e salva `Saved/Screenshots/EntityInspectionUI.png`. Em 08/08 ele passou com `RealUMG=true RichCard=true`; a captura foi inspecionada e enviada no chat.
- Após essa última compilação, a própria DLL do Editor foi testada novamente: `FACTIONPOOLTEST_SUCCESS` com 20.000 sorteios (`Manifest=12Each`, 18 cartas ativas, 10 Guerreiros ativos no total e 10 futuros) e `BOT_PARITY_TEST_SUCCESS` (`Round1Ledger=true`, `ActiveManifestOnly=true`).

## 2026-08-08 — bots persistentes, impactos, UI e áudio inicial

- Os sete bots agora mantêm tabuleiro, mão, ouro, descarte, Base, recrutamento e decisões persistentes. A preparação deles usa a mesma economia e as mesmas regras do jogador: 10 de Ouro inicial, mão até 5, perfil de raridade da Base, custo de implantação, limite de 4 Guerreiros/2 Campos, fusão grátis na mão, fusão implantada paga, venda de mão por 0 e reembolso normal de entidade implantada.
- A resolução bot-versus-bot continua abreviada nesta etapa, mas passou a partir de cartas, níveis, Campos e Soldados persistentes reais — não de contadores artificiais. Um combate headless quadro a quadro entre bots permanece uma evolução posterior, se for necessária para o balanceamento fino.
- Campos ofensivos não causam mais dano no momento do disparo: Morteiro aguarda o projétil chegar e Canhão Ferroviário aguarda a cabeça do raio alcançar o alvo. Os efeitos visuais acompanham esse tempo com trilha, núcleo, retícula, impacto, crítico, morte e pulsos de campo, sem duplicar dano.
- O HUD foi reorganizado: barra superior por blocos, REDE compacta à esquerda, arena central limpa, mão/Base/Campeão/Sinergias em painéis com hierarquia visual. A inspeção agora mostra retrato, nível, função, vida/escudo, atributos, combate atual, buffs, sinergias, pulsos e efeitos permanentes; clique fora ou Esc fecha a ficha.
- Foi iniciada a camada sonora sem assets externos: áudio PCM procedural a 22.050 Hz para golpes, projéteis, impactos/críticos, morte, cura, escudo, buff, seleção, evolução e sinergia. O mesmo evento visual aciona o som correspondente, com limite de repetição.
- Validação completa em executável **Game empacotado** (sem fechar o Editor do usuário): `FIELDIMPACTTIMINGTEST_SUCCESS`, `BOT_PARITY_TEST_SUCCESS`, `ENTITYINSPECTIONTEST_SUCCESS`, `AUDIOLAYERTEST_SUCCESS`, `BOARD_2D_VISUAL_TEST_SUCCESS` e `SPRITEFRAMEVALIDATIONTEST_SUCCESS` (22 visuais de unidades, 88 frames e 8 campos válidos). Esta linha não valida automaticamente um PIE que já esteja usando DLL antiga.
- O build `MeuProjeto Win64 Development` e o cook/stage de validação passaram. O pacote temporário de verificação está em `MeuProjeto/Saved/ValidationStage/20260808_CoreGameplay/Windows`; ele foi preservado para testes locais futuros.

## 2026-08-04 — HUD legível, Base NV5 e correção visual

- A lista lateral foi redesenhada como **REDE**: uma faixa única e legível com selo, jogador, Vida, barra e estado curto (`CASA`, `DUELO`, `AGUARDA` ou `FORA`). Ela mantém o scouting por clique, mas não rouba espaço da arena.
- A barra superior agora divide informações em quatro blocos: rodada/participantes, fase/tempo, Ouro/Vida e papel do próximo duelo. O antigo resumo de combate grande foi reduzido e afirma explicitamente: **“RESUMO AUTOMÁTICO — SEM ESCOLHA”**; `VER DETALHES` apenas expande estatísticas.
- Venda foi padronizada no **botão direito**: carta na mão é descartada por `+0 Ouro`; Guerreiro/Campo implantado vende imediatamente na Preparação pelo reembolso normal. O atalho `Delete` não é mais usado.
- Validacao adicional em 2026-08-04: `SellCardTest` agora simula o gesto real de botao direito na carta da mao, no Guerreiro e no Campo; os tres fluxos aprovaram (`RightMouseInput=true`).
- A Base vai de NV1 a NV5: custos `6/10/16/24`, Soldados `5/6/7/8/9`, multiplicadores `1,00/1,12/1,25/1,40/1,55` e raridades `55/28/13/4 → 30/30/28/12` (Comum/Incomum/Rara/Épica). Bots usam a mesma tabela.
- Fusão na mão continua gratuita. Fusão de uma carta da mão sobre Guerreiro/Campo implantado cobra o custo da cópia; uma falha restaura Ouro, carta e nível/cópias do alvo.
- Corrigidos sprites quebrados: atlas importados inválidos de `32×32` são rejeitados e substituídos pelos PNGs-fonte de células `320×320`; mão e tabuleiro usam o mesmo frame de animação.
- Validação integrada aprovada: build `MeuProjetoEditor Win64 Development`; `BASEECONOMYRULESTEST_SUCCESS`, `BASE_UPGRADE_TEST_SUCCESS`, `MERGE_TRANSACTION_TEST_SUCCESS`, `SELLCARDTEST_SUCCESS`, `SPRITEFRAMEVALIDATIONTEST_SUCCESS` e `StrategicUITest=NewWarriors/Summary` (capturas renderizadas enviadas no chat).
- Auditoria posterior corrigiu três testes que ainda carregavam premissas antigas. A regra atual, consolidada em 08/08, valida 9 cartas ativas por Facção (5 Guerreiros + 4 Campos), 10 Guerreiros futuros e 6 Suportes futuros; `CardDragTest`/`DragPreviewTest`/`FieldVisualTest` encerram corretamente; `FieldVisualTest` usa fixture de Campo determinística; e `UnitCombatTest` voltou a executar a validação real de combate. Todos precisam ser executados novamente após a correção atual do manifesto.
- Revisar com o jogador: linguagem final da **REDE** após uso em uma partida real; a implementação atual privilegia leitura rápida e deixa a arena como foco.

## 2026-08-04 — Trilha dos Comandantes (HUD compacto)

- A antiga lista alta de jogadores foi substituída por uma faixa lateral compacta chamada **REDE**. Cada participante agora ocupa um sinal curto: sigilo geométrico colorido, identificador (`VOCE`/`P2`–`P8`), Vida numérica e barra de Vida.
- O campo atual continua destacado como `CASA`; o oponente da rodada recebe `DUELO`; observação de outro tabuleiro mostra `FOCO`; e participantes eliminados mostram `FORA`. Isso reduz texto repetido e deixa a leitura do duelo imediata sem copiar a apresentação do TFT.
- A arena ganhou a largura antes ocupada pela lista. Não foram usados retratos realistas ou assets novos: os sigilos usam apenas a paleta de jogador já replicada, mantendo a linguagem 2D simples e compatível com animações futuras.
- O clique de scouting foi preservado: clicar em `P2`–`P8` ainda observa o respectivo campo, e clicar em `VOCE` volta ao próprio campo. A ordem permanece fixa nesta etapa para que o alvo do clique nunca mude de lugar durante o combate.
- Validação concluída: build `MeuProjetoEditor Win64 Development` aprovado em 2026-08-04; `StrategicUITest=NewWarriors` concluiu com `STRATEGIC_UI_TEST_SUCCESS: Interactive=true` e gerou a captura vigente em `MeuProjeto/Saved/Screenshots/NewWarriorsUI.png`.

## 2026-08-02 — simplificação do protótipo e consistência carta/campo

- Removidos do loop ativo: Conselho de Guerra, Diretivas, Selos e especializações de Guerreiro. A partida não cria mais essas fases ou painéis.
- Evolução agora é linear: Guerreiro NV1–NV5, Campo NV1–NV3 e Suporte sem evolução. Fusão na mão e sobre Actor implantado usa as mesmas regras.
- O Mercado substituiu a oferta de Selo por Reserva de Ouro; o Vale de Base continua ativo.
- A miniatura de uma carta de Guerreiro passou a usar o primeiro frame idle da mesma animação usada pelo Actor no tabuleiro. Assim mão, prévia e campo mostram a mesma identidade visual.
- Validação concluída em 2026-08-04 sem fechar o Editor do usuário: build `MeuProjetoEditor Win64 Development` aprovado; `EvolutionTest=Rules` confirmou Guerreiro NV5, Campo NV3 e Suporte sem evolução; `MatchLoopTest` concluiu 8 jogadores/5 rodadas sem fase de Conselho; `NewWarriorVisualIntegrityTest` confirmou 10/10 retratos de carta idênticos ao primeiro frame da unidade em campo.
- Captura renderizada e enviada no chat: `MeuProjeto/Saved/Screenshots/NewWarriorsUI.png`. A correção do caminho de captura também aceita uma Facção já pré-selecionada, evitando encerrar o teste ao tentar selecioná-la pela segunda vez.
- Revisar depois: remover os tipos/arquivos legados do Conselho somente após esta versão simplificada estar aprovada em jogo.

O histórico das iterações antigas foi movido para `_Arquivo/2026-07-prototipos-antigos/Log_da_IA.md` para evitar que regras substituídas sejam confundidas com o GDD atual.

## 2026-07-28 — Limpeza e consolidação

- GDD reduzido aos documentos vigentes e reescrito sem regras contraditórias.
- Notas de deck substituídas e diário vazio arquivados.
- Canvas renomeado para `Mapa do GDD.canvas`; artes de referência preservadas.
- Projeto Unreal preserva somente fontes, configurações, mapa, script de criação e binários necessários.
- Resultados antigos de automação, caches e intermediários regeneráveis foram selecionados para remoção.

## Estado funcional preservado

- 8 participantes, 100 de Vida e fases Preparação/Combate/Resultado.
- Duas Facções com pool infinito de Guerreiros e Campos; Suportes ficam preservados como conteúdo futuro fora do pool ativo.
- Cinco Soldados independentes por lado compartilhando um slot lógico por equipe.
- Evolução de Guerreiro na mão/campo até NV5; Campo até NV3; Suporte sem evolução.
- Base funcional até NV5, sincronizada ao perfil de raridade de recrutamento.

## Próximas prioridades

1. Implementar efeitos e posicionamento de Suporte/Campo.
2. Substituir figuras procedurais por sprites e animações 2D.
3. Revisar economia e balanceamento após os efeitos estarem jogáveis.

## Resultado da limpeza

- Cerca de 4,5 GB de `Intermediate`, além de `DerivedDataCache` e resultados antigos de `Saved`, foram retirados do workspace.
- Por segurança, os diretórios anteriores estão temporariamente recuperáveis em `D:/NexStudio/_CleanupTrash_prototipo2d_20260728`.
- `Saved` mantém somente 5 logs relevantes e 2 capturas atuais.
- O projeto principal agora contém apenas `Binaries`, `Config`, `Content`, `Saved`, `Scripts`, `Source` e o `.uproject`.
- Teste pós-limpeza aprovado: seleção de deck, composição da mão, fusão NV1→NV2, grade e pelotão independente.
- Captura vigente: `MeuProjeto/Saved/Screenshots/CurrentPrototype.png`.
- Log vigente: `MeuProjeto/Saved/Logs/PostCleanupValidation.log`.

## 2026-07-28 — Dados externos e regras de evolução

- As 24 definições de carta, os dois decks de 102 cartas e o balanceamento inicial foram movidos para JSON em `Content/Data`.
- A mão e as pilhas guardam apenas o estado da instância; nome, custo, tipo, atributos e habilidades vêm do catálogo central.
- Regra confirmada: Guerreiro evolui até NV5, Campo evolui até NV3 e Suporte nunca evolui.
- A abertura continua garantindo três Guerreiros (com um par), um Suporte e um Campo.
- Criados registros centrais para unidades, ocupação de slots, combate e progressão da Base, reduzindo buscas globais por Actor.

## 2026-07-28 — Primeira passagem funcional de Suporte e Campo

- Os seis Suportes agora saem da mão, consomem Ouro e vão ao descarte somente após alvo/custo válidos.
- Efeitos iniciais implementados: Vento do Deserto, Ritual de Embalsamamento, Riquezas do Nilo, Sobrecarga de Pressão, Engrenagens Lubrificadas e Apito da Fábrica.
- Campos podem ser arrastados para slot livre, ficam registrados no tabuleiro e aparecem no HUD com seu nível.
- Dois Campos iguais e do mesmo nível podem ser fundidos apenas na mão; o limite rígido é NV3.
- Tentativas inválidas preservam carta e Ouro. Suportes não entram na lógica de fusão.
- Build `Game` e `Editor` aprovados. Teste automatizado isolado aprovou catálogo, tabuleiro e limites de evolução (`CARD_EVOLUTION_LIMITS_SUCCESS`).
- Captura enviada no chat: `C:/Users/ruben/AppData/Local/Temp/CodexVerticalSlice_20260728/Saved/Screenshots/Board2D.png`.
- Teste de ação executado nos dois decks: Faraó usou Embalsamamento + Pilar; Vapor usou Apito + Morteiro. Ambos terminaram com `CARD_ACTION_TEST_SUCCESS` e código de saída 0.

### Pendências registradas naquele ponto (resolvidas abaixo)

- Os Atores de Campo já eram posicionados, mas seus oito efeitos de combate ainda seriam conectados ao coordenador.
- Reposicionamento de unidades já colocadas e confirmação de evolução da Base seguem como próximas prioridades.

## 2026-07-28 — Vertical slice estratégica concluída

- Criado `UNSCardActionComponent`: o PlayerController encaminha as ações e o componente centraliza validação, Ouro, criação, descarte, fusão e rollback.
- Os oito Campos agora atuam no Combate: Gafanhotos, Areia Movediça, Pilar, Estátua, Tesla, Morteiro, Eletroímã e Canhão Ferroviário.
- Campo evolui apenas na mão até NV3. Campo já posicionado não recebe fusão nesta etapa.
- Guerreiros implantados podem ser reposicionados gratuitamente durante a Preparação; lado inimigo, Soldados, Campos e slots ocupados são bloqueados.
- Papéis estratégicos ativos: Tank, Assassin, Ranged, Bruiser, Support, Disruptor e AntiTank. Ranged recua, Assassin busca alvo frágil e AntiTank busca maior Vida.
- Combate usa separação suave e aleatoriedade determinística por unidade. Não existe mais `TActorIterator` para busca de alvo.
- Base implementada até NV3 com confirmação em dois cliques: 5/6/7 soldados e multiplicadores x1,00/x1,12/x1,25.
- HUD procedural mostra Base/custo, função da unidade, escudo, lentidão/root e Campo/nível/atividade.
- README, documentação técnica e notas do GDD foram atualizados.

## Evidência de testes finais

- Build `Game` e `Editor`: aprovados.
- `DATA_LOAD_TEST_SUCCESS`: 24 cartas, 2 decks, 102 cartas por deck e parâmetros válidos.
- `SUPPORT_PLAY_TEST_SUCCESS`: Faraó e Vapor, com alvo, descarte, efeito, bloqueio em Combate e Ouro transacional.
- `FIELD_EFFECT_TEST_SUCCESS`: 8/8 efeitos observados, ocupação e Ouro validados.
- `UNIT_REPOSITION_TEST_SUCCESS`: movimento livre e todos os bloqueios validados.
- `MERGE_TRANSACTION_TEST_SUCCESS`: falha forçada preservou carta, nível, cópias e Ouro.
- `COMBAT_ROLES_TEST_SUCCESS`: Assassino, AntiTank, Ranged, Tank e separação validados.
- `BASE_UPGRADE_TEST_SUCCESS`: NV1→NV2→NV3, falta de Ouro, Combate e limite máximo validados.
- Regressões aprovadas: evolução, drag-and-drop, combate, loop de oito participantes e seleção dos dois decks.
- Layout exercitado em 1280×720, 1920×1080 e 2560×1080.
- Capturas foram enviadas diretamente no chat, sem fechar a sessão Unreal do usuário.

## Limitações reais restantes

- Sete adversários externos ainda são simulados; não há multiplayer real.
- Naquele ponto, inimigos ainda não escolhiam Campos como alvos; resolvido na vertical slice visual abaixo.
- Naquele ponto, arte e animações ainda eram procedurais; substituídas pela apresentação visual abaixo.

## 2026-07-29 — Correção da versão carregada no Editor

- A captura do usuário comprovou que o PIE ainda executava a versão antiga: a Base não exibia nível/custo e os Guerreiros não exibiam seus papéis.
- `Ctrl+Alt+F11` não substituiu o módulo principal porque esta refatoração adicionou novas classes refletidas (`UCLASS`) e alterou layouts C++; esse tipo de mudança exige compilação completa com o Editor fechado.
- A DLL principal estava datada de 27/07. Ela foi recompilada diretamente no projeto e atualizada em 29/07 às 20:40.
- Build `MeuProjetoEditor Win64 Development`: `Result: Succeeded`.
- Teste do projeto principal: `DATA_LOAD_TEST_SUCCESS` (24 cartas, 2 decks de 102 e balanceamento válido).
- Teste visual do projeto principal: `BOARD_2D_VISUAL_TEST_SUCCESS`, incluindo 20 slots por lado, 5 Soldados independentes no slot compartilhado e Base NV1.
- Captura atual: `MeuProjeto/Saved/Screenshots/Board2D.png`.

## 2026-07-29 — Vertical slice visual 2D

- O `DrawHUD` procedural deixou de ser a apresentação principal; a interface agora é uma árvore UMG persistente. O modo antigo permanece somente com `-LegacyHUD`.
- Criados catálogo visual central, câmera ortográfica/arena, componentes visuais próprios para unidades e Campos e conversão única da grade para o mundo.
- Terras do Faraó e Era do Vapor receberam arenas próprias. Base, entrada inimiga, zonas de combate e identidade de cada deck são reconhecíveis sem uma grade permanente.
- Cartas agora possuem moldura por tipo/tema, retrato, nome, custo, nível, descrição, hover, arraste e indicação de fusão.
- Unidades usam desenhos chapados, contorno forte e poucas cores. Essa é uma decisão deliberada para permitir poses, recorte e animação futura; artes detalhadas de personagem não foram incorporadas.
- Feedbacks implementados: Idle/Walk/Attack/Hit/Death, Vida, escudo, crítico, dano/cura flutuante, buffs/debuffs, pulso de Campo e melhoria da Base.
- Campos têm estrutura própria, Vida, reação de dano e estado destruído. Inimigos agora podem atacá-los quando bloqueiam o caminho, sem abandonar a prioridade geral por unidades.
- Layout validado em 1280×720, 1920×1080 e 2560×1080 ultrawide, com compensação de DPI do viewport.
- Build `MeuProjetoEditor Win64 Development`: aprovado.
- Teste visual dos dois temas: aprovado (`VISUAL_CATALOG_READY`, `BOARD_GRID_20_SOLDIER_SQUAD_VALIDATION_SUCCESS`, `SELECTED_DECK_VALIDATION_SUCCESS`).
- Teste funcional dos oito Campos: aprovado, incluindo posicionamento transacional e alvo inimigo (`FIELD_EFFECT_TEST_SUCCESS ... EnemyTargeting=true`).
- Regressão final aprovada: catálogo/dados, evolução, drag-and-drop, Suporte, Base NV1→NV3, combate automático e loop completo de oito participantes.
- Capturas foram enviadas diretamente no chat durante o trabalho.

### Decisões para revisão

- Manter cenários estáticos relativamente ricos, mas personagens/estruturas animáveis simples e modulares.
- Próxima evolução artística recomendada: separar cada personagem em cabeça, tronco, braços e arma e criar um pequeno conjunto de poses/flipbooks, sem redesenhar gameplay ou decks.

## 2026-07-29 — Fechamento dos feedbacks visuais

- Criado `UNSVisualEffectSubsystem`, desacoplado da lógica de desenho, para flecha, impacto, Tesla, Morteiro, Praga, Areia, escudo, vapor, buff e efeitos de área.
- O HUD usa pool fixo de 20 conjuntos de linha/pulso/rótulo; não cria widgets durante o combate.
- Suportes emitem feedback visual no alvo ou centro aliado. Os testes agora exigem `VisualFeedback=true`.
- Campos emitem efeitos específicos e o teste dos oito Campos exige feedback ativo, além do alvo inimigo.
- Durante drag-and-drop, a mensagem contextual mostra custo e destino, células inválidas ficam vermelhas, Campos mostram área e Suportes globais destacam a Base.
- A Base agora reage a hover, preservando o pulso de evolução.
- Novos cenários automatizados: `DragPreviewTest`, `FieldVisualTest` e captura de VFX no `UnitCombatTest`.
- Capturas enviadas no chat: arraste com preview, Campo ativo e combate com flecha/raio/Morteiro/Areia.
- Regressão pós-VFX aprovada: dados, evolução, drag, reposicionamento, rollback, papéis, Base, Suporte, oito Campos, combate, loop completo e seleção de decks.
- Layout pós-VFX aprovado em 1280×720, 1920×1080 e 2560×1080.

## 2026-07-30 - Campo ofensivo, fusao implantada, bots e cenarios simplificados

- Removida a segunda imagem recortada da Base. A Piramide/Casa de Maquinas pintada no proprio cenario e agora a unica representacao visual; a regiao continua clicavel, mostra nivel/custo e reage ao hover.
- Campos foram separados por funcao. Estruturas continuam no lado aliado. Praga de Gafanhotos e Areia Movedica sao magias de debuff e devem ser lancadas em slots da metade inimiga.
- A grade e o preview de arraste mostram lados validos e invalidos de acordo com a carta. Magias ofensivas nao possuem barra de Vida e nao podem ser atacadas como estruturas.
- Fusao em campo implementada para Guerreiro e Campo: arrastar uma copia de mesmo ID e mesmo nivel sobre o Actor implantado evolui sem custo adicional. Guerreiro vai ate NV5; Campo ate NV3; Suporte continua sem evolucao. A transacao restaura o estado se qualquer etapa falhar.
- Os sete bots agora possuem estado persistente de Ouro, tema, nivel de Base, quantidade de Guerreiros e quantidade de Campos. Eles compram/melhoram o tabuleiro a cada rodada e o adversario local e criado a partir desse estado real.
- O papel local alterna: rodadas impares defendendo e pares atacando. As batalhas entre bots usam a forca dos tabuleiros montados, com pequena variacao deterministica, em vez de um resultado totalmente aleatorio.
- Os cenarios Farao e Vapor foram redesenhados em linguagem 2D simplificada: formas grandes, contorno forte, cel shading leve, paleta limitada e menos microtextura, para combinar com os bonecos e facilitar a leitura do combate.
- As versoes detalhadas anteriores foram preservadas em `Docs/ArtArchive/DetailedArenas`.
- Capturas aprovadas: `Docs/Screenshots/Board_Pharaoh_Stylized.png` e `Docs/Screenshots/Board_Steam_Stylized.png`.

### Evidencia desta entrega

- Build `MeuProjeto Win64 Development`: aprovado.
- Build `MeuProjetoEditor Win64 Development`: aprovado depois que o processo do Editor deixou de estar ativo.
- Build cozida e staged sem interromper o Unreal Editor aberto: aprovada.
- `CARD_FIELD_EVOLUTION_TEST_SUCCESS`: fusao mao -> Guerreiro implantado, NV2, 2 copias, custo adicional zero.
- `CARD_ACTION_TEST_SUCCESS`: Suporte e Campo transacionais; Praga posicionada na coluna 4, metade inimiga.
- `FIELD_EFFECT_TEST_SUCCESS`: 8/8 efeitos, alvo, Ouro, registro e feedback visual aprovados.
- `MATCH_FULL_LOOP_VALIDATION_SUCCESS`: 8 participantes, partida concluida e reiniciada.
- Logs `LOCAL_ROLE` confirmam DEFENSE na rodada 1 e ATTACK na rodada 2.
- Logs `BOT_DECISION`, `BOT_ARMY_READY` e `BOT_BATTLE_RESOLVED` confirmam economia, exercitos e confrontos dos bots.

### Observacao para a sessao aberta

- O Editor foi mantido aberto conforme solicitado. Como houve alteracao de classes C++ refletidas, a sessao atualmente carregada continua com a DLL anterior. As capturas e testes vieram de uma build separada atualizada. Reiniciar o Editor quando for conveniente carregara esta versao no PIE.

## 2026-07-30 — Refatoração de Facções, invasão real e leitura visual V2

### Gameplay implementada

- O conceito visível de Deck foi migrado para **Facção**. Terras do Faraó e Era do Vapor compram de pools infinitos; não existe mais monte fixo de 102 cartas.
- Compra em duas etapas implementada: Comum 55%, Incomum 28%, Rara 13% e Épica 4%, seguida do peso individual da carta. A abertura não força composição nem par; apenas impede uma mão inteira de Suportes.
- Os oito tabuleiros agora têm estado persistente. Bots guardam Facção, Base, Ouro, Guerreiros, Campos e formação entre rodadas.
- Ataques locais ocorrem na arena real do defensor. Soldados, no máximo quatro Guerreiros, Campeão e buffs ofensivos viajam; Base, Campos e auras territoriais do atacante permanecem em casa.
- A formação atacante usa espelhamento horizontal único e reversível. Snapshot de combate restaura o tabuleiro local sem duplicar Actors.
- Momentum de Invasão por 3 segundos: +12% de movimento, +10% de velocidade de ataque e 35% de resistência à duração de controle.
- Limites transacionais: 4 Guerreiros e 2 Campos. Quinta/terceiro rejeitados preservam Ouro e mão.
- Venda de Guerreiro e Campo durante a Preparação: `máximo(1, piso(custo × cópias × 50%))`. `Delete` mostra o valor e pede confirmação; Combate bloqueia a operação.
- Uma Moeda de Campeão por partida. `C` marca uma instância, concede +20% aos ataques básicos, persiste na evolução e retorna após venda.
- Observação gratuita dos outros sete tabuleiros durante a Preparação, em tempo real, somente leitura e com mão oculta.
- Oito sinergias posicionais/condicionais implementadas e recalculadas sem acumular por frame; o bônus some quando a condição deixa de existir.

### Direção visual

- Removidas molduras quadradas persistentes de unidades/Campos e a grade permanente. Grade e validação aparecem apenas durante arraste.
- Criados cenários V2 de Faraó e Vapor com formas largas, contorno firme, paleta limitada e cel shading leve. Eles combinam com os bonecos simplificados e evitam microdetalhe difícil de separar ou animar.
- Fontes: `MeuProjeto/Content/Art/Board/Arena_Pharaoh_V2.png` e `Arena_Steam_V2.png`; assets Unreal importados no mesmo diretório.
- Prompt de direção: arena 2D horizontal vazia, leitura clara, poucos adereços nas bordas, sem personagens, texto ou grade, sem fotorrealismo e sem microtexturas.

### Documentação consolidada

- `README.md` e `decks.md` removem as regras antigas de 102 cartas e composição fixa.
- Criados `Docs/Faccoes_Pool_Raridades.md`, `Docs/Ataque_Defesa_Formacoes.md`, `Docs/Campeao_Venda_Sinergias.md` e `Docs/Balanceamento_Raridades.md`.
- `Docs/Refatoracao_Gameplay.md` descreve as autoridades atuais, snapshots, transações e critérios de extensão.

### Decisões temporárias para revisão

- Mantidos os custos atuais das 24 cartas; raridade altera frequência, não aplica fórmula automática de custo.
- O bônus anti-tanque inato de 35% do Soldador foi removido e substituído pela sinergia condicional de +10%, reduzindo vantagem automática.
- Os bots continuam locais e determinísticos. Rede multiplayer fica fora desta vertical slice, mas o estado persistente já separa cada participante.
- Próxima revisão de arte recomendada: transformar os bonecos em peças modulares/flipbooks mantendo exatamente a linguagem simples dos cenários V2.

### Evidência final desta refatoração

- Builds `MeuProjeto Win64 Development` e `MeuProjetoEditor Win64 Development`: aprovadas.
- Dez testes de aceitação executados após a build final: 10 marcadores de sucesso, 0 falhas e código 0 em todos os processos.
- `FactionPoolTest`: 20.000 compras, duas Facções, distribuição 55/28/13/4 e todas as cartas observadas.
- `AttackDefenseBalanceTest`: 1.000 confrontos, taxa ofensora 51,2%, formação e Campos alterando o resultado sem vitória garantida.
- Regressões aprovadas nos dois temas: evolução, Suporte, Campo, rollback de fusão e drag renderizado; loop completo com oito participantes aprovado.
- Capturas finais inspecionadas e enviadas no chat: `Docs/Screenshots/Board_Pharaoh_FactionOverhaul.png` e `Board_Steam_FactionOverhaul.png`.

## 2026-07-31 — Inspeção, buffs permanentes, interação TFT e arte V3

- Sprites agora encaram automaticamente o alvo; sem alvo, usam o deslocamento horizontal. Uma tolerância evita tremulação e somente a imagem do personagem é espelhada.
- Criado modelo de buffs permanentes vinculado a `InstanceId`, com origem, persistência, modificadores, snapshots e estatísticas resolvidas para combate/UI.
- Clique em Guerreiro, Soldado, inimigo ou Campo abre inspeção somente leitura com atributos finais, buffs e sinergias. Funciona na Preparação, Combate e observação; `Esc` fecha.
- Criado painel de sinergias derivado do `CombatCoordinator`, com progresso por componentes distintos, estado ativo e contribuidores. A captura manual encontrou e corrigiu um falso `Eletroímã + Morteiro 2/2` causado por unidades sem habilidade.
- Estruturas implantadas podem ser reposicionadas gratuitamente na Preparação, preservando identidade e buffs. Magias ofensivas, lado inimigo, slots ocupados e Combate continuam bloqueados.
- O atalho `C` foi removido. A Moeda de Campeão agora é arrastada do HUD para um Guerreiro válido; drop inválido não consome.
- Removido o bloco persistente `FACÇÃO ∞` do HUD da partida. Seleção inicial de Facção e regras de pool permanecem.
- Adicionados slots de assets futuros por referências suaves e eventos visuais desacoplados para flipbooks, VFX, buffs, sinergias, Campeão e seleção.
- Arenas V3 geradas como edição dos V2 e integradas sem sobrescrever originais: contorno firme, cores chapadas e menos microtextura para combinar com os bonecos.
- Capturas reais enviadas no chat e salvas em `Docs/Screenshots/Board_Pharaoh_VisualSystems_V3.png` e `Board_Steam_VisualSystems_V3.png`.

### Validação

- Builds `MeuProjeto` e `MeuProjetoEditor` Win64 Development aprovadas também em compilação sem PCH/unity.
- Sete novos testes aprovados: `SpriteFacingTest`, `PermanentBuffTest`, `EntityInspectionTest`, `SynergyPanelTest`, `FieldRepositionTest`, `ChampionTokenDragTest` e `MatchHudCleanupTest`.
- Dez testes de aceitação anteriores aprovados, sem falhas.
- Regressões aprovadas: dados, evolução NV5/NV3, Suporte e oito Campos nas duas Facções, rollback de fusão, combate real e loop completo de oito jogadores.

### Decisões para revisão

- Defesa resolvida permanece normalizada como redução de dano (`0–0,85`), não pontos absolutos.
- O painel de inspeção ocupa uma sobreposição lateral apenas quando há entidade selecionada; o tabuleiro permanece inteiro no restante do tempo.
- Próxima etapa visual recomendada: validar um único Guerreiro com flipbooks modulares antes de produzir todo o elenco.

## 2026-08-01 — animações reais, VFX de combate, arenas V4 e Suportes suspensos

- Criadas arenas V4 do Faraó e Vapor a partir das V3, sem sobrescrever versões antigas. O desenho agora usa menos volume/microtextura e combina com o contorno e as cores chapadas dos bonecos.
- Criados dois atlases originais 6×4 com fundo transparente. Cada Soldado/Guerreiro possui Idle A/B e Walk A/B com poses reais.
- A máquina visual mantém Idle, Walk, Attack, Hit e Death. Idle/Walk trocam frames; unidades recebem fase determinística independente.
- A direção automática permanece presa somente ao personagem. Ao sair do Combate, todas as unidades do jogador voltam a olhar para a direita.
- Criado catálogo reutilizável e pool fixo de 64 eventos. Foram adicionados golpe, flecha, fogo, impacto, crítico, cura, escudo, morte, Tesla segmentada, morteiro em arco, atração, onda, aura e canhão ferroviário.
- Os oito Campos receberam sinais próprios. A camada visual não calcula ou aplica dano.
- As seis cartas de Suporte foram marcadas `FutureContent`; definições, IDs, enums e código foram preservados. A sanitização de mãos antigas não concede Ouro e repõe somente quando necessário.
- Pool ativo configurado em Guerreiro 78 / Campo 22; com dois Campos, o peso de Campo recebe multiplicador 0,72.
- Builds Game e Editor `Development -NoPCH -NoUnity`: aprovadas.
- Novos testes aprovados: `WalkAnimationTest`, `AttackVisualTest`, `FieldVfxTest`, `BaseSoldierVisualTest`, `SupportPoolRemovalTest` e `VisualStressTest`.
- Regressões aprovadas: dados, evolução, Campos, compatibilidade interna de Suporte, fusão, combate, loop de 8 jogadores, ataque/defesa, bots, limites, venda, Campeão, scouting, sinergias, inspeção, drag, reposicionamento, base e direção pós-combate.
- Validação visual em velocidade normal aprovada para as duas Facções; capturas: `Docs/Screenshots/Board_Pharaoh_VisualEvolution_V4.png` e `Docs/Screenshots/Board_Steam_VisualEvolution_V4.png`.
- Decisão temporária para revisão: atlases PNG são usados diretamente pelo renderer runtime atual. Os slots Paper2D/flipbook permanecem prontos para futura importação de produção.

### Auditoria final de aceite

- Os seis testes visuais foram fortalecidos para validar comportamento, não somente presença de dados: transição Idle/Walk/Idle, fallback ausente, overlays sem espelho, impactos atrasados, ausência de dano duplicado, formações 5/6/7, ativação real dos oito Campos, troca de campo observado e combate máximo.
- Criados perfis próprios para os dez Guerreiros e o Soldado comum. Ataque, projétil, impacto, cor, largura, velocidade e efeito secundário são resolvidos no catálogo visual sem participar do cálculo de dano.
- Impactos de projétil agora podem começar após atraso visual; eventos pendentes não são desenhados antes da chegada e são limpos com segurança.
- A troca de tabuleiro observado limpa efeitos ativos e pendentes. `SpawnActor` não exibe mais o fallback magenta antes de `InitializeUnit/InitializeField` definir o `VisualId`.
- Pulsos e áreas UMG foram arredondados; os quadrados provisórios observados na primeira captura de combate foram removidos.
- Seleção de Facção atualizada de `3 SUPORTES | 4 CAMPOS` para `POOL ATIVO: 78% GUERREIROS | 22% CAMPOS`.
- Builds Editor e Game `Development -NoPCH -NoUnity` aprovadas. Os seis testes visuais, Campos nas duas Facções, compatibilidade interna de Suporte, direção pós-combate, scouting, transição de ataque, combate real e loop completo passaram.
- Capturas de combate em velocidade normal: `Docs/Screenshots/Combat_VisualEvolution_Final.png` e `Docs/Screenshots/Combat_Steam_VisualEvolution_Final.png`.

### Fechamento Paper2D da auditoria

- O script `MeuProjeto/Scripts/create_unit_flipbooks.py` importou os atlases e gerou 48 `PaperSprite`, 24 `PaperFlipbook` e 2 texturas persistentes, totalizando 74 assets validados pelo Unreal.
- `FNSVisualAssetSlots` agora aponta para Idle/Walk de todas as 12 unidades. O catálogo prefere as texturas importadas e conserva o PNG bruto como fallback seguro.
- Corrigidas as linhas do atlas Vapor para Operário da Caldeira e Colosso do Carvão, evitando que reutilizassem por engano as poses do Soldado/Guarda.
- `WalkAnimationTest` passou carregando os 24 flipbooks e validando dois keyframes reais em cada estado, além de retorno a Idle, direção, fases independentes e fallback estático.
- Validação final em velocidade normal passou para Faraó e Vapor (`UnitsMoved=true`, `UnitsAttacked=true`, `BoardResultUsed=true`). Capturas enviadas no chat e salvas em `Docs/Screenshots/Combat_VisualEvolution_Paper2D_Pharaoh.png` e `Combat_VisualEvolution_Paper2D_Steam.png`.
- Regressão final `SpriteFacingTest` aprovada: prioridade do alvo, fallback por movimento, zona morta, espelho somente do personagem e `CombatEndResetsPlayerRight=true`.

## 2026-08-01 — correção sistêmica de sprites, Campos sobreviventes e inspeção

- As quatro capturas do usuário mostravam fragmentos de pés, armas e capacetes, barras sem corpo e pilhas de sprites mortos. A correção foi aplicada no pipeline inteiro: atlas em `Clamp`, brush `NoTile`, inset de meio texel e apresentação de morte sem rotação para fora do widget.
- Death agora oculta Vida, Escudo, nível, status, Campeão e seleção imediatamente; o corpo dissipa em 0,7 s e a UI volta ao normal na Preparação.
- O combate real passou de timer fixo para eliminação: Soldados, Guerreiros e todos os Campos vivos contam. Estruturas e magias ofensivas podem ser atacadas; o último Campo mantém o round ativo e participa da contagem/desempate. Timeout de 60 s existe apenas como proteção contra impasse.
- Clique fora de uma entidade limpa `SelectedUnit/SelectedField`, fechando o painel sem consumir o clique que pode iniciar carta, drag ou Base.
- Novos testes aprovados: `SpriteIntegrityTest` (12 unidades/48 frames), `CombatFieldPersistenceTest` (estrutura e magia) e `EntityInspectionTest` com `ClickOutsideClose=true`.
- Regressões aprovadas: `FieldVfxTest`, `AttackVisualTest`, `SpriteFacingTest`, `MatchLoopTest` e `UnitCombatTest` nos dois temas.
- Capturas após a correção, inspecionadas e enviadas no chat: `Docs/Screenshots/Combat_SpriteCleanup_Pharaoh.png` e `Combat_SpriteCleanup_Steam.png`.

## 2026-08-01 — diagnóstico definitivo e correção global dos atlas

- A nova captura do usuário provou que o inset de meio texel não resolvia a causa. A reprodução controlada confirmou que pedaços de armas, pés e capacetes já existiam dentro das células erradas dos PNGs V1.
- Causa exata: desenhos ultrapassavam a grade do atlas. O Rifleiro de Pressão excedia 20 px para a célula seguinte; Anúbis e Canhão Ferroviário também invadiam células vizinhas.
- Os atlas V1 foram preservados. Foram gerados atlas `Isolated_V2` com componentes separados e padding real: 320×320 para unidades e 416×512 para Campos.
- Atualizados no lugar 48 PaperSprites, 24 PaperFlipbooks e 2 texturas persistentes. Criado normalizador central com Clamp, Nearest, NoMipmaps, Pixels2D e NeverStream.
- Criados `-SpriteArtifactReproductionTest`, `-SpriteArtifactUseLegacyAtlases` e `-SpriteArtifactDebug`. O debug exibe recorte/pivot/frame/componentes e oferece F1–F7 para isolar camadas disponíveis.
- Evidências completas antes/depois foram enviadas no chat e estão em `Docs/Screenshots/SpriteArtifacts/`.
- Validação anterior: 48 frames de unidade + 8 Campos, 49 erros de margem. Validação posterior: 56/56, zero erro.
- Suíte final aprovada com código 0: reprodução, frame validation, facing, walk, attack, 8 Field VFX, visual stress e artifact stress. Estresse: 26 atores, 320 efeitos, pool 64, zero resíduo.
- Documentação: `Docs/Diagnostico_Artefatos_Sprites.md` e `Docs/Pipeline_Sprites.md`.
- Não há decisão de design pendente. Sombra e arma continuam embutidas no sprite 2D; isso é explicitado pelo modo debug.

### Complemento final da auditoria de artefatos

- O teste de reprodução foi expandido para 13 capturas imutáveis por fase: Spawn, Idle, Walk, Facing, segunda inversão, Combate, Campos, troca/fallback de `VisualId`, recriação, scouting, retorno, ataque no tabuleiro inimigo e retorno para casa.
- As 26 evidências finais estão em `Docs/Screenshots/SpriteArtifacts/SpriteArtifact_Before_*.png` e `SpriteArtifact_After_*.png`; nenhum arquivo é sobrescrito pelo teste.
- Campos agora emitem o mesmo diagnóstico detalhado das unidades: identidade, carta, nível, célula, textura, source rect, tamanho, pivot, material, componentes e filhos.
- `SpriteFrameValidationTest` passou no runtime (12 visuais, 48 frames, 8 Campos), no RGBA (56/56 com padding seguro) e nos assets (24 flipbooks, 48 PaperSprites, 2 texturas, materiais/geometria/pivot/duração normalizados).
- `SpriteArtifactStressTest` passou com 7 Soldados + 4 Guerreiros + 2 Campos de cada lado, 26 atores, 344 emissões, 2,4 segundos, movimento, ataques, projéteis, buff, debuff, facing, scouting, pool fixo 64 e zero resíduo.
- Regressões finais aprovadas: `SpriteFacingTest`, `WalkAnimationTest`, `AttackVisualTest`, `FieldVfxTest` e `EntityInspectionTest`. O último confirma `ClickOutsideClose=true`; o primeiro confirma `CombatEndResetsPlayerRight=true`.
- Decisão técnica documentada: sombra e arma pertencem ao mesmo bitmap achatado do corpo. O debug registra `Independent=false EmbeddedInBody=true`; separá-las visualmente exigiria novos assets em camadas e não é necessário para corrigir o vazamento entre frames.

## 2026-08-01 — clique fora da inspeção e Conselho de Guerra integrado

- Revalidado com renderização real o painel de informações de unidade/Campo. Clicar em uma célula vazia limpa a seleção e fecha o painel sem consumir o clique; `EntityInspectionTest` passou com `ClickOutsideClose=true`.
- O Conselho de Guerra foi ligado ao fluxo após as rodadas configuradas. A fase reconhece jogadores eliminados, oferece três opções únicas ao jogador vivo e nunca bloqueia a partida: no fim do tempo escolhe automaticamente uma opção válida.
- Os sete bots escolhem Diretivas a partir da composição, economia e alvos do próprio campo. Estado e tiers das Diretivas persistem nos snapshots de todos os oito tabuleiros.
- Uma Diretiva já possuída e ainda abaixo do tier máximo reaparece nas opções seguintes, permitindo evolução consistente até Tier 3. Escolhas que exigem Guerreiro não são consumidas quando o alvo é inválido.
- `WarCouncilTest` aprovado: três opções, Facção + genérica, Tier 3, validação de alvo, escolha de bot, persistência e calendário 3/7/11 sem conflito com Mercado 5/9/13.
- `SupportDirectiveMigrationTest` aprovado: seis definições antigas preservadas como `FutureContent`, seis migrações para Diretivas, zero Suporte no pool ativo e sanitização sem conceder Ouro.
- Build `MeuProjetoEditor Win64 Development` aprovada. O Editor normal permaneceu fechado durante compilação e testes.
- Regressão `MatchLoopTest` aprovada: os oito jogadores concluíram escolhas do Conselho na rodada 3 e a partida completou, reiniciou e resolveu cinco rodadas sem congelamento.

### Decisão temporária para revisão

- `Riquezas do Nilo` concede provisoriamente 2 de Ouro no momento da escolha; os valores definitivos serão lidos por tier do catálogo na etapa de balanceamento.
- O Mercado de Guerra já possui calendário reconhecido, mas por enquanto apenas deixa o loop continuar. A fase coletiva e suas ofertas serão implementadas na etapa própria.

## 2026-08-01 — evolução ramificada dos dez Guerreiros atuais

- O catálogo passou a carregar duas especializações, tags de sinergia, modificadores próprios, parâmetros comportamentais e Capstone de cada Guerreiro.
- Os cinco Guerreiros atuais de cada Facção receberam dois ramos originais conforme o GDD, totalizando vinte especializações funcionais nesta fase.
- NV2 + NV2 gera NV3 pendente. NV3/NV4 somente fundem com especialização escolhida e IDs iguais; ramos diferentes são recusados antes de qualquer mutação.
- A escolha persiste em carta, Actor, registro implantado e snapshot. Reposição, ataque, scouting, Campeão e buffs permanentes preservam o mesmo `InstanceId` e ramo.
- NV5 ativa modificadores adicionais de Capstone. O painel de inspeção mostra especialização pendente, nome escolhido e `CAPSTONE ATIVA`.
- Bots escolhem um ramo no NV3 por meio do `UNSBotStrategyDirector` e salvam a decisão no próprio tabuleiro persistente.
- Build `MeuProjetoEditor Win64 Development` aprovada.
- Testes aprovados: `DataLoadTest`, `BranchEvolutionTest`, `BranchMergeRulesTest`, `EvolutionTest=Rules`, `EvolutionTest=Hand`, `EvolutionTest=Field`, `MergeTransactionTest` e `PermanentBuffTest`.
- Documentação criada: `Docs/Evolucoes_Ramificadas.md`.

## 2026-08-01 — elenco ampliado para vinte Guerreiros

- Terras do Faraó recebeu Guerreira de Sekhmet, Lança de Anúbis, Escriba de Thoth, Escaravelho de Khepri e Campeão de Sobek.
- Era do Vapor recebeu Sabotador de Fuligem, Autômato de Latão, Engenheira Tesla, Artilheiro de Trilhos e Médica de Campo a Vapor.
- Cada Facção agora possui exatamente dez Guerreiros ativos com distribuição 2 Comuns, 3 Incomuns, 3 Raros e 2 Épicos.
- Os JSONs e decks contêm 34 cartas totais: vinte Guerreiros, seis Suportes preservados fora do pool e oito Campos.
- Os dez novos possuem atributos, custo, peso, função, habilidade-base, tags, duas especializações e Capstone. Todos entram no pool infinito, podem ser comprados, implantados e participar do combate.
- Implementadas identidades-base: aceleração de Sekhmet, execução de Anúbis, atraso de Thoth, renascimento de Khepri, roubo de Vida de Sobek, abertura explosiva do Sabotador, empurrão do Autômato, corrente Tesla e cura da Médica.
- `WarriorRosterValidationTest` aprovado: 20/20, dez novos jogáveis, IDs únicos, duas especializações, Capstones, atributos e raridades.
- Regressões aprovadas: `DataLoadTest`, `BranchEvolutionTest` e `BranchMergeRulesTest`.
- Build `MeuProjetoEditor Win64 Development` aprovada.
- Documentos criados: `Docs/Guerreiros_Terras_do_Farao.md` e `Docs/Guerreiros_Era_do_Vapor.md`.

### Limitação conhecida desta fase

- Os dez novos ainda usam fallback visual. Sprites isolados, Idle/Walk, retratos e perfis próprios de VFX serão produzidos e validados na fase visual; por isso nenhuma captura foi apresentada como se a arte já estivesse pronta.
- 2026-08-01 — Foco de Recrutamento integrado ao pool infinito: somente Guerreiro descoberto pode ser marcado; há um foco por vez; peso configurável de 1,40x; uma troca gratuita por rodada; trocas adicionais custam 1 Ouro; após seis recrutamentos sem duplicata possuída, a próxima compra de Guerreiro é protegida. O estado entra no snapshot estratégico local, e bots focam Campeão/unidade mais próxima de evolução. Como o protótipo ainda usa preenchimento automático da mão, cada carta sorteada é tratada temporariamente como uma compra para a proteção. `RecruitmentFocusTest` aprovado no Unreal (`RECRUITMENTFOCUSTEST_SUCCESS`). A UI do ícone/tooltip será ligada na fase de interface.
- 2026-08-01 — Mercado de Guerra funcional criado em `UNSWarMarketComponent`: agenda 5/9/13, oito ofertas compartilhadas orientadas por dados, ordem por menor Vida, desempate determinístico provisório, consumo exclusivo, bots, atraso visual e autopick de timeout. Recompensas de carta são resolvidas para a facção do jogador; mão cheia usa fila sem quebrar o limite 5. Ouro, Vale de Base e Selo do Conselho possuem aplicação real. `WarMarketTest` aprovado (`WARMARKETTEST_SUCCESS`) e regressão do loop aprovada (`MATCH_FULL_LOOP_VALIDATION_SUCCESS`). UI visual do Mercado ainda será criada na fase de interface.
- 2026-08-01 — Diretivas do Conselho conectadas ao combate real: Vento, Embalsamamento, Riquezas (+4/+5/+6 e renda), Sobrecarga com desgaste não letal, Engrenagens, Apito uma vez por rodada, Pelotão, Cerco, Fortificações, Cofres e Caçadores. Venda limpa vínculo de alvo e usa 55/60/65%; bots também recebem renda e Ouro imediato. `WarCouncilTest` agora valida efeitos e passou com `Effects=true`; `MatchLoopTest` permaneceu aprovado. Olho do Estrategista ainda depende da UI de scouting.
- 2026-08-01 — Primeira UI funcional dos eventos estratégicos criada na camada UMG: Conselho com três escolhas, Tier, origem, alvo e cronômetro; Mercado com oito ofertas, turno, bloqueio fora da vez, consumidas e cronômetro. Capturas reais geradas em `Saved/Screenshots/WarCouncilUI.png` e `WarMarketUI.png` e enviadas no chat. Foco de Recrutamento agora pode ser definido com botão direito numa carta de Guerreiro durante a Preparação e aparece no cabeçalho como `[FOCO] nome +40%`. `StrategicUITest` passou nos dois modos; `RecruitmentFocusTest` e `EntityInspectionTest` renderizado também passaram, incluindo `ClickOutsideClose=true`.
- 2026-08-01 — Evolução ramificada ganhou UI interativa no NV3: dois caminhos, comparação de atributos, descrição do Capstone NV5 e opção `Decidir depois`, que minimiza o painel sem bloquear a Preparação. Captura real enviada no chat e teste `StrategicUITest=Specialization` aprovado.
- 2026-08-01 — Diretivas do Conselho que exigem Guerreiro deixaram de escolher silenciosamente a primeira unidade. Depois da diretiva, uma segunda tela lista os Guerreiros persistentes com nível e estado de Campeão; a escolha só é confirmada ao selecionar um alvo e pode ser cancelada. Build aprovada e regressões `BranchEvolutionTest` e `WarCouncilTest` aprovadas.
- 2026-08-01 — Resumo de combate funcional criado em componente separado: dano efetivamente aplicado após defesa/escudo, dano recebido, cura, eliminações, Campos, Campeão, especialização, Diretivas e sinergias. A fase Resultado mostra visão curta e `Abrir detalhes`; captura real `CombatSummaryUI.png` enviada no chat. `CombatSummaryTest` aprovado com todos os sinais e fechamento do painel.
- 2026-08-01 — Telemetria exclusivamente local criada em `UNSLocalTelemetrySubsystem`, salvando JSON em `Saved/Telemetry`. A configuração `bEnabled` permite desativar totalmente a gravação. Não há rede nem dados pessoais. `LocalTelemetryTest` aprovado: arquivo criado, dados corretos, ausência de informação pessoal e desativação funcional. Detalhes em `Docs/Telemetria_e_Balanceamento.md`.

## 2026-08-01 — auditoria e integração visual dos dez novos Guerreiros

- A primeira proposta visual foi rejeitada antes da integração por destoar das proporções vigentes; somente seus arquivos novos de rascunho foram removidos. Nenhum asset anterior foi apagado.
- A versão V2 foi criada usando os atlas existentes como referência direta. Foram mantidos contorno preto, cel shading, proporção humanoide lateral, baixa complexidade de animação e paletas próprias das duas Facções.
- Integrados cinco visuais novos para Terras do Faraó e cinco para Era do Vapor, cada um com retrato, dois frames Idle, dois Walk e perfil próprio de ataque/impacto.
- O pipeline agora gera 88 PaperSprites e 44 PaperFlipbooks para 22 identidades. Os atlas transparentes passaram pelo normalizador com 20 células por Facção, padding seguro e zero franja magenta.
- Build `MeuProjetoEditor Win64 Development` aprovada sem fechar o Editor normal do usuário.
- `NewWarriorVisualIntegrityTest` aprovado: `Models=10 Portraits=10 Animations=10 Flipbooks=10 Effects=10 Facing=true Fallback=true FixedPool=true`.
- Captura real renderizada e enviada no chat: `MeuProjeto/Saved/Screenshots/NewWarriorsUI.png`, mostrando os cinco novos Faraó e os cinco novos Vapor simultaneamente no tabuleiro.
- Decisão visual temporária: os novos Vapor possuem um pouco mais de detalhe interno para distinguir suas funções, mas permanecem dentro do mesmo limite de contorno, escala e animação dos existentes. Revisar apenas se a futura direção de arte decidir simplificar toda a Facção de forma global.

## 2026-08-01 — correção do clique na seleção de Facção

- Causa encontrada: a camada UMG da tela `ESCOLHA SUA FACÇÃO` estava visível para hit-test. Como os cards são desenhados e a confirmação real acontece pelo `PlayerController`, essa camada podia consumir o clique antes de `SelectDeck`.
- Ajuste feito em `UNSBoardHUDWidget`: `DeckSelectionLayer` e o `DeckBackdrop` agora são `HitTestInvisible`, mantendo a aparência igual e deixando o clique chegar ao fluxo de seleção.
- Build `MeuProjetoEditor Win64 Development` aprovada.
- Validação em execução separada da Unreal confirmou `FACTION_SELECTION_CONFIRMED` e entrada em `MATCH_PHASE: Round=1 Phase=Preparation`.
## 2026-08-08 — paridade dos bots, impactos, UI e áudio inicial

- Os sete bots passaram a preparar tabuleiros persistentes com as mesmas regras econômicas e de cartas do jogador: Ouro/renda, mão de cinco, pool e raridade por Base, limites de implantação, fusões, descarte, venda e evolução NV1–NV5 por dois cliques. A IA escolhe a estratégia, mas não recebe recursos ou contadores artificiais.
- O combate contra o jogador usa as entidades salvas no tabuleiro adversário. Combates bot-versus-bot continuam uma resolução abreviada derivada dessas mesmas entidades persistentes; uma simulação headless integral fica registrada como melhoria futura, não como comportamento escondido.
- Morteiro a Vapor e Canhão Ferroviário agora enfileiram impactos. O dano só é aplicado quando o projétil/feixe chega visualmente ao alvo. O teste novo `-FieldImpactTimingTest` cobre disparo sem dano, chegada do feixe e explosão tardia.
- A inspeção de unidade/Campo foi reestruturada como ficha compacta e legível: retrato, raridade, nível, Vida/Escudo, atributos, histórico de combate, efeitos, sinergias, venda e papel do Campo. Painéis de Base, Campeão, Sinergia e mão também receberam hierarquia visual responsiva.
- Iniciada a camada sonora em `Audio/NSPrototypeAudioSubsystem`: sinais PCM curtos para golpe, projétil, impacto, crítico, cura, escudo, morte, seleção, evolução e sinergia. Ela tem limitação de repetição, não baixa assets e toca o impacto junto do VFX ativo. O teste novo é `-AudioLayerTest`.
- Compilação C++ `MeuProjetoEditor Win64 Development` por Live Coding concluída com sucesso em 20,43 s, sem fechar o Unreal Editor em uso. A aplicação e a validação em runtime ainda dependem da recarga Live Coding do Editor aberto; a IA mantém o processo do usuário intacto e continuará a validação nesta sessão.

## 2026-08-09 — Marco 2: Mercado de Guerra removido do produto ativo

- A auditoria inicial confirmou que o Mercado ainda estava ativo: agenda 5/9/13, oito ofertas, botões, bots, recompensas de carta/Ouro/Vale e telemetria. Esse estado foi registrado antes da alteração em `Docs/Checkpoints/2026-08-09_Marco1_Baseline.md`.
- Removidas todas as integrações ativas do `GameMode`, HUD, fluxo de fases, timers, escolha do jogador, decisão dos bots, telemetria e recompensas pendentes. Resultado volta diretamente para Preparação até a reativação do Conselho de Guerra no próximo marco.
- `PendingMarketRewards` e `GrantWarMarketCard` foram removidos do estado novo do jogador e dos bots. As chaves `war_market_*` também foram removidas do JSON e do parser de balanceamento.
- Para compatibilidade, os enums/tipos e `UNSWarMarketComponent` permanecem marcados como legado; o componente limpa o próprio estado e retorna `false` ao receber uma tentativa de início. O alias `-WarMarketTest` continua existente, mas agora valida a remoção.
- Documentação atualizada: `Docs/Mercado_de_Guerra.md` virou registro legado, e as notas de pool, economia, telemetria, Facções e Conselho não apresentam mais o Mercado como regra vigente.
- Build não-Unity/sem PCH aprovado: `MeuProjetoEditor Win64 Development -NoUnity -NoPCH`.
- Testes em runtime aprovados: `-WarMarketTest`, `-WarMarketRemovalTest` (`ScheduleDetached=true`, `DurationDisabled=true`, `ActivePhaseSafe=true`, `LegacyComponentInert=true`), `-ArchitectureSeparationTest`, `-DataLoadTest` e `-MatchLoopTest`.

### Decisão temporária para revisão

- O Conselho de Guerra continua desligado somente durante a transição entre marcos. O próximo marco o reconecta em vez de restaurar qualquer oferta de Mercado.

## 2026-08-09 — Marco 3: Conselho de Guerra reconectado e validado

- O Conselho voltou ao loop ativo como pausa estratégica após as rodadas **3, 6, 9 e 12**: `Resultado → Conselho → Preparação`. O Mercado de Guerra permanece desligado; as anotações históricas anteriores que o citam como ativo não descrevem mais o produto atual.
- Cada participante vivo recebe três Diretivas distintas e válidas, com Tier I–III. A escolha é permanente para a partida, descarta as duas alternativas e impede resolução duplicada na mesma rodada.
- Diretivas que exigem Guerreiro usam `InstanceId` persistente. A UI abre primeiro as opções e depois uma lista de alvos; venda ou remoção limpa o vínculo sem deixar bônus órfão.
- Os sete bots passam pelo mesmo Conselho, escolhem Diretiva de acordo com o próprio tabuleiro e priorizam Campeão, nível e `InstanceId` para alvos. Os oito estados estratégicos persistem entre arenas e entram na estimativa bot versus bot.
- O catálogo foi consolidado em 28 Diretivas: 12 genéricas, 4 Faraó, 4 Vapor, 4 Távola Redonda e 4 Poderosa Família. Távola e Família ainda são dados de expansão; não foram anunciadas como facções jogáveis neste marco.
- Suportes continuam fora do pool ativo. Seis IDs legados permanecem como `FutureContent` e são a origem de seis Diretivas migradas.
- Build `MeuProjetoEditor Win64 Development -NoUnity -NoPCH` aprovado. Testes aprovados: `-WarCouncilDataTest`, `-WarCouncilFlowTest`, `-SupportDirectiveMigrationTest`, `-WarMarketRemovalTest`, `-ArchitectureSeparationTest`, `-DataLoadTest`, `-BotParityTest` e `-MatchLoopTest`.
- A tela foi renderizada em execução separada e enviada no chat. Evidência: `MeuProjeto/Saved/Screenshots/WarCouncilUI.png`; logs e checkpoint em `Docs/Checkpoints/2026-08-09_Marco3_Conselho_de_Guerra.md`.

### Próxima decisão de produto

- Marco 4 é Távola Redonda: torná-la uma terceira facção jogável com Base, pool próprio, dez Guerreiros, quatro Campos e identidade visual 2D consistente. Antes de iniciar, validar com o usuário a fantasia principal da facção para não criar elenco superficial.

## 2026-08-09 — Marco 4: Távola Redonda e contrato de arte permanente

- A Távola Redonda foi integrada como terceira Facção jogável: Base **Castelo de Camelot**, dez Guerreiros, quatro Campos, pool infinito próprio e identidade visual azul/prata/dourado em arena horizontal 2D.
- As quatorze cartas ativas são orientadas por dados: dez Guerreiros com duas especializações descritas e quatro Campos. A Facção não recebe Suportes artificiais; os testes de evolução reconhecem corretamente esse pool sem Suporte.
- Os comportamentos de combate, Campos, sinergias e VFX da Távola foram conectados ao mesmo loop de preparação, compra, arrasto, fusão, combate e bots das demais Facções.
- A arte usa arena, atlas de unidades e atlas de Campos `StyleLocked`. Foram mantidos contorno escuro, cor chapada, silhuetas simples e animação econômica; carta, retrato, ator e efeito resolvem o mesmo `VisualId`.
- Criado o contrato obrigatório `Docs/Direcao_de_Arte_2D.md` e o validador não destrutivo `MeuProjeto/Scripts/validate_art_style_contract.py`. Toda arte nova deve ter versão `StyleLocked`, passar a checagem técnica e revisão humana contra pelo menos duas referências aprovadas no tamanho da carta e da célula do tabuleiro. A checagem automática não substitui essa comparação de traço.
- Pipeline Paper2D generalizado para 33 identidades: 132 sprites e 66 flipbooks, incluindo os 11 slots da Távola. O atlas de origem continua como fallback seguro de runtime quando a textura importada não disponibiliza resolução íntegra em execução isolada.
- Build `MeuProjetoEditor Win64 Development -NoUnity -NoPCH` aprovada sem fechar o Editor do usuário. Testes em runtime isolado aprovados: `RoundTableDataTest`, evolução, fusão, Campo, integridade visual, validação de atlas/Paper2D e captura geral do tabuleiro.
- Evidências: `ROUND_TABLE_DATA_TEST_SUCCESS`, `CARD_EVOLUTION_LIMITS_SUCCESS`, `MERGE_TRANSACTION_TEST_SUCCESS`, `FIELD_VISUAL_TEST_SUCCESS`, `NEWWARRIORVISUALINTEGRITYTEST_SUCCESS`, `SPRITEFRAMEVALIDATIONTEST_SUCCESS` e `ART_STYLE_CONTRACT_SUCCESS`.
- Capturas reais enviadas no chat: `MeuProjeto/Saved/Screenshots/Board2D.png` e `MeuProjeto/Saved/Screenshots/FieldVisual.png`. Checkpoint técnico: `Docs/Checkpoints/2026-08-09_Marco4_Tavola_Redonda.md`.

## 2026-08-09 — Marco 5: Poderosa Família e quatro pools completos

- A Poderosa Família foi integrada como quarta Facção jogável com Base **Mansão da Família**, dez Guerreiros, quatro Campos, pool infinito e identidade vinho/carvão/verde/dourado.
- Don, Caporegime, Consigliere, Pistoleiro, Guarda-Costas, Escopeteiro, Infiltrador, Demolidor, Médico Clandestino e Contrabandista receberam comportamento próprio. Barricada, Bar Clandestino, Posto de Vigia e Depósito de Explosivos também participam do combate real.
- O dano do Depósito é resolvido pela fila de impacto somente depois da detonação visual. Marcação de alvo aparece como efeito temporário inspecionável.
- Foram adicionadas seis sinergias opcionais, com bônus entre 5% e 12%, sem composição obrigatória.
- Os cinco Guerreiros extras de Terras do Faraó e os cinco extras da Era do Vapor foram ativados. Os quatro manifests agora seguem exatamente 10 Guerreiros + 4 Campos; os seis Suportes legados continuam `FutureContent` e fora do pool.
- Contrato global confirmado: 4 Facções, 40 Guerreiros ativos, 16 Campos ativos, 80 caminhos de especialização descritos e 0 Suportes ativos.
- A arte da Família usa quatro assets `StyleLocked`. O primeiro enquadramento da arena 2:1 foi preservado como V1 de referência; a V2 foi normalizada para 1672x941 e aprovada. Não foi integrada arte reprovada ou de estilo incompatível.
- Build `MeuProjetoEditor Win64 Development -NoUnity -NoPCH` aprovado. Testes runtime isolados aprovados: `DataLoadTest`, `FourFactionDataTest`, `BoardVisualTest` e `UnitCombatTest`; contrato de arte aprovado com `ART_STYLE_CONTRACT_SUCCESS assets=4`.
- Pipeline Paper2D materializado e validado em instância isolada: 8 atlas, 44 identidades, 176 sprites e 88 flipbooks; `SPRITEFRAMEVALIDATIONTEST_SUCCESS`.
- Captura real enviada no chat: `MeuProjeto/Saved/Screenshots/Board2D.png`. Checkpoint: `Docs/Checkpoints/2026-08-09_Marco5_Poderosa_Familia.md`.

### Próximo marco

- Transformar as 80 especializações descritas em escolhas de gameplay integralmente funcionais, com efeitos e Capstones NV5 testados para as quatro Facções.
# 2026-08-09 — Início da productization

## Productization A/B — sprites concluídos

- Gerei oito folhas `Before` e oito `After`, cobrindo 44 unidades, 176 frames e 16 Campos, além de manifestos SHA-256.
- O novo teste Unreal reproduziu dois bloqueios: escudo ausente do soldado Vapor (`0,693`) e fragmento do Estandarte (`0,013`, 654 px).
- Criei `Units_Steam_Animation_StyleLocked_V4.png` e `Fields_RoundTable_StyleLocked_V4.png`; nenhuma fonte aprovada foi sobrescrita.
- Reimportei 8 atlases/176 sprites/88 flipbooks por instância Slate isolada e validei os assets.
- Passaram os quatro testes novos de sprite e as regressões de dados, frames, integridade, estresse e VFX.
- As partículas separadas da Pedra de Excalibur foram mantidas de propósito e continuam como achados não bloqueantes.
- Evidências: `MeuProjeto/Saved/SpriteAudit/Before`, `After` e `Saved/Logs/ProductizationAfterSprites`.

- Registrei o estado limpo no commit `be396767c77e5431654a31ca05693c13deeecab4`.
- Compilei `MeuProjetoEditor` com `-NoUnity -NoPCH`; resultado `Succeeded`.
- Rodei a linha de base de dados, quatro facções, sprites, estresse visual e VFX de Campos; todos os testes existentes passaram.
- Reproduzi uma lacuna real: o atlas da Távola possui um fragmento isolado entre dois Campos, mas os testes atuais não o detectam. O teste legado de integridade também cobre somente 12 das 44 unidades.
- Criei `Docs/Checkpoints/Antes_Productization.md` com sistemas reais, incompletos e divergências entre documentação e código.
- Próximo passo em andamento: gerar as folhas comparativas `Before` e implementar a validação semântica sem modificar a arte atual.

## 2026-08-09 — Pacote portátil Beta 1

- Criada a pasta `D:\NexStudio\instalador\DimensionalCollision_Beta1` com a compilação Windows 64-bit Shipping de **DIMENSIONAL COLLISION**.
- Identidade pública confirmada como **NexPoint**. O caminho físico histórico `D:\NexStudio` foi preservado apenas como diretório local.
- O pacote inclui conteúdo cozido/compactado, executável, pré-requisitos do Visual C++, `INICIAR_JOGO.bat`, versão, instruções e captura de validação.
- BuildCookRun concluído com `BUILD SUCCESSFUL` e `ExitCode=0`. O primeiro uso do Unreal Build Accelerator travou; o empacotamento foi repetido com `-NoUBA` e terminou normalmente.
- Smoke test executado diretamente pelo binário Shipping fora do projeto com `-MainMenuFlowTest`; resultado `ExitCode=0` e captura `Validacao_MainMenu_Beta1.png`.
- Criado `D:\NexStudio\instalador\DimensionalCollision_Beta1_Windows.zip` para distribuição. SHA-256: `56054E780C0AC40B4BCE9EBB910B3365EC520F93F8C40D135DF49D4ABED3FDB4`.

## 2026-08-10 — Fundação Combat Rework V2

- Criada uma arquitetura modular e orientada por dados sem migrar ou redesenhar os 40 Guerreiros atuais. Todos permanecem em `LegacyV1`; somente fixtures internas usam `ModularV2`.
- Contrato V2 fechado em três raridades oficiais (Comum branca, Incomum verde, Rara amarela), custos 2–3/4–5/6–8 e probabilidades da Base NV1–5. Épica continua existindo apenas para compatibilidade V1.
- O recrutamento V2 sorteia raridade antes de tipo, Foco e proteção de duplicata. Jogador e bots usam a mesma ordem. O algoritmo V1 é mantido quando o manifesto não contém carta V2.
- Criados exatamente nove atributos, cinco papéis com secundário opcional e uma única ação por Guerreiro. Curadores/buffers executam sua ação em vez de receber um ataque artificial.
- Criado `UNSStatusEffectComponent` e catálogo separado com exatamente 13 efeitos oficiais. Push/Pull são deslocamentos, não ActiveStatus.
- UI V2 mostra papel, ação, nove atributos, Defesa percentual, Velocidade de Ação, status públicos e cores oficiais. A Base mostra chances atuais e do próximo nível.
- Bots contabilizam papel principal com peso 1,0 e secundário com 0,5, procuram linha de frente/dano e limitam Suportes puros a dois.
- Snapshots novos registram `CombatDesignVersion`; snapshots antigos assumem `LegacyV1` por padrão.
- Build final `MeuProjetoEditor Win64 Development -NoUnity -NoPCH -NoUBA` aprovado.
- Passaram os 19 testes V2 individuais, incluindo fixtures runtime para status, escudo, Veneno, Cego, Provocado, Sangramento e captura de UI. Evidência visual: `MeuProjeto/Saved/Screenshots/CombatV2UI.png`.
- Regressões aprovadas: `DataLoadTest`, `FourFactionDataTest`, `ArchitectureSeparationTest`, `WarMarketRemovalTest` e loop completo (`MATCH_FULL_LOOP_VALIDATION_SUCCESS`).

### Decisão pendente para o designer

- Nenhum Guerreiro real foi migrado de propósito. O próximo passo é receber os novos dados de Terras do Faraó e migrar cada identidade individualmente, sem inventar habilidades ou mudar a direção de arte.

## 2026-08-12 — Elenco Combat V2: proteção de estilo durante a expansão

- O catálogo agora cobre 60 Guerreiros ativos (15 por facção) com VisualId único e consistente entre carta, arrasto, tabuleiro, inspeção e VFX.
- A validação runtime `NEWWARRIORVISUALINTEGRITYTEST_SUCCESS` confirmou 60/60 retratos, animações, correspondência carta-tabuleiro e efeitos, sem fallback magenta nem troca de facção.
- Para não inserir arte incompatível ou sprites invisíveis, as identidades que ainda aguardam sua silhueta final usam provisoriamente uma pose aprovada **da própria facção**. Isto é cobertura de playtest, não arte final individual.
- Criado `Docs/Plano_Producao_Visual_Elenco_V2.md`: define duas folhas StyleLocked por facção, células 320x320, alpha real, revisão humana e remoção gradual de cada alias apenas após teste no jogo.
- Uma tentativa de atlas para Faraó foi rejeitada e removida por não possuir alpha RGBA real e não cumprir a grade de produção. Nenhum asset reprovado entrou no catálogo.

## 2026-08-13 — Referência visual do elenco Faraó

- Gerada uma folha de conceito com as 15 silhuetas Faraó em linguagem 2D cartoon coerente: contorno escuro, cor chapada, leitura em escala pequena e sem acabamento realista.
- O fundo cromático foi removido pelo pipeline padrão; a saída `Content/Art/References/Pharaoh/Pharaoh_Roster_Concept_StyleLocked_V1.png` é RGBA e teve canto transparente validado (`alpha 0..255`).
- A folha permanece como referência de produção, não como atlas de runtime: ainda não possui quatro poses por personagem nem grade 320x320. Ela só orienta futuras folhas StyleLocked e não substitui os sprites atuais sem validação completa.
- Captura isolada do tabuleiro Faraó passou: `BOARD_2D_VISUAL_TEST_SUCCESS`. Revalidação dinâmica também passou: `NEWWARRIORVISUALINTEGRITYTEST_SUCCESS` com 60/60 modelos, retratos, animações, card/tabuleiro e efeitos.

## 2026-08-13 — Referência visual da Era do Vapor

- Gerada e revisada a folha `Content/Art/References/Steam/Steam_Roster_Concept_StyleLocked_V1.png` para os 15 Guerreiros Vapor; a paleta mantém carvão/cobre/latão com acentos teal e o mesmo contorno cartoon do jogo.
- Remoção de fundo cromático aprovada: RGBA, canto transparente e alpha 0..255. A referência não foi ligada ao runtime porque ainda precisa ser convertida em folhas 320x320 com Idle/Walk por unidade.

## 2026-08-13 — Referências visuais completas das quatro facções V2

- Foram produzidas e verificadas quatro folhas de conceito com 15 silhuetas cada: Faraó, Vapor, Távola Redonda e Poderosa Família.
- Todas usam fundo cromático removido com alpha RGBA real; nenhuma é usada como atlas de runtime antes de ter quatro poses por Guerreiro, células 320x320, padding e validação Paper2D.
- A comparação foi feita em conjunto: mesmo peso de contorno, proporções cartoon, sombra cel-shaded curta e leitura em tamanho pequeno. Somente paleta, arma e silhueta variam por facção.
- O material está em `Content/Art/References/<Faccao>/*_Roster_Concept_StyleLocked_V1.png` e é a fonte obrigatória para reconstruir os sprites finais sem deixar personagens parecerem de jogos diferentes.

## 2026-08-13 — Validação real da fundação Combat V2

- O pedido de Combat V2 foi reavaliado contra o projeto local. A arquitetura já está implementada como fundação incremental: os 40 Guerreiros existentes continuam `LegacyV1`, e somente fixtures internas usam `ModularV2`. Nenhum Guerreiro existente foi redesenhado, recebeu habilidade inventada ou foi migrado sem um design do responsável.
- Compilei `MeuProjetoEditor Win64 Development` com `-NoUBA -NoUnity -NoPCH -WaitMutex`: **Result: Succeeded**, exit code 0.
- Foram executados os 19 testes individuais V2 por `UnrealEditor-Cmd`, todos com exit code 0: raridade, Base, RNG, foco, nove atributos, papéis, regra de ação única, 13 status, sangramento, veneno, cego, provocado, escudo, crítico, roubo de vida, deslocamento, targeting e UI.
- Evidências principais: `RARITYV2TEST_SUCCESS`, `BASERARITYPROGRESSIONTEST_SUCCESS`, `WARRIORSTATSV2TEST_SUCCESS`, `STATUSPOSITIVETEST_SUCCESS`, `STATUSNEGATIVETEST_SUCCESS`, `COMBATACTIONTARGETINGTEST_SUCCESS` e `COMBATV2UITEST_SUCCESS`.
- A captura real da fixture de UI está em `MeuProjeto/Saved/Screenshots/CombatV2UI.png`. Ela mostra a borda rara amarela, a ficha com os nove atributos e a seção de ação única. A fixture não entra no deck nem no pool do jogador.
- A integração de sprites em grade que havia sido apenas iniciada nesta sessão foi retirada antes de compilar: o pedido atual determina que o visual dos Guerreiros reais aguarde os designs fornecidos. O contrato `StyleLocked` e as referências aprovadas permanecem somente como guia de produção futura.

## 2026-08-13 — Auditoria de roster e cobertura visual dos 60 Guerreiros

- O teste de dados atual confirmou `Cards=76`, `Factions=4`, `ActiveWarriors=60`, `ActiveFields=16`, pool infinito, três raridades e nenhum `CardId` duplicado (`DATA_LOAD_TEST_SUCCESS`).
- `WARRIORROSTERVALIDATIONTEST_SUCCESS` confirmou 15 Guerreiros por Facção e 12 papéis primários de cada tipo: Tank/Duelista/Assassino/Suporte/Atirador = `12/12/12/12/12`; cada facção possui 3 Comuns, 3 Incomuns e 3 Raras por papel.
- `NEWWARRIORVISUALINTEGRITYTEST_SUCCESS` voltou a confirmar 60/60 modelos, retratos, animações, correspondência carta-tabuleiro, 240 células legíveis, 60 efeitos e fallback controlado. O contrato de estilo técnico também passou para as quatro folhas de referência (`ART_STYLE_CONTRACT_SUCCESS assets=4`).
- O resultado não declara arte final: os VisualIds existem e são coerentes para o jogo funcionar hoje; a substituição por sprites individuais só ocorrerá com as folhas `StyleLocked` de quatro poses por Guerreiro, seguidas de revisão humana em escala de carta e tabuleiro.
- ## 2026-08-13 — Reconstrução: remoção inicial de Campos e Campeão

- O catálogo, os manifests dos quatro decks e o sorteio de mão agora aceitam somente os 60 Guerreiros ativos: 15 por facção. O teste de carregamento confirmou `ActiveWarriors=60` e `ActiveFields=0`.
- O sistema de Campeão foi removido do estado do jogador, persistência, combate, Conselho, bot, resumo, telemetria, arrasto e HUD. Não há mais moeda, estrela, slot ou bônus de Campeão.
- Nomes de personagens como `pharaoh_sobek_champion` foram preservados: são identidades de Guerreiros do elenco, não o sistema mecânico extinto.
- `MeuProjetoEditor Win64 Development` compilou com sucesso depois do corte. A remoção física dos Actors, JSONs e UI de Campo continua como a próxima etapa; eles já não são obtidos nem usados pelo jogador.

## 2026-08-13 — Reconstrução: banco de Campos eliminado

- As 16 definições `type: Field` foram removidas fisicamente dos quatro bancos de cartas. Cada facção contém agora somente 15 Guerreiros (`60` no total); a leitura JSON foi validada para os quatro arquivos.
- Os pesos, multiplicadores e curvas de nível de Campo também saíram de `gameplay_balance.json`. A validação em execução confirmou `DATA_LOAD_TEST_SUCCESS: Cards=60 ... ActiveWarriors=60 ActiveFields=0`.
- A compilação do editor passou antes desta alteração de dados; o próximo ciclo recompilará o parser e continuará a remoção das APIs, UI, testes, atores e assets de Campo. Os assets binários antigos foram identificados com precisão, mas a remoção física pelo terminal foi bloqueada pela proteção do ambiente; eles permanecem marcados para exclusão controlada na limpeza final.
- O ciclo seguinte compilou com sucesso e a execução confirmou `VISUAL_CATALOG_READY: PrimaryArt=true Units=87`, sem carga nem registro de atlas de Campo. O teste de dados continuou verde com `Cards=60` e `ActiveFields=0`.
- As rotas de exploração/ataque agora instanciam somente unidades persistentes, sem parâmetro ou lógica de inclusão de Campo. O resumo estratégico e o teste visual de Campo que ainda fabricavam um Actor de Campo foram removidos; a seleção de Campo também saiu do componente de interação.
- A apresentação herdada foi corrigida para `Sinergias da Equipe` e contagem exclusiva de Guerreiros. Compilei após a refatoração e a captura `BOARD_2D_VISUAL_TEST_SUCCESS` confirmou Preparação, mão, soldados e Guerreiros ainda renderizando normalmente.
- A auditoria de Campeão encontrou somente a identidade narrativa `Campeão do Deserto` (um Guerreiro real) e um rótulo residual de teste de Conselho; o rótulo foi corrigido para `Warrior`. Não há sistema mecânico de Campeão ativo nessa busca.

## 2026-08-13 — Reconstrução: interação somente com Guerreiros

- Removi do controlador o arrastar, soltar, mover e fundir Campos. A mão agora encaminha somente Guerreiro ou Suporte, e o fluxo de Guerreiro preserva posicionamento, venda, fusão e custo de Ouro.
- As APIs de ação de Campo (`TryPlace`, `TryMergeInto`, `TryReposition` e `TrySell`) foram removidas do componente de cartas. Os testes transacionais foram reescritos para cobrir Guerreiro; os testes exclusivamente de Campo foram desligados para exclusão física no próximo corte.
- O HUD legado também deixou de desenhar painéis, rótulos e cores de Campo; o tabuleiro desenha apenas unidades.
- Verificação realizada sem fechar o Editor: `MeuProjetoEditor Win64 Development -NoUBA -NoUnity -NoPCH -WaitMutex` concluiu com **Result: Succeeded**. `DATA_LOAD_TEST_SUCCESS` confirmou `Cards=60`, `ActiveWarriors=60`, `ActiveFields=0`. A captura real `Saved/Screenshots/Board2D.png` passou em `BOARD_2D_VISUAL_TEST_SUCCESS` e mostra cinco Guerreiros na mão, sem Campo.

## 2026-08-13 — Reconstrução: sinergias sem Campo

- O cálculo ativo de sinergias foi refeito para considerar apenas proximidade e pares de Guerreiros. Combos que exigiam estrutura, magia de terreno ou Campo foram retirados do runtime.
- A sinergia Faraó agora usa os dois Guerreiros reais do elenco V2 (`Guerreiro Medjay` e `Arqueiro de Rá`), sem depender de IDs antigos. A validação real `SYNERGYPANELTEST_SUCCESS` confirmou status ativo, progresso `2/2`, contribuidores e painel renderizado.
- `MeuProjetoEditor Win64 Development -NoUBA -NoUnity -NoPCH -WaitMutex` continuou verde após a refatoração.
## 2026-08-13 — Reconstrução: combate exclusivamente entre unidades

- O coordenador de combate deixou de registrar, iniciar, encerrar, contar ou somar Vida de Campos. A presença de combate, o placar de sobreviventes e a condição de fim de rodada agora são calculados exclusivamente por Guerreiros e soldados vivos.
- Removi do Guerreiro o alvo de Campo, dano de Campo, busca de Campo e a redução defensiva concedida por estruturas. As diretivas estratégicas territoriais remanescentes passaram a ser neutras para saves legados, sem alterar atributos de uma unidade.
- Cenários automatizados exclusivos de Campo foram retirados da compilação; o teste visual de morte de soldado passou a usar dano de unidade/status, mantendo a cobertura visual válida.
- Compilei `MeuProjetoEditor Win64 Development` com sucesso. Em execução isolada, `COMBAT_ROLES_TEST_SUCCESS` confirmou alvo, movimento e dano somente entre unidades; `CARD_ACTION_TEST_SUCCESS` confirmou compra/uso de Guerreiro, consumo da mão e transação de Ouro.

## 2026-08-13 — Reconstrução: documentação sem sistema mecânico de Campeão

- A documentação de uso atual não descreve mais moeda, estrela, slot, marca, bônus, teste ou arrasto de Campeão. `README.md`, `Como_testar_o_prototipo.md`, `decks.md` e as páginas técnicas agora tratam somente da identidade persistente da unidade, evolução, buffs e sinergias.
- Os documentos obsoletos `Docs/Campeao_Venda_Sinergias.md` e `Docs/Interacao_Campeao_Campos.md` foram removidos. O link de sinergias do roteiro de teste agora aponta para `Docs/Inspecao_Sinergias.md`.
- As menções anteriores neste log e nos checkpoints datados de 09/08 são histórico de versões anteriores, não instruções vigentes. O checkpoint `Docs/Checkpoints/2026-08-13_Auditoria_Reconstrucao_Visual.md` permanece como registro explícito da remoção. Identidades narrativas como `pharaoh_desert_champion` e `Campeão de Sobek` foram preservadas por serem nomes de Guerreiros, não uma mecânica.

## 2026-08-13 — Reconstrução concluída: pool somente de Guerreiros

- A remoção de Campo foi concluída também na arquitetura: Actors, componentes visuais, APIs de interação, persistência, combate, VFX, áudio, testes e scripts de pipeline foram retirados. Os oito assets antigos em `Content/Art/Fields` foram removidos do projeto.
- Auditoria direta do código e dados ativos: nenhuma referência restante a `ANSBoardField`, `ENSCardType::Field`, `GetFieldVisual`, modificadores de Campo ou mecânica de Campeão. A exceção deliberada é `steam_field_medic`, que é somente o nome da Guerreiro **Médica de Campanha**.
- O Conselho de Guerra permanece funcional sem efeitos territoriais: catálogo corrigido para 28 diretivas (12 genéricas e 4 por facção), com agenda 3/6/9/12 e Mercado de Guerra desligado.
- Validações realizadas sem fechar o Editor do usuário: compilação integral `MeuProjetoEditor Win64 Development -NoUBA -NoUnity -NoPCH -WaitMutex` aprovada; `DataLoadTest`, `FourFactionDataTest`, `WarCouncilDataTest`, `WarMarketRemovalTest`, `NewWarriorVisualIntegrityTest`, `CombatV2UITest`, `CardActionTest`, `BotParityTest` e `UnitCombatTest` para as quatro facções aprovados.
- Corrigida a própria fixture de combate: líderes de suporte não eram uma prova válida de dano. Agora ela seleciona automaticamente uma Action ofensiva do pool da facção; Faraó, Vapor, Távola Redonda e Poderosa Família validaram alvo, movimento e dano.
- A captura atual `Saved/Screenshots/Board2D.png` foi gerada com a Poderosa Família e enviada no chat. Ela confirma arena, HUD, mão e soldados durante Preparação sem cartas/estruturas de Campo.
- Contrato de estilo mantido: carta e unidade usam a mesma região visual, não há fallback magenta e aliases temporários só reutilizam silhuetas aprovadas da própria facção. Há 37 silhuetas distintas para 60 Guerreiros; as 39 substituições restantes são uma dívida de produção de arte, não uma mistura de estilos. Novas artes só entram após validação `StyleLocked`.

## 2026-08-13 — Correção semântica: Poderosa Família é a Máfia dos Ratos

- A captura anterior revelou um erro real: a Poderosa Família carregava atlas de humanos, embora o GDD exija ratos antropomórficos. As afirmações anteriores de que essa facção estava visualmente aprovada ficam **revogadas**; os testes antigos não verificavam espécie nem identidade.
- Os dois atlas humanos V1 foram desconectados do catálogo runtime e a referência humana foi movida para `rejected_assets`. O jogo agora usa `Content/Art/Units/PowerfulFamily/Units_PowerfulFamily_Rats_Animation_StyleLocked_V2.png`.
- O novo atlas possui grade 4 x 16, resolução 1280 x 5120 e 64 quadros únicos: soldado-base + 15 Guerreiros, cada um com Idle A, Idle B, Walk A e Walk B. Carta, fantasma e tabuleiro resolvem a mesma linha pelo `VisualId`.
- A seleção de facção agora declara `MÁFIA DOS RATOS • HIERARQUIA • EMBOSCADA` e lê os papéis Combat V2, em vez de cair no texto genérico do papel legado.
- Pipeline aprovado: `PAPER2D_FLIPBOOK_GENERATION_SUCCESS` com 7 atlas, 49 identidades físicas, 196 sprites e 98 flipbooks; `SPRITEFRAMEVALIDATIONTEST_SUCCESS` confirmou UV, pivô inferior central, duração, material e normalização de textura.
- Gate específico aprovado: `POWERFUL_FAMILY_VISUAL_SEMANTICS_SUCCESS` confirmou 16/16 vínculos, 16/16 espécies `anthropomorphic_rat`, 16/16 texturas de origem e 16/16 silhuetas únicas, incluindo o soldado-base.
- Compilação integral `MeuProjetoEditor Win64 Development -NoUBA -NoUnity -NoPCH` aprovada. Também passaram `DATA_LOAD_TEST_SUCCESS`, `FOURFACTIONDATATEST_SUCCESS`, `CARD_ACTION_TEST_SUCCESS`, `UNIT_REPOSITION_TEST_SUCCESS`, `COMBAT_ROLES_TEST_SUCCESS`, `BOT_PARITY_TEST_SUCCESS` e `BOARD_2D_VISUAL_TEST_SUCCESS` com a Poderosa Família.
- A captura atual está em `MeuProjeto/Saved/Screenshots/Board2D.png` e foi enviada no chat. Ela mostra ratos na formação inicial e nas cinco cartas da mão.
- O gate global permanece propositalmente vermelho: `UniqueResolvedLooks=42/60`, `AliasDebt=18`. Os aliases restantes pertencem a Faraó, Vapor e Távola; a próxima produção visual deve corrigi-los por facção. VFX específicos também continuam como dívida separada. Isso não impede testar a correção dos ratos, mas impede chamar todo o elenco de arte final.
- A tela de seleção foi corrigida de uma faixa comprimida para uma grade 2 x 2. `DECK_SELECTION_SCREEN_VALIDATION_SUCCESS` confirmou quatro hitboxes (Faraó, Vapor, Távola e Família) e a captura `Saved/Screenshots/DeckSelection.png` não corta mais o quarto painel.
- Os 15 perfis de ação da Família agora registram o `action.vfx_id` declarado nas cartas; o gate específico passou com `NamedActionVfx=15/15`, sem depender do perfil genérico do soldado.
- A exclusão física dos dois PNGs humanos V1, de duas texturas UAsset e de três pastas Paper2D legadas foi tentada somente depois de validar os caminhos, mas a proteção do host bloqueou a operação. Eles permanecem como artefatos órfãos recuperáveis, sem referência no runtime. A folha conceitual humana também permanece deliberadamente como evidência em `rejected_assets`.

## 2026-08-14 — Beta 1: correção do início de partida

- A falha do pacote portátil foi reproduzida e isolada. O `.zip`, o executável e o lançador estavam íntegros, porém o cook de 09/08 continha somente `L_MainMenu`; `L_Board2D` não aparecia no manifesto nem no contêiner IoStore. Por isso o botão **JOGAR** permanecia no menu.
- Havia uma segunda falha específica de Shipping: o menu chamava `OpenLevel("L_Board2D")` pelo nome curto. O destino foi alterado para o caminho de pacote completo `/Game/Core/L_Board2D` tanto em **JOGAR** quanto em **TUTORIAL**.
- `DefaultGame.ini` agora fixa `L_MainMenu` e `L_Board2D` em `MapsToCook`, protegendo os próximos pacotes contra a mesma omissão.
- Foi criado o gate `-MainMenuPlayTransitionTest`, que aciona o mesmo handler do botão JOGAR. A validação deixou de conferir apenas se o menu possui seis botões e agora prova a transição real.
- Uma Shipping reparada foi construída a partir da revisão original da Beta 1, sem misturar o Combat Rework atual. O manifesto final contém os dois mapas (`.umap` e `.uexp`).
- Testes no executável Shipping final: menu principal, `menu -> seleção de facção`, `menu -> facção -> PREPARAÇÃO` e loop automatizado completo; todos encerraram com `ExitCode=0`.
- O pacote corrigido está em `D:\NexStudio\instalador\DimensionalCollision_Beta1` e em `DimensionalCollision_Beta1_Windows.zip`. SHA-256: `AC54295C6A48DBC047A814DE38D642F784B12CC75C98CEFDD6749C213FA5AACE`.
- O pacote quebrado foi preservado de forma recuperável em `DimensionalCollision_Beta1_Original_20260809` e `DimensionalCollision_Beta1_Windows_Original_20260809.zip`.
# 15/08/2026 — Auditoria para Doutrina e Conselho 2.0

- Auditoria concluída no código ativo antes de iniciar a implementação.
- Build-base `MeuProjeto Win64 Development` compilada com sucesso antes das mudanças.
- Foram encontrados dois bloqueios antigos reais: especialização NV3 ainda impede fusão NV3→NV4/NV5, e a assimetria ataque/defesa ainda concede Momentum de Invasão e dano extra ao defensor derrotado.
- O Conselho atual usa opções privadas, raridade/tier e não tem pool compartilhado nem ordem por Vida; ele será substituído por Conselho 2.0 configurável e limitado a dois eventos.
- O plano técnico detalhado está em `Docs/Checkpoints/2026-08-15_Auditoria_Gameplay_Doutrina_Conselho2.md`.

## 2026-08-15 — Gameplay 2.0: pacote validado

- A build independente `MeuProjeto Win64 Development` foi compilada com sucesso e empacotada em `MeuProjeto/Saved/ValidationStage/20260815_GameplayEvolution/Windows`. O pacote inclui explicitamente `L_MainMenu` e `L_Board2D`.
- Foi encontrado durante a validação um crash real no timeout de Doutrina: a escolha removia as opções pendentes e o log ainda lia a referência antiga. O identificador é agora copiado antes da operação mutável no GameMode e no HUD. O mesmo padrão defensivo foi aplicado ao timeout do Conselho.
- Validações executadas no executável empacotado final, todas com saída 0:
  - `DOCTRINE_DATA_TEST_SUCCESS`: 16 Doutrinas, 8 categorias, duas opções por jogador, seed determinística e escolha única.
  - `COUNCIL_V2_DATA_TEST_SUCCESS`: 15 recompensas, 5 categorias, ordem por menor Vida, pool compartilhado, consumo exclusivo e máximo de dois Conselhos.
  - `BOT_PARITY_TEST_SUCCESS`: sete bots usam mão de cinco cartas, Ouro, compra, fusão linear NV1→NV5, venda, limite de quatro Guerreiros e upgrades de Base pelas regras do jogador.
  - `MATCH_FULL_LOOP_VALIDATION_SUCCESS`: oito jogadores, 13 rodadas resolvidas, Doutrina, Conselhos nas rodadas 4 e 8, resultado e reinício da partida.
- A captura técnica `BOARD_2D_VISUAL_TEST_SUCCESS` também foi executada no pacote. O log confirma o carregamento do atlas `Units_PowerfulFamily_Rats_Animation_StyleLocked_V2` (4×16); a revisão artística humana continua obrigatória para qualquer arte nova, conforme o contrato StyleLocked.
- O teste do botão **JOGAR** foi fortalecido: depois de viajar de `L_MainMenu` para `L_Board2D`, ele agora confirma a tela de escolha das quatro facções e encerra a instância automatizada. A cópia isolada `20260815_GameplayEvolution_R2` passou com `MAIN_MENU_PLAY_TRANSITION_TEST_SUCCESS`. Essa alteração é somente de validação e não altera a partida do jogador.
- A regressão final da mesma cópia isolada passou com `MATCH_FULL_LOOP_VALIDATION_SUCCESS` (8 jogadores, 13 rodadas, dois Conselhos e reinício), encerrando com status 0.

## 2026-08-15 — Parte 1 visual: reconstrução da interface em andamento

- A interface foi auditada contra o GDD visual e o código autoritativo. Doutrina, Conselho V2, bots, seed, economia e combate permanecem intocados; os novos widgets apenas recebem snapshots e encaminham intenções para o `GameMode`.
- Foi criado o design system `UI/Style/NSUIStyle` com paleta azul-carvão, ouro, teal, estados de alerta, brushes e nomes humanos de fase/categoria. O contrato completo está em `Docs/UI_Style_Guide.md`.
- Barra superior, ranking dos oito jogadores e tooltip da Base foram extraídos do HUD monolítico. A nova barra mostra Vida, Ouro, vivos, oponente e cronômetro com alertas; o ranking inclui Doutrina, observação, adversário, escolha do Conselho e eliminado.
- A Doutrina agora possui roleta de oito categorias com revelação visual de 2,35 s e duas cartas reais, usando confirmação em dois cliques. A animação lê a categoria já sorteada e não chama RNG.
- O Conselho V2 agora apresenta ordem por Vida, jogador atual e pool compartilhado em grade 4×2, com cinco estilos de categoria, sinergia humana, estado consumido e confirmação em dois cliques.
- Resultado, inspeção e sinergias foram convertidos em fichas compactas e informativas. O retrato da inspeção continua vindo exclusivamente do `VisualId` existente.
- Decisão temporária: a geometria UMG antiga permanece compilada como fallback de compatibilidade, mas fica invisível no caminho ativo. Ela será removida somente depois dos testes visuais/regressões confirmarem os widgets extraídos.
- Compilação e capturas 1280×720/1920×1080 ainda estão em validação; esta entrada não marca a Parte 1 como concluída.

## 2026-08-15 — Parte 1 visual concluída e validada no RC4

- O fluxo ativo do HUD foi consolidado sobre componentes próprios: `NSMatchTopBarWidget`, `NSStandingsWidget`, `NSBaseInfoWidget`, `NSDoctrineRouletteWidget`, `NSWarCouncilWidget`, `NSCombatResultWidget`, inspeção rica e painel de sinergias. O `NSBoardHUDWidget` permanece como orquestrador e a geometria estratégica antiga continua somente como fallback invisível até uma limpeza posterior segura.
- A roleta de Doutrina passou a usar um backdrop bloqueador em tela inteira e um modal central compacto. Os oito segmentos orbitam individualmente, enquanto rótulos e núcleo permanecem horizontais; isso removeu o deslocamento que escondia o cabeçalho. Após a revelação, o painel expande apenas o necessário para as duas escolhas reais.
- O Conselho 2.0 mostra análise, ordem por Vida, jogador atual, pool público 4×2, cartas consumidas e confirmação em dois cliques. Doutrina e Conselho bloqueiam ações de tabuleiro enquanto o modal obrigatório está aberto.
- O HUD permanente foi corrigido em 720p: `RODADA` e `VIVOS` não se sobrepõem, badges de Doutrina cabem no ranking e a inspeção não deixa cliques esquerdo/direito atravessarem para vender ou selecionar a unidade atrás do painel.
- Vitória e derrota usam o mesmo resumo compacto com acentos distintos; a ficha de inspeção mantém retrato vindo do `VisualId`, barras, atributos, combate, sinergias, efeitos, habilidade, scroll e fechamento por `ESC` ou clique fora. Estados vazios de sinergia foram reduzidos a uma orientação curta.
- O alvo `MeuProjeto Win64 Development` compilou com sucesso após as correções finais. O primeiro `BuildCookRun -build` tentou recompilar também o alvo Editor e falhou numa exceção interna de parsing do UHT antes do cook; o Game já estava verde, então o pacote foi gerado com cook/stage/archive isolados, sem reiniciar nem fechar o Editor do usuário.
- Pacote de validação final: `MeuProjeto/Saved/ValidationStage/20260815_UIVisualPart1_RC4/Windows`. O manifesto contém `L_MainMenu.umap/.uexp` e `L_Board2D.umap/.uexp`. O executável final copiado para o stage coincide com a build compilada: SHA-256 `63980247FDAD8D265D34C66DEBFBCE03E3A142560F8DEBD5F449A9135B0F139A`.
- Regressão final no mesmo executável, todas com `ExitCode=0`: `DOCTRINE_DATA_TEST_SUCCESS`, `COUNCIL_V2_DATA_TEST_SUCCESS`, `BOT_PARITY_TEST_SUCCESS`, `MATCH_FULL_LOOP_VALIDATION_SUCCESS`, `MAIN_MENU_PLAY_TRANSITION_TEST_SUCCESS`, `BOARD_2D_VISUAL_TEST_SUCCESS`, `ENTITYINSPECTIONTEST_SUCCESS` e `MATCHHUDCLEANUPTEST_SUCCESS`.
- A matriz visual final contém 18 capturas aprovadas pelo harness e revisadas manualmente: nove estados em 1280×720 e os mesmos nove em 1920×1080. Estados: `DoctrineWheel`, `DoctrineChoices`, `WarCouncilAnalysis`, `WarCouncilPlayerTurn`, `WarCouncilConsumedCards`, `CombatVictory`, `CombatDefeat`, `EntityInspection` e `BaseTooltip`. Caminho: `.../RC4/Windows/MeuProjeto/Saved/Screenshots/UIVisualPart1/{720p,1080p}`.
- O ambiente VS Code foi preparado de forma portátil em `.vscode/extensions.json` e `.vscode/settings.json`; o fluxo recomendado está em `Docs/Workflow_VSCode_Unreal.md`, com Mermaid, UBT/UHT como fonte de verdade, Live Coding, logs `LogNSUI`, disciplina de Git e validação JSON. Os 14 arquivos de `Content/Data` passaram na leitura JSON e não foram criados `tasks.json`/`launch.json` frágeis ou dependentes de caminho absoluto.
- Limitações registradas para as próximas partes: clientes multiplayer reais ainda precisam receber o estado estratégico pelo `GameState`/`PlayerState` e enviar escolhas por RPC, em vez da suposição standalone de jogador local índice 0; inspeção/sinergias ainda podem migrar do refresh por frame para revisões/delegates; sprites finais e VFX/status permanecem deliberadamente para as Partes 2 e 3. Como foram adicionadas classes refletidas, o Editor deve receber uma build completa e reinício controlado antes de validar essas telas dentro de uma sessão já aberta; o executável RC4 independente já prova o código atual.

## 2026-08-15 — Correção urgente: UI Visual V2 validada no Unreal Editor

- A reclamação de que a Parte Visual 1 não aparecia no projeto local estava correta. A validação anterior provava o executável Game/RC4, mas a DLL carregada pelo Unreal Editor era anterior aos novos widgets. As tentativas de Live Coding registradas no log do Editor haviam falhado; portanto, aquela sessão não podia apresentar a UI nova.
- A cadeia real foi auditada: `L_Board2D` usa o `GlobalDefaultGameMode` `NSBoardGameMode`; seu `HUDClass` é `NSBoardHUD`; `DrawHUD` cria `NSBoardHUDWidget`, chama `AddToViewport(0)` e o widget raiz instancia TopBar, ranking, tooltip da Base, roleta, Conselho V2, resultado, inspeção e sinergias. Não existe Widget Blueprint ou override de World Settings substituindo esse caminho.
- Existe uma cópia antiga separada em `D:\NexStudio\projetos\prototipo2d_beta1_repair`; a validação final usou exclusivamente `D:\NexStudio\projetos\prototipo2d\MeuProjeto\MeuProjeto.uproject`.
- O primeiro rebuild completo revelou caches gerados do UBT/UHT com bytes nulos. Somente esses artefatos intermediários corrompidos foram movidos de forma recuperável para `MeuProjeto/Saved/Diagnostics/UbtMakefileInspect`; `Content`, `Config` e o código-fonte não foram apagados.
- `MeuProjetoEditor Win64 Development -WaitMutex -NoUBA -MaxParallelActions=1` compilou com sucesso duas vezes: uma build diagnóstica e a build final sem o marcador visual. Logs: `MeuProjeto/Saved/Logs/Build_UIVisualV2_Editor_DebugMarker_Serial.log` e `MeuProjeto/Saved/Logs/Build_UIVisualV2_Editor_Final_NoDebug.log`.
- O marcador temporário magenta `UI VISUAL V2 ACTIVE` apareceu numa execução real do Editor e foi registrado em `TestLogs/VisualValidation/UI_V2/00_UIVisualV2Active_Debug.png`. Depois da prova, o marcador foi removido do fonte e do binário final. Os logs Development `[UI-V2]` de construção e mudança de fase foram mantidos sem spam por quadro.
- A DLL final `UnrealEditor-MeuProjeto.dll` tem SHA-256 `1DEC0DC62942707A985FFFBC98277FA00DF3D88525865EA630916132678E6322`, contém as classes novas e não contém o texto do marcador temporário.
- Oito execuções independentes do Editor produziram capturas reais em 1920×1080, todas com `UI_VISUAL_PART1_TEST_SUCCESS`: `01_PreparationHUD.png`, `02_DoctrineWheel.png`, `03_DoctrineChoices.png`, `04_CouncilAnalysis.png`, `05_CouncilPick.png`, `06_CombatResult.png`, `07_Inspection.png` e `08_BaseTooltip.png`, em `TestLogs/VisualValidation/UI_V2`.
- A revisão humana das capturas confirmou HUD modular, barra real de Vida, roleta visível, duas cartas de Doutrina, Conselho com ordem/Vida/pool 4×2/turno, resultado com MVP e métricas, ficha rica e tooltip de Base. A captura de preparação também confirma ratos nas cinco cartas e na formação da Poderosa Família.
- Testes finais executados na mesma DLL do Editor, todos com saída 0: `DOCTRINE_DATA_TEST_SUCCESS`, `COUNCIL_V2_DATA_TEST_SUCCESS`, `ENTITYINSPECTIONTEST_SUCCESS`, `MATCHHUDCLEANUPTEST_SUCCESS` e `MATCH_FULL_LOOP_VALIDATION_SUCCESS` (8 jogadores, 13 rodadas e reinício).
- Melhorias visuais não bloqueantes ficaram registradas para outra iteração: formação inicial muito sobreposta, textos secundários das cartas pequenos e alguns badges do ranking apertados. Nenhuma Parte 2 (sprites) ou Parte 3 (VFX) foi iniciada nesta correção.

## 2026-08-15 — Parte Visual 2: proveniência e bloqueio de anatomia

- A auditoria de identidade visual foi registrada em `TestLogs/VisualAudit/CharacterVisualAudit.json` e `.md`. O baseline atual é 64 identidades lógicas (60 Guerreiros + 4 soldados de Base), 49 identidades físicas nos atlas, 47 aparências únicas no runtime, 31 aliases e dívida de identidade 17. Carta e inspeção resolvem 64/64, mas Carta = primeiro frame de spawn resolve somente 48/64.
- A Poderosa Família permanece protegida: 0 alias, 0 asset ausente e cadeia Carta/Tabuleiro/Spawn/Inspeção coerente. A facção continua sendo a Máfia dos Ratos; nenhum humano pode voltar como fallback.
- Faraó, Vapor e Távola ainda não possuem arte final individual. A auditoria aponta 14 aliases em Faraó, 8 em Vapor e 9 em Távola. Isso é dívida explícita de produção, não aprovação artística.
- O lote diagnóstico `Pharaoh_Animation_Batch_A_*` foi marcado `REJECTED` de forma definitiva e não é referenciado pelo runtime. Os arquivos estão atualmente em staging em `Docs/ArtReferences/Part2/Pharaoh/`, com migração futura prevista para `Saved/Diagnostics/VisualPart2/Generated/Pharaoh`; nenhum dos dois locais é fonte de runtime. A revisão humana encontrou anatomia/equipamento impossível, incluindo duas espadas com escudo e espada/escudo na mesma mão. Converter para RGBA, recortar ou gerar variantes não corrige a origem; nenhum quadro desse lote será promovido.
- Os candidatos individuais de Faraó foram registrados em `Docs/Asset_Provenance.md` como `REVIEW_REQUIRED` e `runtime = BLOCKED`. Eles também permanecem em staging em `Docs/ArtReferences/Part2/Pharaoh/` até a migração para o diretório diagnóstico; não são referência final. Exigem revisão humana por quadro: exatamente dois braços/mãos, um objeto por mão, escudo/arma em lados fisicamente coerentes, continuidade entre poses e humano com máscara/ornamento — nunca animal literal quando o GDD descreve um humano.
- Criado `Docs/Visual_Asset_Backlog.md` com prioridades P0–P4: P0 Faraó/anatomia e identidade, P1 Vapor/primeiro frame, P2 Távola/duplicatas, P3 proteção dos ratos e P4 regressão global do catálogo.
- Naquele checkpoint o gerador de imagens estava indisponível. Isso não aprovou nenhum candidato nem concluiu a Parte Visual 2.

## 2026-08-16 — Parte Visual 2: correção de status e gate humano global

- A documentação de proveniência e backlog foi revisada sem alterar gameplay, C++, atlas ou referências de runtime. O estado correto é: o lote `Pharaoh_Animation_Batch_A_*` está `REJECTED` definitivamente por anatomia/equipamento impossível e continua fora do runtime.
- Os candidatos individuais Faraó também não estão em runtime. Eles ainda estão em staging em `Docs/ArtReferences/Part2/Pharaoh/`; a futura migração para `Saved/Diagnostics/VisualPart2/Generated/Pharaoh` é apenas organizacional e não é promoção de arte. Carta, fantasma, tabuleiro, spawn e inspeção seguem usando exclusivamente os atlas ativos já catalogados.
- O contrato estrutural cobre 64 identidades (60 Guerreiros + 4 soldados de Base), porém não aprova desenho automaticamente: **64/64** continuam `REVIEW_REQUIRED` para anatomia/equipamento, com **0/64** aprovações humanas. A Poderosa Família mantém a identidade de ratos e sua cadeia técnica, mas também aguarda esse gate humano antes de qualquer alteração futura.
- O gerador de imagens voltou a estar disponível, mas só pode produzir candidatos diagnósticos. Nenhum candidato entra no runtime sem gates técnico, anatômico, de estilo e aprovação humana. A Parte Visual 2 permanece em andamento e não deve ser apresentada como concluída.
- A revisão agora explicita uma matriz de aceite para as **quatro** facções: Terras do Faraó, Era do Vapor, Távola Redonda e Poderosa Família dos Ratos. Todas possuem 16 identidades cobertas e todas estão `REVIEW_REQUIRED` em anatomia/equipamento; os ratos não são considerados prontos só por terem 0 aliases técnicos.
- Foi registrado um checklist obrigatório de 11 itens por identidade: cadeia visual única, ausência de alias/fallback, espécie/facção, papel legível, anatomia, ocupação de mãos, continuidade entre os quatro quadros, atlas/pivô/escala, estilo, coerência carta–campo e capturas reais com decisão humana. Qualquer pendência mantém a Parte Visual 2 em andamento.

## 2026-08-16 — Parte Visual 2: contrato global de estilo e anatomia

- Criado `Docs/Auditoria_Visual_Elenco_2026-08-16.md`, que torna obrigatória a família `dimensional_collision_2d_cartoon_v1` para unidades, cartas, retratos, arenas, interface e efeitos. Uma peça que pareça de outro jogo não pode ser promovida.
- A auditoria transversal cobre Faraó, Vapor, Távola e Poderosa Família dos Ratos. A cadeia técnica Carta → Tabuleiro → Spawn → Inspeção está coberta para 64/64 identidades, mas isso não aprova arte repetida, aliases ou papel errado.
- A regra anatômica é permanente: dois braços, duas mãos, carga fisicamente possível e continuidade de equipamento nos quatro quadros. O lote Faraó `Pharaoh_Animation_Batch_A_*` continua rejeitado definitivamente por violar essa regra.
- A candidata diagnóstica da Sacerdotisa do Sol usa um único cajado solar de duas mãos e está em `Saved/Diagnostics/VisualPart2/Generated/Pharaoh/`. Ela continua `REVIEW_REQUIRED`, `runtime_allowed=false` e não foi promovida.

## 2026-08-16 — Parte Visual 2: validação runtime e bloqueio de arte final

- A família global `dimensional_collision_2d_cartoon_v1` passou a ser validada no contrato de identidade: quatro facções, sete atlas ativos e 64 vínculos (soldado-base + 15 Guerreiros por facção). Uma divergência de família, cobertura ou fonte declarada agora falha no teste; isso não substitui a revisão humana dos pixels.
- Foram compilados com sucesso os alvos `MeuProjetoEditor Win64 Development` e `MeuProjeto Win64 Development`. A primeira compilação do Editor revelou um erro de tipo no runner de testes; ele foi corrigido antes da build verde. Nenhum jogo ou Editor do usuário foi fechado para essas validações.
- Testes runtime concluídos: `CHARACTER_VISUAL_IDENTITY_TEST_SUCCESS` (64/64), `CARD_VISUAL_IDENTITY_TEST_SUCCESS` (Carta e Inspeção unificadas em 64/64) e `SPRITE_BOUNDS_VALIDATION_TEST_SUCCESS` (64/64). Eles provam consistência de caminho e enquadramento, não aprovação artística.
- A galeria runtime foi executada em 1920×1080 com `-ForceRes` e gerou 16 capturas (quatro por facção) em `MeuProjeto/Saved/TestLogs/VisualValidation/Part2/`, com o manifesto `VisualGalleryRuntimeManifest.json`. Ela mostra simultaneamente Carta, Tabuleiro/Idle e Inspeção, incluindo o canônico e qualquer alias.
- O gate estrito de aliases foi executado deliberadamente e **bloqueou** a aprovação final: `VISUAL_ALIAS_AUDIT_TEST_FAILED` reportou 64 identidades, 33 aliases, dos quais 31 são temporários e apenas 2 são compartilhamentos aprovados. Isso é o comportamento desejado: Faraó, Vapor e Távola não podem ser declarados visualmente finais enquanto tiverem substituições.
- Estado de aprovação permanece honesto: 0/64 identidades receberam aprovação humana de anatomia, equipamento e estilo. A Parte Visual 2 continua **em andamento**; as capturas e os testes servem para localizar e impedir regressões, não para mascarar a dívida de arte.

## 2026-08-16 — Evolução NV1–NV5 aplicada e validada

- A fusão de Guerreiro já existia no gameplay, mas a apresentação visual não deixava a progressão suficientemente clara. Carta e unidade agora usam o mesmo nível real da instância: as cartas exibem selo `NV 1` até `NV 5 MAX`, cinco pips e uma cor progressiva; a unidade no tabuleiro recebe selo, cor de nível, escala progressiva de 1,00 até 1,26 e pulso/texto de promoção ao evoluir.
- A mudança é somente de apresentação: não troca sprite, arma, silhueta nem regra de combate. Isso evita criar arte inconsistente enquanto a revisão artística das facções continua em andamento.
- Corrigida também a automação de regressão: ela agora resolve a Doutrina obrigatória antes de tentar a fusão e escolhe um Guerreiro compatível com o Ouro inicial para provar mão → unidade sem injetar recursos.
- Validações na DLL atual do Editor, todas com saída 0: `FUSIONEVOLUTIONTEST_SUCCESS` (NV1 até NV5 com 16 cópias), `CARD_HAND_EVOLUTION_TEST_SUCCESS` (mão → mão, NV2) e `CARD_DEPLOYED_EVOLUTION_TEST_SUCCESS` (mão → unidade posicionada, NV2, duas cópias e custo pago).
- A captura real `Saved/Screenshots/Board2D.png` foi gerada após a fusão posicionada. Ela mostra o Guarda-Costas da Poderosa Família em `NV2`, maior, com selo turquesa, enquanto as cartas da mão mantêm selo/pips de nível. O teste visual do tabuleiro também encerrou com `BOARD_2D_VISUAL_TEST_SUCCESS`.

## 2026-08-16 — Parte Visual 2: promoção parcial Faraó após revisão humana

- A revisão humana posterior aprovou **11 candidatos individuais Faraó** para uso em runtime: `pharaoh_sobek_scale`, `pharaoh_necropolis_sentinel`, `pharaoh_tahtib_master`, `pharaoh_desert_champion`, `pharaoh_bastet_assassin`, `pharaoh_anubis_hunter`, `pharaoh_anubis_blade`, `pharaoh_amon_follower`, `pharaoh_heka_priest`, `pharaoh_embalmer` e `pharaoh_sun_priestess`. A decisão cobre estilo comum, espécie humana, anatomia, equipamento e leitura dos quatro quadros; as variantes exatas estão fixadas em `Docs/Asset_Provenance.md`.
- Os quatro Guerreiros Faraó restantes — `pharaoh_nakhtu_aa`, `pharaoh_medjay_warrior`, `pharaoh_ra_archer` e `pharaoh_horus_eye` — permanecem `REVIEW_REQUIRED`. Seus aliases são explicitamente **temporários** e não constituem arte final. A Base Faraó ficou fora deste lote de onze e mantém sua revisão própria.
- O lote `Pharaoh_Animation_Batch_A_*` permanece `REJECTED` de forma permanente: nenhuma promoção individual, conversão RGBA, recorte ou alias pode reintroduzir seus frames no runtime.
- O registro de promoção foi adicionado a `Docs/Asset_Provenance.md`, ao backlog visual e ao `runtime_promotion_registry` de `Content/Data/Validation/visual_identity_contract.json`. Os campos agregados `manual_review_status` do contrato continuam `REVIEW_REQUIRED`, pois a facção e o roster global ainda não concluíram todos os gates; a lista explícita de onze é a única exceção autorizada.
- Esta atualização alterou somente documentação e contratos de proveniência. Não foram modificados C++, PNGs, assets Unreal, compilação nem pacote nesta etapa.

## 2026-08-16 — Parte Visual 2: Faraó promovido de verdade ao runtime

- A reclamação de que os bonecos continuavam antigos foi confirmada: a build anterior usava quatorze aliases temporários Faraó. A etapa anterior havia preparado contratos e diagnósticos, mas ainda não carregava os candidatos no catálogo do jogo.
- As onze linhas revisadas foram copiadas para `Content/Art/Units/Pharaoh/Part2/` e registradas diretamente no `NSVisualCatalogSubsystem` como visuais canônicos 4×1. Carta, fantasma, tabuleiro/Idle e inspeção agora resolvem o mesmo `VisualId` para `Sobek`, `Sentinela`, `Tahtib`, `Campeão do Deserto`, `Bastet`, `Caçador/Lâmina de Anúbis`, `Amon`, `Heka`, `Embalsamador` e `Sacerdotisa do Sol`.
- A revisão humana confirmou RGBA 1280×320, quatro quadros de 320×320, anatomia/equipamento possíveis e estilo consistente nos onze. O lote `Pharaoh_Animation_Batch_A_*` continua definitivamente excluído.
- Permanecem explicitamente temporários apenas Nakhtu-Aa, Guerreiro Medjay, Arqueiro de Rá e Olho de Hórus; eles não foram apresentados como arte final nem receberam uma identidade de outro personagem silenciosamente.
- Foram compilados com sucesso `MeuProjeto Win64 Development` e `MeuProjetoEditor Win64 Development`. A galeria runtime em 1920×1080 gerou 16 capturas e confirmou `PHARAOH_PART2_PROMOTION_SUMMARY: Promoted=11 Expected=11`, sem fallback para os onze, e `VISUAL_GALLERY_TEST_SUCCESS`.
- O novo gate `PHARAOH_PART2_PROMOTION_TEST_SUCCESS` confirma 11/11 canônicos, 11 linhas 4×1, quatro aliases temporários esperados e Batch A excluído. A captura de partida também encerrou com `BOARD_2D_VISUAL_TEST_SUCCESS`.
- Foi removido o rótulo legado duplicado de nível no tabuleiro: agora cada Guerreiro exibe somente o selo visual de NV real.
