---
aliases:
  - Efeitos V2
tags:
  - dimensional-collision
  - rework25d
  - gameplay-v2
---

# Efeitos do Gameplay V2

[[Gameplay V2|← Gameplay V2]] · [[Pendências de Balanceamento]]

> [!note] Catálogo conceitual + infraestrutura implementada
> Esta nota registra os efeitos aprovados ou planejados usados pelo design V2. A Fase 6C não acrescenta status individuais do roster; ela implementa a camada genérica necessária para os quatro poderes sem substituir o catálogo técnico da Fase 5. Build, testes, runtime automatizado e validação visual dessa infraestrutura passaram; o checkpoint pós-6D encerrou formalmente a fase.

> [!success] FASE 6D-1 — EFEITOS DA PODEROSA FAMÍLIA IMPLEMENTADOS
> Os dez especiais da Poderosa Família reutilizam Escudo, Provocação/Taunt e `Marked`, além de movimento forçado, modificadores temporários nomeados de atributos/Mana e bônus temporário de Gold efetivo para Fortuna.

> [!success] FASE 6D-2 — EFEITOS DA TÁVOLA REDONDA IMPLEMENTADOS
> Os dez especiais da Távola reutilizam cura, Escudo, Sangramento, Veneno, Cegueira, Provocação/Taunt, Lentidão de Movimento, Lentidão de Ataque, buffs de Velocidade de Ataque/Crítico e Invisibilidade.

> [!success] FASE 6D-3 — EFEITOS DA ERA DO VAPOR IMPLEMENTADOS
> Os dez especiais Steam reutilizam dano/área, Queimadura, Push, Atordoamento, Cegueira, cura e buffs temporários; acrescentam Vulnerável e Imunidade ao catálogo genérico e `NonRosterSummon` à arquitetura de entidades de combate.

> [!success] FASE 6D-4 — EFEITOS DE TERRAS DO FARAÓ IMPLEMENTADOS
> Os dez especiais Faraó reutilizam dano, movimento de salto, Sangramento, Veneno, Queimadura, Cegueira, Regeneração, Roubo de Vida, Escudo e Provocação. Bastet usa guard de visitados; Embalsamador mantém três camadas independentes; Hórus e Sentinela possuem sustain distinto.

## Camadas técnicas implementadas na Fase 6C

```text
Base Stat
+ Permanent Progression
+ Temporary Buff / Synergy
+ Status Modifier
+ named Gameplay V2 Faction Power Modifier
= Effective Stat
```

`FNSGameplayV2StatModifier` representa uma camada substituível com:

- multiplicadores de Vida máxima, Ataque, Velocidade de Ataque, Movimento e Dano Crítico;
- bônus aditivos de Defesa, Alcance, Chance de Crítico e Roubo de Vida.

As camadas são guardadas por `SourceId`, resolvidas em ordem lexical estável e combinadas somente na leitura de atributos efetivos. Ao aplicar, recalcular ou remover uma fonte:

- os atributos base e a progressão permanente não são sobrescritos;
- a mesma fonte substitui seu valor anterior em vez de empilhar outra cópia;
- a proporção de Vida é preservada quando a Vida máxima muda;
- o fim do combate/reset remove fontes temporárias antes da rodada seguinte.

As fontes globais dos quatro poderes implementadas na Fase 6C são:

| Fonte | Forma atual |
| --- | --- |
| Pressão | `FNSGameplayV2SpecialPowerContext`; não altera stat base |
| Eternidade | camada nomeada no receptor da Alma |
| Igualdade | camada nomeada nas demais unidades elegíveis |
| Fortuna | camada nomeada nas unidades elegíveis da Poderosa Família |

A 6D-1 acrescenta fontes temporárias nomeadas da **Ordem do Chefe** para fortalecimento de atributos e multiplicação da geração de Mana, além do bônus temporário do Contabile usado somente em `EffectiveGoldForFortune`. `Marked`, Escudo e Provocação/Taunt permanecem no componente autoritativo de status; não são duplicados como camadas de stat.

