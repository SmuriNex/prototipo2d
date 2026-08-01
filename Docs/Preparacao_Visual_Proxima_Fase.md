# Preparação visual para a próxima fase

## Contrato já criado

`FNSVisualAssetSlots` aceita referências suaves para sprite, flipbooks Idle/Walk/Attack/Hit/Death, ícones, materiais de ataque/impacto, aura e marca de Campeão. A ausência de um asset usa o fallback atual sem quebrar gameplay.

`FNSVisualGameplayEvent` cobre orientação, movimento, ataque, dano, cura, morte, evolução, buffs, sinergias, Campeão, reposicionamento, área e seleção. Regras emitem eventos; apresentação decide como mostrá-los.

## Direção de arte

As arenas V3 usam a mesma linguagem dos bonecos: contorno escuro firme, formas largas, paleta curta, sombra em poucos níveis e quase nenhuma microtextura. Os V2 foram preservados para comparação.

Personagens futuros devem manter silhueta simples e separação modular de cabeça, tronco, braços e arma. Evitar detalhes pequenos, iluminação pintada complexa ou volumes que dificultem espelhar e animar.

## Próximo passo recomendado

Importar um único Guerreiro piloto com cinco flipbooks e validar pivô, escala, direção automática e eventos antes de produzir o restante da Facção. Nenhuma regra de gameplay precisa mudar para essa troca.

