# Mercado de Guerra

## Agenda

O Mercado de Guerra acontece depois das rodadas 5, 9 e 13. A agenda, a duração de 75 segundos, o atraso visual dos bots e a composição das ofertas ficam em `gameplay_balance.json`. Conselho e Mercado nunca ocupam a mesma rodada.

## Ofertas compartilhadas

Cada Mercado cria exatamente oito ofertas compartilhadas:

- cinco reforços de Guerreiro NV1;
- um Campo NV1;
- um pacote de 6 de Ouro;
- uma recompensa especial: Vale de Base ou Selo do Conselho.

As ofertas de carta mostram raridade e são resolvidas para a facção de quem as escolhe. Isso impede que o Mercado misture cartas de Terras do Faraó e Era do Vapor no mesmo exército. Se a mão estiver cheia, a recompensa fica numa fila visível ao sistema e entra no primeiro espaço livre, sem ultrapassar o limite de cinco cartas.

O Vale concede 4 de desconto na próxima evolução válida da Base e só é consumido quando a evolução acontece. O Selo melhora uma Diretiva possuída; quando não há uma Diretiva melhorável, gera um reroll para o próximo Conselho.

## Ordem e recuperação

Somente participantes vivos entram na ordem. Menor Vida escolhe primeiro. Em empate, a pior colocação escolhe primeiro; enquanto ainda não existe ranking separado, o seed de participante mais alto é usado como desempate determinístico provisório.

Uma oferta escolhida é marcada como consumida e desaparece para os participantes seguintes. Cada participante escolhe exatamente uma vez.

## Bots e timeout

Bots avaliam tipo da recompensa, composição, limite de Guerreiros e Campos, economia, Base e Diretivas. Eles escolhem com pequeno atraso visual. Se qualquer turno exceder o tempo total do evento, o sistema escolhe automaticamente a melhor oferta válida para todos os turnos restantes, evitando travamento, e retorna à Preparação seguinte.

## Configuração atual

- ofertas: 8;
- Guerreiros: 5;
- Campos: 1;
- Ouro: 6;
- desconto do Vale: 4;
- duração: 75 segundos;
- atraso de bot: 0,65 segundo.

Esses valores são iniciais para simulação e ainda precisam de validação com jogadores.
