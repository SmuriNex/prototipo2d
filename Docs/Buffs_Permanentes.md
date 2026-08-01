# Buffs permanentes da partida

## Regra de autoridade

Todo efeito permanente pertence à instância alvo, identificada por `FGuid InstanceId`, e não ao slot do tabuleiro nem ao nome da carta. `FNSBuffInstance` registra origem, instância de origem, alvo, persistência, modificadores, regra de acúmulo e identificadores visuais futuros.

`ENSBuffPersistence` separa efeitos de Combate, Rodada e Partida. Somente `PermanentMatch` entra em `PermanentBuffs` de `FNSCardInstance`, `ANSBoardUnit`, `ANSBoardField` e dos snapshots persistentes.

## Estatística resolvida

Interface e combate consultam `FNSResolvedUnitStats` ou `FNSResolvedFieldStats`. Esses valores já incluem nível, Campeão, buffs permanentes, efeitos temporários e sinergias aplicáveis. A UI não recalcula regras.

Fluxo: carta de Suporte cria o buff com `SourceInstanceId` → alvo aplica → registro implantado sincroniza → snapshot copia → Actor reconstruído restaura → evolução e nova Preparação preservam.

Venda ou destruição definitiva da instância remove seu registro e, portanto, seus buffs. Reposicionar não troca `InstanceId`.

## Extensão segura

- Criar novos modificadores em `FNSBuffModifiers`, sem gravar diretamente nos atributos-base.
- Informar nome, descrição, origem e tooltip para inspeção.
- Emitir evento visual; não iniciar VFX dentro da regra de atributo.
- Definir explicitamente persistência e regra de acúmulo.

