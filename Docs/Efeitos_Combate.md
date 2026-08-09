# Efeitos de combate

## Autoridade

`UNSVisualEffectSubsystem` apenas apresenta eventos. Ele não encontra alvos, calcula acerto ou aplica dano, cura e controle. Unidades, Campos e o coordenador continuam sendo a autoridade da gameplay.

## Chegada de projéteis e leitura do impacto

O Morteiro a Vapor e o Canhão Ferroviário agora separam explicitamente o disparo da resolução. Ao atirar, o Campo cria uma intenção de impacto com alvo, dano, raio e tempo de viagem. A Vida do alvo só é alterada quando essa intenção chega; o efeito visual de impacto e o som são emitidos no mesmo instante.

- Morteiro: a explosão de área ocorre depois da parábola visual terminar.
- Canhão Ferroviário: há carga curta e o feixe avança pelo trilho; inimigos mais distantes recebem dano mais tarde, junto da cabeça do feixe.
- Se um Campo for destruído depois de disparar, o projétil que já estava no ar ainda conclui sua viagem. Isso evita a sensação de o dano desaparecer sem explicação.
- O sistema visual nunca escolhe o alvo nem muda o dano. Ele apenas recebe a confirmação da camada de combate no momento correto.

`-FieldImpactTimingTest` verifica o não-dano no disparo, a chegada parcial do feixe e o impacto tardio do morteiro.

## Catálogo e emissão

`FNSVisualEffectDefinition` define ID, tipo, duração, cor, largura, orçamento de primitivas e slot opcional de áudio. `FNSAttackVisualDefinition` mapeia cada `VisualId` para ataque, projétil, impacto, velocidade visual, rotação e efeito secundário. Os slots de áudio permanecem vazios; nenhum som aleatório foi baixado. `EmitNamed` recebe origem/destino já resolvidos.

Ataques reutilizáveis: golpe, flecha, flecha de fogo, impacto, crítico, cura, escudo, buff/debuff, morte, morteiro em arco, relâmpago segmentado e feixe ferroviário.

Os dez Guerreiros possuem IDs de ataque distintos: cortes múltiplos da Bastet, lança/escudo Medjay, orbe solar, carga de areia, flecha do Nilo, ferramenta e vapor, traçante de pressão, chama de solda, golpe do Guarda-Chaves e impacto de carvão. O impacto de projéteis é agendado para o destino e começa somente próximo da chegada; ler ou desenhar o evento nunca aplica dano.

Campos do Faraó:

- Praga: enxame orgânico com órbitas irregulares;
- Areia Movediça: área pulsante e braços giratórios;
- Pilar: onda expansiva sincronizada ao empurrão;
- Estátua: aura azul/dourada periódica.

Campos da Era do Vapor:

- Tesla: cadeia segmentada irregular entre alvos sucessivos;
- Morteiro: projétil em parábola e explosão proporcional à área;
- Eletroímã: quatro pulsos direcionados ao centro;
- Canhão Ferroviário: carga curta, feixe largo e núcleo brilhante.

## Pooling e limpeza

- Pool lógico fixo de 64 eventos.
- Pool UMG fixo de 64 linhas, 64 pulsos arredondados e 64 textos, criado uma vez.
- Em saturação, o evento mais antigo é reciclado; o array não cresce.
- Eventos expiram pela duração e são desativados automaticamente.
- Eventos pendentes e ativos são apagados ao trocar o tabuleiro observado.
- O HUD converte no máximo os 28 eventos mais recentes em primitivas.
- `VisualStressTest` monta 7 Soldados, 4 Guerreiros e 2 Campos por lado, emite 320 eventos e valida capacidade/pico 64, reciclagem, expiração, zero pendências e remoção dos 26 Actors visuais de teste.

## Condição de encerramento

O round não usa mais oito segundos como encerramento normal. A cada 0,2 s, o GameMode verifica a presença viva dos dois lados. Soldados, Guerreiros, estruturas e magias de Campo contam como combatentes; Campos entram também na diferença e no desempate por Vida. Toda carta de Campo viva é alvo válido, permitindo que os Guerreiros eliminem a última presença inimiga. O combate encerra somente quando um lado perde tudo, com timeout de segurança de 60 s apenas para impedir impasses técnicos.
