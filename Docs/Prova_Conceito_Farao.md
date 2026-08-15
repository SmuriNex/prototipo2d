# Prova de Conceito Visual — Terras do Faraó

## Objetivo

Validar a Bíblia Visual com uma facção completa antes de propagar o padrão. A entrega inicial não substitui assets runtime de forma automática: cada peça só entra depois de leitura no tabuleiro, validação técnica e captura de jogo.

## Arena de referência aprovada para prototipagem

`Content/Art/References/Pharaoh/Arena_Pharaoh_Concept_StyleLocked_V1.png`

Origem: geração interna por imagem, usada apenas como referência de produção. Ela atende à composição desejada: centro amplo e menos detalhado, bordas temáticas, água turquesa, arenito, detalhes dourados, ruínas e pirâmide-base integrada uma única vez.

Ainda não é asset runtime porque deve ser adaptada para a proporção do atlas de arena, conferida em 1280×720 e 1920×1080 e comparada com o peso visual das unidades.

## Elenco Faraó: intenção de silhueta

| Identidade | Papel visual | Leitura obrigatória |
| --- | --- | --- |
| Soldado da Base | infantaria leve | lança curta, escudo de arenito e linho simples |
| Bastet | assassina | duas lâminas curvas, corpo felino inclinado, faixas teal |
| Medjay | tanque | escudo torre, ombros largos, lâmina/lança curta |
| Sacerdote de Rá | suporte | cajado solar e disco ritual, manto sem parecer clone dos guardas |
| Arqueiro do Nilo | atirador | arco longo, aljava alta, silhueta esguia |
| Sekhmet | duelista | juba/ornamento solar, lâmina pesada e postura agressiva |
| Anúbis | caçador | máscara/cabeça ritual de chacal, lança e faixa funerária |
| Thoth | controle | cajado de escriba, tabuleta/runa e plumas geométricas |
| Khepri | proteção | escaravelho/placa dorsal, forma compacta e escudo circular |
| Sobek | bruiser | guerreiro de crocodilo, mandíbula e arma de impacto, não monstro genérico |
| Heka | mago de areia | braceletes rúnicos e tecido que desenha trajetória de magia |
| Amon | comandante | estandarte/autoridade e postura central, não "mago com cajado" |
| Guardiã do Túmulo | defensora | máscara funerária, bastão e pedestal/escudo ritual |
| Caçadora Escarlate | atiradora | besta/lança de arremesso, tecido vermelho e diagonal longa |
| Portador do Obelisco | anti-tanque | bloco/maça de pedra, silhueta alta e base pesada |
| Escorpião do Sol | assassino | pinças/lâminas assimétricas, cauda ornamental e movimento baixo |

## Próximo pacote de arte runtime

1. Dois atlases RGBA, 320×320 por célula: Soldado + 5 guerreiros e 10 guerreiros restantes.
2. Quatro poses por identidade: Idle A/B, Walk A/B; nenhuma célula compartilhada entre personagens.
3. Retrato e sprite extraídos da mesma região oficial.
4. Três VFX de prova: flecha, lâmina curva e magia solar; todos com origem, trajetória e impacto.
5. Capturas de carta, arrasto e combate antes de substituir aliases existentes.
