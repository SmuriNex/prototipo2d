# Evolução de cartas

## Regra ativa

- Duas cópias da mesma carta e do mesmo nível formam o próximo nível.
- A fusão funciona na mão ou ao arrastar uma carta compatível sobre uma unidade/Campo já implantado.
- Guerreiro evolui de NV1 até NV5.
- Campo evolui de NV1 até NV3.
- Suporte não evolui.
- A fusão na mão não custa Ouro. Sobre um Actor implantado, ela cobra o custo da cópia arrastada e preserva `InstanceId`, Campeão e buffs permanentes da carta que permaneceu no campo.

## Sem especializações

Não há escolha de ramo no NV3, Capstone NV5 ou requisito de caminho igual. A progressão é linear para reduzir regras ocultas e deixar a leitura do protótipo mais direta.

## Segurança da transação

Antes de consumir a carta, o sistema valida ID, tipo e nível. Se o destino estiver inválido ou no nível máximo, a carta e o estado do Actor permanecem inalterados.

## Teste

`-EvolutionTest=Rules` valida Guerreiro até NV5, Campo até NV3 e a ausência de evolução para Suporte.
