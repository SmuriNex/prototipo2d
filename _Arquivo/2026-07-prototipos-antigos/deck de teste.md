# Deck de teste

> [!warning] REGISTRO HISTÓRICO — PROTÓTIPOS ANTIGOS / BETA 2
> Este deck não pertence ao design atual. Consulte [[Facções V2]].

> Estado: substituído pelos decks oficiais Terras do Faraó e Era do Vapor da Beta 2. Para os rosters atuais, consulte [[Facções V2]].

> Estado: implementado como primeiro deck funcional para validar compra, mão e futura evolução. Os nomes, custos e efeitos ainda são provisórios.

## Composição

O deck possui **50 cartas**:

| Carta | Tipo | Cópias | Nível inicial | Ouro provisório |
|---|---:|---:|---:|---:|
| Guerreiro 1 | Guerreiro | 8 | 1 | 2 |
| Guerreiro 2 | Guerreiro | 8 | 1 | 2 |
| Guerreiro 3 | Guerreiro | 8 | 1 | 2 |
| Guerreiro 4 | Guerreiro | 8 | 1 | 2 |
| Guerreiro 5 | Guerreiro | 8 | 1 | 2 |
| Suporte 1 a Suporte 6 | Suporte | 1 de cada | — | 2 |
| Campo 1 a Campo 4 | Campo | 1 de cada | — | 2 |

Totais:

- 40 cartas de Guerreiro.
- 6 cartas de Suporte.
- 4 cartas de Campo.

## Regras já aplicadas

- O deck é embaralhado no começo da partida.
- A mão inicial compra 5 cartas.
- Após a compra inicial, restam 45 cartas no monte.
- Cada Guerreiro começa no nível 1 e representa uma cópia.
- As oito cópias de cada Guerreiro permitem formar um Guerreiro de nível 4.
- A estrutura de dados já registra nível e quantidade de cópias representadas para a futura combinação.
- Cartas de Guerreiro podem ser arrastadas para slots aliados durante a Preparação.
- Ao posicionar, a carta sai da mão, passa para a zona de cartas implantadas e cria uma entidade no tabuleiro.
- A mão volta a ser completada até 5 no início da rodada seguinte.
- O custo de 2 de Ouro é efetivamente deduzido ao posicionar.

## Decisões provisórias

- As seis cartas de Suporte são seis cartas diferentes, com uma cópia de cada.
- As quatro cartas de Campo são quatro cartas diferentes, com uma cópia de cada.
- Todas as cartas custam 2 de Ouro enquanto seus atributos e efeitos ainda não foram definidos.
- Suportes e Campos ainda não evoluem.
- Os efeitos das dez cartas não Guerreiro serão definidos depois que o posicionamento básico dos Guerreiros estiver jogável.

## Próxima etapa

Implementar a combinação de duas cópias iguais no mesmo nível. Suportes e Campos continuarão na mão até seus efeitos específicos serem definidos.
