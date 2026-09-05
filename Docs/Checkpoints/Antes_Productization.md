# Checkpoint antes da productization

> [!warning] CHECKPOINT HISTÓRICO — BETA 2
> Baseline anterior preservada para rastreabilidade. Consulte [[Rework 2.5D]].

Data: 2026-08-09  
Commit de partida: `be396767c77e5431654a31ca05693c13deeecab4`  
Worktree antes da validação: limpo, sem arquivos modificados ou não rastreados.  
Editor durante o build: fechado; não havia sessão de Unreal Editor ou Live Coding em execução.

## Build de referência

Alvo: `MeuProjetoEditor Win64 Development` — Unreal Engine 5.7.  
Flags estruturais: `-NoUnity -NoPCH -WaitMutex -NoHotReloadFromIDE`.  
Resultado: **Succeeded** em 47,22 segundos.

Log preservado em `MeuProjeto/Saved/Logs/ProductizationBaseline/EditorBuild_NoUnity_NoPCH.log`.

## Regressões executadas antes de alterações

| Teste | Resultado observado |
|---|---|
| `-DataLoadTest` | sucesso — 62 cartas, 4 facções, 40 Guerreiros e 16 Campos ativos |
| `-FourFactionDataTest` | sucesso — 56 cartas ativas, 80 especializações descritas e 0 Suportes no pool |
| `-SpriteIntegrityTest` | sucesso legado — cobre somente 12 unidades/48 frames |
| `-SpriteFrameValidationTest` | sucesso — 44 unidades/176 frames/16 Campos |
| `-SpriteArtifactStressTest` | sucesso — 26 atores simultâneos e pool visual limitado a 64 efeitos |
| `-FieldVfxTest` | sucesso — 16 Campos e ativação real de efeitos |

Logs individuais: `MeuProjeto/Saved/Logs/ProductizationBaseline/`.

## Sistemas realmente existentes

- quatro facções selecionáveis: Terras do Faraó, Era do Vapor, Távola Redonda e Poderosa Família;
- pool ativo com 40 Guerreiros, 16 Campos e nenhum Suporte;
- combate automático, preparação, posicionamento, fusão, economia, evolução da Base e tabuleiros persistentes dos oito participantes;
- Conselho de Guerra ativo e Mercado de Guerra removido do fluxo;
- catálogo visual para 44 identidades de unidade, quatro frames por unidade e 16 Campos;
- telemetria local e resumo de combate já possuem uma primeira implementação;
- áudio procedural provisório por eventos, ainda sem mixagem e trilha de produto.

## Sistemas incompletos para productization

- validação semântica de sprites: os testes atuais não detectam fragmentos isolados nem perda de equipamento entre frames;
- folhas comparativas completas antes/depois e manifesto de hashes entre PNG, textura, sprites, flipbooks e IDs visuais;
- UX final da inspeção, seleção de alvo do Conselho e interação da Base integrada à arena;
- 80 especializações jogáveis, escolha no NV3, Capstones reais no NV5, persistência/fusão e decisões dos bots;
- menu principal, introdução de partida, tela final, estágios early/mid/late e onboarding;
- SaveGame, configurações completas, áudio/música de produto, gamepad/Steam Deck e integração Steam offline;
- simulação de balanceamento em larga escala, automação de shipping e documentação final.

## Divergências entre documentação e código

- `Docs/Evolucoes_Ramificadas.md` afirma explicitamente que não existem especializações ou Capstone, enquanto os dados atuais já descrevem 80 caminhos; eles ainda não constituem gameplay completo.
- `Docs/Guerreiros_Terras_do_Farao.md` e `Docs/Guerreiros_Era_do_Vapor.md` dizem que os Guerreiros podem ser especializados, mas a implementação de escolha/efeitos está desativada ou incompleta.
- `SpriteIntegrityTest` reporta sucesso validando apenas 12 unidades, apesar de o catálogo ativo possuir 44 identidades; `SpriteFrameValidationTest` cobre a contagem correta, mas não a continuidade semântica.
- o atlas `Fields_RoundTable_StyleLocked_V3.png` contém um fragmento vertical isolado entre o Estandarte de Camelot e a Mesa da Távola, porém os validadores existentes ainda passam.
- `Docs/Audio_Prototipo.md` documenta corretamente sons procedurais provisórios; eles não atendem ao contrato de áudio/música de produto.

## Regra para os próximos marcos

Nenhuma arte aprovada será sobrescrita. Correções visuais criarão fontes `StyleLocked` versionadas, acompanhadas de reprodução anterior, relatório semântico, reimportação explícita e evidência posterior no runtime.
