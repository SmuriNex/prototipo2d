---
tags:
  - dimensional-collision
  - rework25d
---

# Arquitetura 2.5D

[[Rework 2.5D|← Página central]]

## Direção canônica

```text
GAMEPLAY LÓGICO NO BOARD/GRID
            ↓
CAMADA DE REPRESENTAÇÃO
            ↓
APRESENTAÇÃO 2.5D EM MUNDO 3D
```

O gameplay continua baseado em células, regras e decisões de auto-battler. O mundo 3D é sua apresentação espacial. Não há objetivo de converter o projeto em ação 3D livre.

## Backends visuais

| Backend | Estado | Função |
| --- | --- | --- |
| `Legacy2D` | Preservado | representação da Beta 2 e regressões históricas |
| `PrototypePrimitive3D` | Atual | apresentação funcional do protótipo 2.5D |
| `FinalCharacter3D` | Futuro | personagens finais, após gameplay e estabilização |

Regras arquiteturais:

- gameplay não depende do backend visual;
- `VisualId` permanece como identidade estável;
- a representação pode ser trocada sem redefinir as regras da unidade;
- `PrototypePrimitive3D` não é arte final.

## Mapas

| Caminho | Uso |
| --- | --- |
| `/Game/Core/L_Board2D` | mapa legado da Beta 2 / `Legacy2D` |
| `/Game/Core/L_Board25D_Prototype` | mapa atual de desenvolvimento do Rework 2.5D |

## Arena, câmera e HUD

- o mundo ocupa a viewport inteira;
- a câmera é fixa/inclinada para leitura 2.5D;
- o HUD é um overlay sobre a arena, não um contêiner que coloca o board dentro de um painel;
- Standings ficam à esquerda;
- cartas e controles ficam nas bordas;
- o centro é preservado para posicionamento e combate.

## Board Space para World Space

`BoardPosition` continua sendo a posição lógica 2D e autoritativa.

```text
Board Space
    ↓
Mapper
    ↓
World Space
```

Já foram desenvolvidos e validados no espaço 2.5D:

- picking e hover;
- snap e drag/drop;
- ocupação de células;
- formação espacial dos Soldados;
- merge e venda;
- scouting;
- mirror de atacante/defensor;
- interação espacial.

## Combat Dummies e Soldados

Durante a fase funcional, Guerreiros e Soldados usam primitives 3D, principalmente cilindros e formas simples. Esses placeholders precisam diferenciar facção, função e personagem quando necessário, além de suportar seleção, combate e testes.

Soldados:

- são primitives em formação espacial organizada;
- não são sprites minúsculos empilhados no protótipo 2.5D;
- mantêm escala visual coerente com os Guerreiros;
- continuam sujeitos ao estado de gameplay autoritativo.

## Combate validado na Fase 5

O novo espaço já apresenta targeting, melee, ranged, alcance lógico convertido para mundo, movimento, facing, projéteis placeholder, dano, cura, Escudo, status, push/pull, morte, cleanup e retorno à Preparação.

Projéteis e efeitos atuais são evidência funcional, não arte final. Detalhes de implementação e testes permanecem em [[Phase5_Combat25D]].

## Arte futura

A arte 2D existente é `Legacy2D`. A direção futura é 3D estilizado com leitura 2.5D, mantendo consistência artística global. Estilo final, polycount, shader, base mesh e skeleton permanecem deliberadamente não definidos até a fase de arte.
