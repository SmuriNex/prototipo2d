# Efeitos de combate

## Autoridade

`UNSVisualEffectSubsystem` apenas apresenta eventos. Ele não encontra alvos, calcula acerto ou aplica dano, cura e controle. Unidades e o coordenador continuam sendo a autoridade da gameplay.

## Chegada de projéteis e leitura do impacto

Unidades de ataque à distância separam explicitamente o disparo da resolução. Ao atirar, o Guerreiro cria uma intenção de impacto com alvo, dano, raio e tempo de viagem. A Vida do alvo só é alterada quando essa intenção chega; o efeito visual de impacto e o som são emitidos no mesmo instante.

- Projéteis em arco resolvem a explosão de área depois da trajetória visual terminar.
- Feixes avançam visualmente até o alvo; inimigos mais distantes recebem dano somente quando a cabeça do feixe os alcança.
- Se uma unidade for destruída depois de disparar, o projétil que já estava no ar ainda conclui sua viagem. Isso evita a sensação de o dano desaparecer sem explicação.
- O sistema visual nunca escolhe o alvo nem muda o dano. Ele apenas recebe a confirmação da camada de combate no momento correto.

`-UnitCombatTest` verifica o não-dano no disparo, a chegada parcial de feixes e impactos tardios de projéteis.

## Catálogo e emissão

`FNSVisualEffectDefinition` define ID, tipo, duração, cor, largura, orçamento de primitivas e slot opcional de áudio. `FNSAttackVisualDefinition` mapeia cada `VisualId` para ataque, projétil, impacto, velocidade visual, rotação e efeito secundário. Os slots de áudio permanecem vazios; nenhum som aleatório foi baixado. `EmitNamed` recebe origem/destino já resolvidos.

Ataques reutilizáveis: golpe, flecha, flecha de fogo, impacto, crítico, cura, escudo, buff/debuff, morte, morteiro em arco, relâmpago segmentado e feixe ferroviário.

Cada Guerreiro possui um ID de ataque orientado por sua ação de combate. O impacto de projéteis é agendado para o destino e começa somente próximo da chegada; ler ou desenhar o evento nunca aplica dano. A biblioteca reutiliza golpes, flechas, arcos, feixes, auras, cura, escudo, crítico e feedback de status, sem criar uma entidade de gameplay extra para o efeito.

## Pooling e limpeza

- Pool lógico fixo de 64 eventos.
- Pool UMG fixo de 64 linhas, 64 pulsos arredondados e 64 textos, criado uma vez.
- Em saturação, o evento mais antigo é reciclado; o array não cresce.
- Eventos expiram pela duração e são desativados automaticamente.
- Eventos pendentes e ativos são apagados ao trocar o tabuleiro observado.
- O HUD converte no máximo os 28 eventos mais recentes em primitivas.
- `VisualStressTest` monta Soldados e Guerreiros por lado, emite eventos suficientes para validar capacidade/pico 64, reciclagem, expiração, zero pendências e remoção dos Actors visuais de teste.

## Condição de encerramento

O round não usa mais oito segundos como encerramento normal. A cada 0,2 s, o GameMode verifica a presença viva dos dois lados. Soldados e Guerreiros contam como combatentes e entram na diferença de sobreviventes e no desempate por Vida. O combate encerra somente quando um lado perde todas as suas unidades, com timeout de segurança de 60 segundos apenas para impedir impasses técnicos.