A 6D-2 amplia o mesmo componente genérico com Lentidão de Ataque e Invisibilidade. Enquanto invisível, Mernw não é elegível como alvo inimigo, invalida referências inimigas atuais sem sair do board ou morrer e volta a ser elegível após a duração. A aparência espectral/ciano é somente feedback do `PrototypePrimitive3D`, não arte final.

> [!warning] PROTOTYPE_TUNING / NOT_FINAL_BALANCE
> Eternidade usar Defesa, Fortuna usar Ataque e Igualdade compartilhar `15%` são escolhas temporárias para validar as camadas. **NÃO SÃO BALANCEAMENTO FINAL** nem restringem os poderes a esses efeitos.

## Validação automatizada das camadas

As suítes de Eternidade (`29` checks), Igualdade (`34`), Fortuna (`18`) e integração (`47`) cobriram aplicação, substituição, remoção, isolamento, preservação do atributo base e cleanup das fontes nomeadas. Pressão foi validada separadamente (`28` checks) pelo contexto genérico entregue ao especial, sem criar uma camada de atributo.

O conjunto completo encerrou com **8/8 suítes da Fase 6C, 245 checks e 0 marcador de falha** no mapa `/Game/Core/L_Board25D_Prototype`. Evidência final: `TestLogs/Rework25D/Phase6C/20260823-2240-final-verification/`.

A validação visual runtime também foi concluída. As capturas de Eternidade, Igualdade e Fortuna mostram as camadas aplicadas; a captura de Pressão mostra o recurso e o receptor, enquanto o especial continua usando contexto em vez de modificar atributo. Evidências: `TestLogs/Rework25D/Phase6C/20260823-visual-final/` e `MeuProjeto/Saved/TestLogs/Phase6CVisual/`.

Esses resultados comprovam a infraestrutura e sua leitura no runtime, não transformam feedback de protótipo em apresentação final e não fecham o tuning. O aceite pós-6D registra o encerramento da fase, não a aprovação de números finais.

## Relação com o catálogo da Fase 5

Escudo, cura, dano, status, Provocação, Push e Pull continuam resolvidos pelos sistemas de combate já existentes. A Fase 6C reutiliza dano/cura para os especiais genéricos e eventos de dano/morte para os poderes. Ela não promove automaticamente todos os efeitos conceituais abaixo a implementações completas do Gameplay V2.

A Fase 6D-1 promove somente as combinações explicitamente usadas pela Poderosa Família:

- `Marked`: aplicado por Esattore, Rato do Beco e Consigliere; lido por Executor da Família e Provenzano;
- Escudo + Provocação/Taunt: Proteção Particular do Guarda Roedor;
- fração ignorada de Defesa: Presas do Chefe do Capo dei Capi;
- fortalecimento temporário + Aceleração de Mana nomeada: Ordem do Chefe do Don Rato;
- Investida, Push e Salto: Rato do Beco e Executor;
- bônus temporário não gastável de `EffectiveGoldForFortune`: Lavagem Estratégica do Contabile.

`Marked` reutiliza o status autoritativo existente, tem uma única instância com refresh de duração, expira pelo clock do componente e é removido no cleanup. Não existe um `FamilyMark` paralelo.

A Fase 6D-2 promove para a Távola as combinações explicitamente descritas no roster: Sangramento de Lancelot/Tristão, Veneno de Pellinore, Cegueira e Aceleração de Mana de Merlin, cura/Escudo da Dama do Lago, lentidões de Ector, Provocação sem dano de Kay, buffs ofensivos de Gareth e Invisibilidade de Mernw. Não existem variantes paralelas desses status por facção.

## Positivos

