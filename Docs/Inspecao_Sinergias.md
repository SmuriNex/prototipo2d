# Inspeção de entidades e painel de sinergias

## Inspeção

Clique em uma unidade ou Campo para abrir o painel lateral. Ele funciona na Preparação, no Combate e ao observar outro tabuleiro; nesses dois últimos casos permanece somente leitura. `Esc` fecha o painel e a destruição da entidade o encerra automaticamente.

Unidades exibem Vida, escudo, ataque, defesa, movimento, ataques por segundo, alcance, crítico, nível, Campeão, sinergias e efeitos com origem/persistência. Campos exibem Vida, defesa, dano, área, intervalo, intensidade, quantidade de alvos e buffs permanentes.

O círculo/contorno de seleção pertence somente à apresentação da entidade. Ele não altera Actor, posição, barra ou lógica de combate.

## Sinergias

`UNSCombatCoordinatorComponent` continua sendo a autoridade das regras e fornece `FNSSynergyStatus`: progresso, requisito, estado ativo, descrição e contribuidores por `InstanceId`. O widget apenas renderiza essa fonte.

O painel mostra somente combinações relevantes: ao menos um componente presente ou sinergia ativa. Duas cópias do mesmo componente não contam como os dois lados de uma combinação. Ativação e desativação emitem eventos visuais desacoplados.

