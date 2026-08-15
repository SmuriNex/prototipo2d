# Card Data Schema V2

Uma carta V2 usa `combat_design_version: ModularV2`, raridade oficial, custo válido, `primary_role`, `secondary_role` opcional, `warrior_stats_v2` com os nove atributos e `action_v2` com uma única ação.

Campos obrigatórios da ação: `action_id`, `display_name`, `description`, `action_type`, `target_type`, `target_priority`, `base_value`, `range` e `action_rate_scale`. Status referenciam IDs do catálogo separado. Conteúdo V1 pode omitir todo o bloco e continua sendo carregado como legado.