| Efeito | Uso conceitual |
| --- | --- |
| Escudo | absorção/proteção temporária |
| Regeneração | recuperação de Vida ao longo do tempo |
| Fortificado | fortalecimento defensivo/ofensivo conforme especificação futura |
| Acelerado | aceleração temporária |
| Aceleração de Mana | aumento da geração de Mana |
| Cura | recuperação de Vida |
| Roubo de Vida | converte parte do dano válido em Vida |
| Crítico aumentado | aumenta Chance de Crítico |
| Dano aumentado | aumenta dano |
| Defesa aumentada | aumenta Defesa |
| Velocidade aumentada | aumenta velocidade aplicável |
| Imunidade | impede efeitos conforme contrato futuro |
| Invisibilidade | impede a unidade de ser escolhida como alvo durante o efeito |

## Negativos

| Efeito | Uso conceitual |
| --- | --- |
| Sangramento | dano periódico |
| Veneno | dano periódico |
| Queimadura | dano periódico |
| Marcado | sinaliza alvo para interações específicas |
| Atordoamento | bloqueia ações conforme contrato futuro |
| Cegueira | prejudica ataques/targeting conforme contrato futuro |
| Lentidão de Movimento | reduz deslocamento |
| Lentidão de Ataque | reduz ritmo de ataque |
| Quebra de Defesa | reduz/ignora Defesa conforme especificação |
| Vulnerável | amplia a vulnerabilidade do alvo conforme especificação |

## Controle e movimento

| Efeito | Uso conceitual |
| --- | --- |
| Provocação | força ou prioriza a fonte como alvo |
| Push | empurra |
| Pull | puxa |
| Investida | deslocamento ofensivo direcionado |
| Salto | reposicionamento rápido até um alvo/posição válida |

## Regra numérica

Dano, duração, stacks, intensidade, chance, distância, área, cura, Escudo, Roubo de Vida e qualquer interação numérica não explicitamente fechada estão **PENDENTES DE BALANCEAMENTO**.

Os valores temporários usados pela infraestrutura da Fase 6C e pelos cards de 6D-1/2/3/4 estão inventariados em [[Sistema de Mana]], [[Poderes de Facção]], [[Poderosa Família V2]], [[Távola Redonda V2]], [[Era do Vapor V2]], [[Terras do Faraó V2]] e [[Pendências de Balanceamento]], sempre como `PROTOTYPE_TUNING / NOT_FINAL_BALANCE`. As fontes runtime são os quatro arquivos `*_cards.json` das facções.

## Limite de conteúdo

Os efeitos concretos dos 40 especiais estão conectados nas **Fases 6D-1, 6D-2, 6D-3 e 6D-4 concluídas**. A Fase 6D está encerrada; o tuning continua pendente e explicitamente separado do aceite funcional.

A apresentação atual continua funcional: `PrototypePrimitive3D`, VFX de protótipo, markers e UI/debug. Ela não produz modelos, VFX ou UI finais. Dano, duração, porcentagem, intensidade, área, distância e demais números não explicitamente fechados permanecem `PROTOTYPE_TUNING / NOT_FINAL_BALANCE`.

Validação específica: `PowerfulFamilyV2Test` passou com `222` checks; o Milestone B comprovou três produtores, dois consumidores e alvo `Marked` no runtime `/Game/Core/L_Board25D_Prototype`. Evidências: `TestLogs/Rework25D/Phase6D1/20260824-audit-fixes/`, `TestLogs/Rework25D/Phase6D1/20260824-visual-final/B_MarkedChain.log` e `TestLogs/Rework25D/Phase6D1/B_MarkedChain.png`.

Validação específica da Távola: `RoundTableV2Test` passou com `218` checks; os milestones B–E comprovam multi-hit, Sangramento, Cegueira, Aceleração de Mana, Igualdade, Invisibilidade/retarget e combate completo. Evidências em `TestLogs/Rework25D/Phase6D2/`.

Validação específica Steam: `SteamV2Test` passou com `207` checks; os milestones B–F comprovam corrente limitada, carga/Imunidade, exatamente dois summons legíveis, Pressão aplicada ao especial real e combate com os dez especiais. Evidências em `TestLogs/Rework25D/Phase6D3/`.
