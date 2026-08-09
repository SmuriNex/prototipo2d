# Áudio inicial do protótipo

## Objetivo desta etapa

O jogo passa a ter confirmação sonora curta para ações importantes sem depender de downloads, licenças externas ou uma biblioteca de assets ainda indefinida. É uma camada de protótipo: o desenho de som final será trocado por efeitos autorais quando a direção de arte estiver consolidada.

## Implementação

`UNSPrototypeAudioSubsystem` gera pequenos sons PCM mono em memória e os toca em 2D. Cada perfil tem duração, frequência e envelope próprios:

- golpe corpo a corpo, flecha, fogo, relâmpago, morteiro e feixe ferroviário;
- impacto, crítico e morte;
- escudo, cura, buff, aura e debuff;
- seleção, evolução, Campeão e sinergia.

O subsistema limita eventos repetidos por tipo e mantém um conjunto curto de waves vivos. Portanto o som não cria assets permanentes nem cresce sem limite durante uma luta longa.

## Sincronização e autoridade

O subsistema visual ainda não decide gameplay. Quando um efeito visual torna-se ativo, a camada de áudio recebe o mesmo evento uma única vez. Para projéteis, isso significa que o som de impacto acontece na chegada, junto do dano confirmado pela camada de combate.

## Próxima fase de áudio

Substituir esses tons provisórios por SFX autorais curtos e em camadas, com variações por Facção e controles de volume (Música, SFX, UI). A troca deve preservar as chaves de evento atuais, para não alterar regras, testes ou sincronização.

## Verificação

`-AudioLayerTest` valida perfis PCM, limitação de eventos e a ponte entre VFX e áudio.
