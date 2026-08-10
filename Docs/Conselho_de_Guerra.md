# Conselho de Guerra

> Estado do Marco 3: integração concluída e validada em execução separada. A página documenta o contrato ativo do jogo e os testes que o cobrem.

> Atualização do Marco C (09/08): os cartões mostram categoria, Tier, escopo e valores do Tier. Diretivas com alvo abrem uma segunda etapa com retrato do atlas vigente, função, nível, posição, Campeão, especialização, efeitos e confirmação explícita.

## Papel no loop

O Conselho de Guerra é a pausa estratégica entre **Resultado** e a próxima **Preparação**. Ele acontece após as rodadas **3, 6, 9 e 12**. Nas demais rodadas, o Resultado segue diretamente para a Preparação seguinte.

Cada Conselho dura **40 segundos** por padrão, valor definido em `gameplay_balance.json`. A interface bloqueia cliques no tabuleiro, na mão e na Base enquanto a decisão estratégica estiver aberta.

O antigo Mercado de Guerra não participa do loop ativo: não há ofertas compartilhadas, compra de oferta, fila de recompensas ou fase de Mercado entre rodadas.

## Escolha de Diretiva

Todo participante vivo recebe exatamente **três Diretivas distintas e válidas para o seu próprio estado**. A escolha não custa Ouro. Ao confirmar uma Diretiva, as outras duas são descartadas e a decisão fica registrada para aquela rodada; uma segunda confirmação na mesma rodada é recusada.

As opções são montadas pelo catálogo de forma determinística, considerando:

- Diretivas genéricas e Diretivas da facção do participante;
- peso de aparição, rodada e participante;
- Diretivas já possuídas que ainda possam receber um novo tier;
- exclusão de Diretivas no tier máximo;
- exclusão antecipada de Diretivas que exigem alvo quando não há Guerreiro elegível.

O catálogo atual tem 28 Diretivas: 12 genéricas e 4 para cada facção (`pharaoh`, `steam`, `round_table` e `powerful_family`). As quatro facções estão disponíveis no protótipo. Seis Diretivas preservam somente a origem histórica de antigos Suportes nos dados, sem recolocar cartas de Suporte no pool jogável.

## Tiers e duração

Uma Diretiva nova começa no **Tier I**. Escolher novamente a mesma Diretiva a melhora para **Tier II** e depois para **Tier III**. Tier III é o limite: uma Diretiva nesse tier não volta a aparecer como opção elegível.

Os dados descrevem a duração do efeito como `Immediate`, `PermanentMatch`, `NextCombat` ou `OncePerRound`. Exemplos ativos incluem Ouro imediato/recorrente, bônus permanentes para Soldados, Guerreiros ou Campos, e efeitos de uso limitado por rodada. Os valores de cada tier ficam no catálogo, em vez de estarem fixos na UI.

## Diretivas com alvo

Algumas Diretivas são individuais e exigem um **Guerreiro implantado**. A UI segue dois passos: escolher a Diretiva e, em seguida, escolher um dos Guerreiros elegíveis listados. O vínculo usa o `InstanceId` persistente da carta/unidade, nunca um índice visual ou uma referência temporária de Actor.

Isso garante que o efeito acompanhe a mesma unidade através de combate, troca de arena e restauração do tabuleiro. Se o Guerreiro for vendido ou removido, o vínculo é limpo e o efeito individual deixa de se aplicar; uma futura melhoria/aquisição que exigir alvo pode registrar outro `InstanceId` válido.

## Bots, tempo limite e persistência

Os sete bots passam pelo mesmo evento: cada um recebe suas três opções, escolhe uma Diretiva a partir do seu tabuleiro persistente e registra um alvo persistente quando a Diretiva exigir. A priorização de alvo do bot é reproduzível: campeão, depois nível, depois `InstanceId`.

O jogador humano pode confirmar manualmente durante o cronômetro. Se o tempo esgotar, o jogo escolhe automaticamente uma opção válida usando a mesma estratégia segura dos bots. Em seguida há uma confirmação curta e o fluxo entra na Preparação da rodada seguinte.

O estado estratégico de cada participante — Diretivas, tier, alvo, cargas e última rodada resolvida — é salvo no tabuleiro persistente. Isso também evita uma dupla resolução quando uma confirmação e o fim do cronômetro ocorrem quase ao mesmo tempo. Os efeitos são reaplicados ao instanciar unidades/campos e entram no poder estimado dos confrontos bot versus bot.

## Validação do Marco 3

O build `MeuProjetoEditor Win64 Development -NoUnity -NoPCH` foi aprovado em 2026-08-09. A validação em execução separada confirmou:

- `-WarCouncilDataTest`: agenda `3/6/9/12`, 28 Diretivas na distribuição 12/4/4/4/4, tiers I–III, opções sem alvo inválido e persistência única;
- `-WarCouncilFlowTest`: transição real `Resultado → Conselho → Preparação`, autopick seguro do jogador, escolha dos sete bots, persistência dos oito estados e ausência de Mercado;
- `-SupportDirectiveMigrationTest`: seis Suportes legados preservados como conteúdo futuro e seis Diretivas migradas, sem Suportes no pool ativo;
- regressões `-WarMarketRemovalTest`, `-ArchitectureSeparationTest`, `-DataLoadTest`, `-BotParityTest` e `-MatchLoopTest`.

Também foi capturada a tela real em `MeuProjeto/Saved/Screenshots/WarCouncilUI.png`: o modal bloqueia o tabuleiro e exibe as três escolhas com escopo, tier e cronômetro.
