# Decks

Esta nota é o índice oficial dos decks jogáveis. O jogador escolhe um deles antes da partida; a escolha define a Base, as cartas e a futura direção visual do exército.

## Decks disponíveis

| Deck | Base | Identidade | Documento |
|---|---|---|---|
| Terras do Faraó | Pirâmide Incompleta | velocidade, magia, cura e controle espacial | [[Terras do Faraó]] |
| Era do Vapor | Casa de Máquinas | armadura, pressão, dano contínuo e artilharia | [[Era do Vapor]] |

## Composição provisória comum

Cada deck de teste possui **102 cartas**:

- 5 Guerreiros diferentes, com 16 cópias de cada: 80 cartas. Isso permite fusões até o nível 5.
- 3 Suportes diferentes, com 2 cópias de cada: 6 cartas. Suportes não evoluem.
- 4 Campos diferentes, com 4 cópias de cada: 16 cartas. Campos evoluem no máximo até o nível 3.
- Mão inicial: 5 cartas, garantindo 3 Guerreiros (incluindo um par idêntico), 1 Suporte e 1 Campo.

## Regras de evolução

- Duas cartas idênticas do mesmo nível formam uma carta do nível seguinte.
- Guerreiro: nível máximo 5; pode ser fundido na mão ou arrastando uma cópia sobre a unidade no campo.
- Campo: nível máximo 3; por enquanto a fusão carta-sobre-carta funciona na mão, e a ativação no tabuleiro será implementada junto dos efeitos de Campo.
- Suporte: não evolui.
- A fusão não cobra Ouro adicional. O custo é pago somente ao posicionar uma unidade pela primeira vez.
- A evolução da Base está adiada e não faz parte deste sistema.

## Estado atual

- Tela de escolha e início da partida com o deck selecionado: implementados.
- Guerreiros podem ser posicionados, evoluídos e participam do auto-combate.
- Suporte e Campo aparecem obrigatoriamente na mão inicial.
- Os efeitos ativos de Suportes e Campos permanecem como próxima camada de gameplay.

Ver também: [[tipos de cartas]], [[unidades e posicionamento]] e [[loop da partida]].
