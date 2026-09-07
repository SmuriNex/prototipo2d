# Fase 7 — evidências visuais

## Autoridade atual — Prompt 3/4

Capturas produzidas em 06/09/2026 pelo runtime renderizado real de
`/Game/Core/L_Board25D_Prototype`, em `1600×900`, com HUD do jogo. O relatório
com os logs e limites está em `../Prompt3/EXECUCAO.md`.

| Evidência | Screenshot atual | Evidência validada pelo runtime |
|---|---|---|
| A — Doutrina | `Phase7_DoctrineSelection_20260906_204302.png` | tópico sorteado, duas Doutrinas autoritativas e seleção em dois cliques |
| B — Conselho I | `Phase7_Round4_20260906_144319.png` | rodada 4, dez opções únicas, oito vivos e ordem de escolha |
| C — aviso da Fratura | `Phase7_Round10_20260906_192651.png` | aviso na rodada 10 sem casas ativas |
| D — Fratura ativa | `Phase7_Round11_20260906_192950.png` | três casas individuais identificadas na rodada 11 |
| E — transferência | `Phase7_FractureBuff_20260906_193023.png` | entrada aplica, saída remove e outro Guerreiro recebe |
| F — bot | `Phase7_BotFracture_20260906_204327.png` | uma decisão estratégica ocupa casa própria sem destruir `Em Fila` |
| G — Conselho II | `Phase7_Round20_20260906_145758.png` | rodada 20 com a mesma força estrutural e dez opções únicas |
| H — Escudo Humano | `Phase7_HumanShield_Clean_20260906_212727.png` | 96,48 de Shield derivado de 900 de Vida e 34% de Defesa no runtime real |

## Inspeção visual atual

- A primeira captura da seleção mostrou `Legião` e `Retaguarda` sobrepostos; o
  espaçamento da roleta foi corrigido, compilado e a evidência A foi recapturada.
- Conselho I e II distinguem opções disponíveis, consumidas, sinergia e ordem.
- O aviso da rodada 10 e as casas ativas da rodada 11 são estados distintos.
- As casas exibem tipo e coordenada; ocupação e transferência permanecem legíveis.
- A evidência F foi recapturada depois da build atual.
- A evidência H foi recapturada até remover a mensagem residual da roleta e o
  tooltip acidental da Base; o painel final exibe `ESCUDO 96` e a fórmula foi
  confirmada pelo log `Visual_HumanShield_clean.log`.
- Nenhum problema visual bloqueante permaneceu no conjunto A–H. Texto secundário
  compacto em 1600×900 permanece como observação de polimento para a Fase 7.5.

## Autoridade atual — Prompt 4/4

Capturas produzidas em 06/09/2026 pelo runtime atual, em `1920×1080`, e
inspecionadas visualmente:

| Evidência | Screenshot | Validação |
|---|---|---|
| Menu | `Phase7_Menu.png` | quatro ações principais e entrada da partida local |
| Configurações | `Phase7_Settings.png` | abas Áudio/Gráficos/Idioma e controles nativos |
| Eliminação | `Phase7_Elimination.png` | colocação preservada e escolhas Assistir/Sair |
| Spectator | `Phase7_Spectator.png` | alvo vivo, troca de arenas, ranking e saída |
| Resultado isolado | `Phase7_Results.png` | campeão, ranking 1º–8º, dados reais suportados e histórico |
| Resultado E2E | `Phase7_E2E_Spectator_Result.png` | resultado produzido após 37 rodadas do loop normal acelerado |
| Jogar Novamente | `Phase7_PlayAgain_FactionSelection.png` | retorno limpo à seleção das quatro facções |

A primeira captura de eliminação revelou o widget comprimido no canto superior
esquerdo; a ancoragem fullscreen foi corrigida e a imagem foi substituída pela
recaptura aprovada. A fixture inicial de resultado também foi recusada por
inconsistência entre rodada e histórico e recapturada depois da correção.

Arquivos de 30/08/2026 permanecem nesta pasta apenas como histórico das entregas
7A/7B e não substituem as evidências atuais acima.
