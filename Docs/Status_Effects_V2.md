# Status Effects V2

> [!note] CATÁLOGO TÉCNICO DO RUNTIME ATÉ A FASE 5
> Os valores abaixo documentam o runtime congelado e não balanceiam automaticamente o Gameplay V2. O catálogo conceitual canônico dos próximos passos está em [[Efeitos do Gameplay V2]]; divergências numéricas permanecem [[Pendências de Balanceamento|pendentes de balanceamento]].

| Efeito | Tipo | O que faz | Stack | Duração | Quem afeta |
|---|---|---|---|---:|---|
| Fortificado | Positivo | Ataque e Defesa temporários | Mais forte | 4s | Aliado/Próprio |
| Escudo | Positivo | Absorve dano antes da Vida | Intensidade, 5 | 6s | Aliado/Próprio |
| Acelerado | Positivo | Aumenta Velocidade de Ação | Mais forte | 4s | Aliado/Próprio |
| Ágil | Positivo | Aumenta Movimento | Mais forte | 4s | Aliado/Próprio |
| Regeneração | Positivo | Recupera Vida por pulso | Renova | 5s | Aliado/Próprio |
| Lentidão | Negativo | Reduz Movimento | Mais forte | 4s | Inimigo |
| Atordoamento | Negativo | Bloqueia movimento e ação | Renova | 1,5s | Inimigo |
| Provocado | Negativo | Força a fonte como alvo | Renova | 3s | Inimigo |
| Marcado | Negativo | Tag para prioridades/ações | Renova | 4s | Inimigo |
| Queimadura | Negativo | Dano periódico | Renova | 4s | Inimigo |
| Sangramento | Negativo | Dano quando o alvo age | Renova | 4s | Inimigo |
| Veneno | Negativo | Dano periódico acumulável | Intensidade, 5 | 6s | Inimigo |
| Cego | Negativo | Chance de ação ofensiva errar | Mais forte | 3s | Inimigo |

Cada definição declara duração, política de acúmulo, máximo de pilhas, magnitudes, intervalo e visual. Sangramento dispara após ações; Veneno e Queimadura usam pulsos; Cego pode fazer ações ofensivas errarem; Provocado força alvo enquanto a fonte for válida. Push e Pull são deslocamentos instantâneos, nunca status.
