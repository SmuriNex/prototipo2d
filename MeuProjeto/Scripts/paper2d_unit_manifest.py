"""Fonte única dos atlases de unidades usados pelo pipeline Paper2D.

O manifesto não importa `unreal`, para que possa ser verificado fora do Editor
antes de qualquer escrita em .uasset. Cada entrada descreve um atlas versionado
e imutável: mudanças artísticas devem criar uma nova versão de PNG/nome, nunca
substituir uma fonte existente silenciosamente.
"""

ATLAS_COLUMNS = 4
CELL_SIZE = 320


UNIT_ATLASES = (
    {
        "key": "Pharaoh",
        "folder": "Pharaoh",
        "texture_name": "T_Pharaoh_UnitAnimation",
        "source_relative": ("Pharaoh", "Units_Pharaoh_Animation_Isolated_V2.png"),
        "units": (
            "unit_base_soldier_pharaoh",
            "pharaoh_bastet_assassin",
            "pharaoh_medjay_guard",
            "pharaoh_nile_archer",
            "pharaoh_ra_priest",
            "pharaoh_desert_chariot",
        ),
        "idle_fps": 2.4,
        "walk_fps": 6.5,
    },
    {
        "key": "Steam",
        "folder": "Steam",
        "texture_name": "T_Steam_UnitAnimation_StyleLocked_V4",
        "source_relative": ("Steam", "Units_Steam_Animation_StyleLocked_V4.png"),
        "units": (
            "unit_base_soldier_steam",
            "steam_boiler_worker",
            "steam_key_guard",
            "steam_pressure_rifleman",
            "steam_coal_colossus",
            "steam_armored_welder",
        ),
        "idle_fps": 2.4,
        "walk_fps": 6.5,
    },
    {
        "key": "PharaohNew",
        "folder": "Pharaoh",
        "texture_name": "T_Pharaoh_NewWarriorAnimation",
        "source_relative": ("Pharaoh", "Units_Pharaoh_NewWarriors_Isolated_V2.png"),
        "units": (
            "pharaoh_sekhmet_warrior",
            "pharaoh_anubis_spear",
            "pharaoh_thoth_scribe",
            "pharaoh_khepri_scarab",
            "pharaoh_sobek_champion",
        ),
        "idle_fps": 2.4,
        "walk_fps": 6.5,
    },
    {
        "key": "SteamNew",
        "folder": "Steam",
        "texture_name": "T_Steam_NewWarriorAnimation",
        "source_relative": ("Steam", "Units_Steam_NewWarriors_Isolated_V2.png"),
        "units": (
            "steam_soot_saboteur",
            "steam_brass_automaton",
            "steam_tesla_engineer",
            "steam_rail_gunner",
            "steam_field_medic",
        ),
        "idle_fps": 2.4,
        "walk_fps": 6.5,
    },
    {
        "key": "RoundTable",
        "folder": "RoundTable",
        "texture_name": "T_RoundTable_UnitAnimation_StyleLocked_V3",
        "source_relative": (
            "RoundTable",
            "Units_RoundTable_Animation_StyleLocked_V3.png",
        ),
        "units": (
            "unit_round_table_base_soldier",
            "round_table_king_arthur",
            "round_table_sir_lancelot",
            "round_table_merlin",
            "round_table_sir_gawain",
            "round_table_sir_galahad",
        ),
        "idle_fps": 2.4,
        "walk_fps": 6.5,
    },
    {
        "key": "RoundTableNew",
        "folder": "RoundTable",
        "texture_name": "T_RoundTable_NewWarriorAnimation_StyleLocked_V3",
        "source_relative": (
            "RoundTable",
            "Units_RoundTable_NewWarriors_StyleLocked_V3.png",
        ),
        "units": (
            "round_table_sir_percival",
            "round_table_avalon_witch",
            "round_table_black_knight",
            "round_table_royal_archer",
            "round_table_table_guardian",
        ),
        "idle_fps": 2.4,
        "walk_fps": 6.5,
    },
    {
        "key": "PowerfulFamily",
        "folder": "PowerfulFamily",
        "texture_name": "T_PowerfulFamily_UnitAnimation_StyleLocked_V1",
        "source_relative": (
            "PowerfulFamily",
            "Units_PowerfulFamily_Animation_StyleLocked_V1.png",
        ),
        "units": (
            "unit_powerful_family_base_soldier",
            "powerful_family_don",
            "powerful_family_caporegime",
            "powerful_family_consigliere",
            "powerful_family_gunslinger",
            "powerful_family_bodyguard",
        ),
        "idle_fps": 2.4,
        "walk_fps": 6.5,
    },
    {
        "key": "PowerfulFamilyNew",
        "folder": "PowerfulFamily",
        "texture_name": "T_PowerfulFamily_NewWarriorAnimation_StyleLocked_V1",
        "source_relative": (
            "PowerfulFamily",
            "Units_PowerfulFamily_NewWarriors_StyleLocked_V1.png",
        ),
        "units": (
            "powerful_family_shotgunner",
            "powerful_family_infiltrator",
            "powerful_family_demolitionist",
            "powerful_family_underground_medic",
            "powerful_family_smuggler",
        ),
        "idle_fps": 2.4,
        "walk_fps": 6.5,
    },
)


# Fonte única dos Campos usados pelo catálogo visual. O retângulo de origem é
# derivado de ``columns``/``rows``; ``ids`` segue a mesma ordem do registro C++.
FIELD_ATLASES = (
    {
        "key": "Pharaoh",
        "source_relative": ("Fields_All_Isolated_V2.png",),
        "columns": 4,
        "rows": 2,
        "row": 0,
        "ids": (
            "pharaoh_locust_plague",
            "pharaoh_quicksand",
            "pharaoh_hieroglyph_pillar",
            "pharaoh_guardian_statue",
        ),
    },
    {
        "key": "Steam",
        "source_relative": ("Fields_All_Isolated_V2.png",),
        "columns": 4,
        "rows": 2,
        "row": 1,
        "ids": (
            "steam_tesla_tower",
            "steam_mortar",
            "steam_giant_electromagnet",
            "steam_rail_cannon",
        ),
    },
    {
        "key": "RoundTable",
        "source_relative": ("RoundTable", "Fields_RoundTable_StyleLocked_V4.png"),
        "columns": 4,
        "rows": 1,
        "row": 0,
        "ids": (
            "round_table_camelot_banner",
            "round_table_round_table",
            "round_table_avalon_mist",
            "round_table_excalibur_stone",
        ),
    },
    {
        "key": "PowerfulFamily",
        "source_relative": ("PowerfulFamily", "Fields_PowerfulFamily_StyleLocked_V1.png"),
        "columns": 4,
        "rows": 1,
        "row": 0,
        "ids": (
            "powerful_family_car_barricade",
            "powerful_family_speakeasy",
            "powerful_family_lookout_post",
            "powerful_family_explosives_depot",
        ),
    },
)


def iter_unit_ids():
    """Itera `folder, unit_id` exatamente como os slots C++ os referenciam."""
    for atlas in UNIT_ATLASES:
        for unit_id in atlas["units"]:
            yield atlas["folder"], unit_id


def get_expected_counts():
    unit_count = sum(len(atlas["units"]) for atlas in UNIT_ATLASES)
    return {
        "atlases": len(UNIT_ATLASES),
        "units": unit_count,
        "sprites": unit_count * ATLAS_COLUMNS,
        "flipbooks": unit_count * 2,
    }
