# Mercado de Guerra — legado removido

## Estado vigente

O Mercado de Guerra **não faz parte da partida jogável**. A partir do Marco 2
da refatoração de *Dimensional Collision*, a partida não cria agenda, fase,
cronômetro, ofertas, botões, escolhas de bots, telemetria ou recompensas de
Mercado.

O ciclo ativo segue diretamente de **Resultado** para **Preparação** enquanto o
Conselho de Guerra é reintroduzido no marco seguinte.

## Compatibilidade técnica

Os enums, estruturas de dados e `UNSWarMarketComponent` permanecem no código
como **Legacy/Deprecated** para não deslocar valores serializados nem quebrar
referências históricas. Eles não são instanciados pelo `GameMode`, não recebem
dados de balanceamento e não podem ser alcançados numa partida normal.

Os aliases `-WarMarketTest` e `-WarMarketRemovalTest` agora verificam exatamente
essa remoção: agenda vazia, duração zero e nenhuma fase ativa de Mercado.

## Histórico

As regras de ofertas compartilhadas, Vale de Base e fila de recompensas foram
retiradas do estado novo do jogador e dos bots. O histórico completo permanece
no controle de versão; não deve ser usado como regra de design atual.
