# Combat Rework V2

O V2 é uma camada modular e orientada a dados. Cada Guerreiro V2 possui nove atributos, um papel principal, papel secundário opcional e exatamente uma ação. O `ANSBoardUnit` encaminha somente unidades `ModularV2` ao novo loop; todo conteúdo atual continua em `LegacyV1` até migração explícita.

Fluxo: adquirir alvo conforme a ação, aproximar-se até o alcance, respeitar Stun/Taunt/Blind, executar uma ação, resolver crítico/Defesa/roubo de vida, aplicar status ou deslocamento e iniciar recarga por Velocidade de Ação. Não existem Mana, Poder ou Tenacidade.

Dados globais ficam em `gameplay_balance.json`; status ficam exclusivamente em `Content/Data/Combat/status_effects.json`. Fixtures de teste nunca entram nos manifests de facção.
