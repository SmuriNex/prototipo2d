# Inspeção de entidades e painel de sinergias

## Inspeção

Clique em uma unidade ou Campo para abrir o painel lateral. Ele funciona na Preparação, no Combate e ao observar outro tabuleiro; nesses dois últimos casos permanece somente leitura. `Esc` fecha o painel e a destruição da entidade o encerra automaticamente.

Unidades exibem Vida, escudo, ataque, defesa, movimento, ataques por segundo, alcance, crítico, nível, Campeão, sinergias e efeitos com origem/persistência. Campos exibem Vida, defesa, dano, área, intervalo, intensidade, quantidade de alvos e buffs permanentes.

### Apresentação atual

O painel foi reorganizado como uma ficha compacta no canto da arena, em vez de uma caixa grande e opaca sobre o tabuleiro. A leitura é dividida em:

- cabeçalho com retrato, nome, raridade, nível, função e célula;
- faixa de Vida/Escudo e atributos essenciais para decidir rapidamente;
- combate recente (dano causado, recebido, curas e eliminações), quando existir;
- origem dos bônus, sinergias, Campeão, efeitos ativos e função da carta;
- valor de venda e lembrete discreto de como fechar.

Campos diferenciam visualmente Estrutura e Magia ofensiva. Além dos atributos, mostram se o efeito ocorre no próprio lado ou no lado inimigo e o momento de ativação. O painel continua somente leitura ao observar outra arena. Clicar em espaço vazio, na mão ou pressionar `Esc` fecha-o imediatamente.

O círculo/contorno de seleção pertence somente à apresentação da entidade. Ele não altera Actor, posição, barra ou lógica de combate.

## Sinergias

`UNSCombatCoordinatorComponent` continua sendo a autoridade das regras e fornece `FNSSynergyStatus`: progresso, requisito, estado ativo, descrição e contribuidores por `InstanceId`. O widget apenas renderiza essa fonte.

O painel mostra somente combinações relevantes: ao menos um componente presente ou sinergia ativa. Duas cópias do mesmo componente não contam como os dois lados de uma combinação. Ativação e desativação emitem eventos visuais desacoplados.
