# Unidades e posicionamento

> [!note] RUNTIME 2.5D + CONTRATO DA PRÓXIMA FASE
> `BoardPosition` e o grid lógico continuam autoritativos. Loop/economia/merge de 7A + 7B estão implementados tecnicamente; scouting, conteúdo da Fratura e demais contratos de 7C–7H continuam pendentes. Consulte [[Docs/Rework25D/Arquitetura 2.5D|Arquitetura 2.5D]] e [[Docs/Rework25D/Phase7/Phase 7 - Overview|Fase 7]].

## Nomenclatura

- **Guerreiros:** cards/unidades compráveis, posicionáveis e evoluíveis até NV4.
- **Soldados normais:** unidades automáticas ligadas à Base, cuja progressão vai de Base NV1 a NV5.

Não use “Soldado” como sinônimo genérico de Guerreiro.

## Tabuleiro e movimento

- cada lado possui grid lógico para posicionamento;
- a Base fica fora das casas de Guerreiro;
- áreas reservadas a Soldados normais nunca são elegíveis para Fratura Dimensional;
- Guerreiros podem ser reposicionados durante a Preparação, inclusive nos 5 segundos finais após revelar o adversário;
- em `0`, o board trava e o combate começa;
- scouting é somente leitura e pode ocorrer na Preparação ou no Combate;
- `Push`, `Pull`, `Charge` e `Jump` devem respeitar limites lógicos da arena, sem depender da geometria visual.

## Implantação e evolução

- arrastar um Guerreiro para posição válida cobra somente a dívida de implantação ainda não paga;
- nível máximo do Guerreiro: NV4 (`1 / 2 / 4 / 8` cópias equivalentes);
- merge de unidades cujo custo de implantação já foi quitado não cobra o mesmo valor outra vez;
- merge realizado totalmente na mão preserva o custo equivalente ainda devido ao entrar no campo.

## Base e Soldados normais

A Base mantém NV1–NV5, começando com 5 Soldados normais e chegando a 9 no NV5. Quantidade e força seguem [[Docs/Rework25D/Phase7/Phase 7B - Economia Cartas Base|Fase 7B]]. As Doutrinas `Mais Soldados` e `Mais Poder` modificam exclusivamente essa progressão automática, conforme [[Docs/Rework25D/Phase7/Phase 7E - Eventos Macro|Fase 7E]].

O backend visual atual continua `PrototypePrimitive3D`; a direção futura integra visualmente o grid ao cenário fullscreen sem remover sua autoridade lógica.
