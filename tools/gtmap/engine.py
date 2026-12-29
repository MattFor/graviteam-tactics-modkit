"""What the names in loader/build.h mean: which object a field belongs to, and what the pointers in it point to.

A class is a name that the engine registers (i_techn), one that the compiler left (h_text), or one of ours for a
structure without a name (weapon). "vt:X" is the table of virtual functions of X, "*X" an array of pointers to X.
"""

import runpy

LIBRARIES = [
	"adv_physic",
	"adv_game",
	"adv_interf",
	"adv_opgame",
	"basic_game",
	"basic_render",
	"basic_input",
	"basic_physic",
	"base_shell",
	"base_main",
	"adv_render",
	"adv_qbattle",
]

# What each class is part of. The rules in chain() cover the names of the engine.
PARENT = {"i_techn": "unit", "i_human": "unit", "unit": "object", "hweapon": "weapon"}

# The start of a name, or a whole one -> its class. The longest that fits counts.
PREFIX = {
	'techn_vt_': 'vt:i_techn',
	'human_vt_': 'vt:i_human',
	'unit_vt_': 'vt:unit',
	'objman_vt_': 'vt:i_objman',
	'user_vt_': 'vt:i_user',
	'select_vt_': 'vt:i_select',
	'weapons_vt_': 'vt:i_weapons',
	'nodes_vt_': 'vt:i_gobjects',
	'effects_vt_': 'vt:i_partsys',
	'sightman_vt_': 'vt:i_sightman',
	'coldet_vt_': 'vt:i_coldet',
	'texts_vt_': 'vt:h_text',
	'animch_vt_': 'vt:i_animch',
	'intereff_vt_': 'vt:i_intereff',
	'gamespec_vt_': 'vt:i_gamespec',
	'gamecam_vt_': 'vt:i_gamecam',
	'font_vt_': 'vt:i_simplefont',
	'lines_vt_': 'vt:i_lines2d',
	'landbase_vt_': 'vt:i_landbase',
	'techn_': 'i_techn',
	'human_': 'i_human',
	'unit_': 'unit',
	'objman_': 'i_objman',
	'object_': 'object',
	'select_': 'i_select',
	'gamespec_': 'i_gamespec',
	'shell_def_': 'shell_def',
	'shell_': 'shell',
	'weapon_def_': 'weapon_def',
	'weapon_': 'weapon',
	'head_': 'head',
	'place_': 'place',
	'motion_step_': 'motion_step',
	'motion_': 'motion',
	'parts_node_': 'parts_node',
	'part_': 'part',
	'flame_': 'flame',
	'wheel_': 'wheel',
	'track_': 'track',
	'sight_type_': 'sight_type',
	'sight_group_': 'sight_group',
	'sight_': 'sight',
	'weatherman_': 'i_weatherman',
	'body_': 'body',
	'shellphys_': 'i_shellphys',
	'flying_': 'flying',
	'visman_': 'i_visman',
	'record_': 'record',
	'intereff_': 'i_intereff',
	'mapeff_': 'i_mapeff',
	'gamecam_': 'i_gamecam',
	'plane_': 'plane',
	'link_': 'link',
	'message_': 'h_message',
	'setinput_': 'h_mes_setinput',
	'winmes_': 'h_mes_winmes',
}

# The size of a structure -> the structure.
SIZES = {
	'techn_weapon_size': 'weapon',
	'human_weapon_size': 'hweapon',
	'shell_size': 'shell',
	'head_size': 'head',
	'place_size': 'place',
	'motion_size': 'motion',
	'motion_step_size': 'motion_step',
	'part_size': 'part',
	'flame_size': 'flame',
	'wheel_size': 'wheel',
	'track_size': 'track',
	'sight_size': 'sight',
	'sight_group_size': 'sight_group',
	'flying_size': 'flying',
	'record_size': 'record',
}

# (class, field or offset) -> what it points to.
POINTEE = {
	('i_techn', 'techn_weapons'): 'weapon',
	('i_techn', 'techn_shells'): 'shell',
	('i_techn', 'techn_heads'): 'head',
	('i_techn', 'techn_places'): 'place',
	('i_techn', 'techn_sights'): 'sight',
	('i_techn', 'techn_sight_groups'): 'sight_group',
	('i_techn', 'techn_wheels'): 'wheel',
	('i_techn', 'techn_tracks'): 'track',
	('i_techn', 'techn_motions'): 'motion',
	('i_techn', 'techn_flames'): 'flame',
	('i_techn', 'techn_parts_map'): 'parts_node',
	('parts_node', 'parts_node_parts'): 'part',
	('i_human', 'human_weapons'): 'hweapon',
	('i_human', 'human_shells'): 'shell',
	('i_human', 'human_target'): 'unit',
	('i_human', 'human_vehicle'): 'i_techn',
	('weapon', 'weapon_def'): 'weapon_def',
	('weapon', 'weapon_target'): 'unit',
	('shell', 'shell_def'): 'shell_def',
	('head', 'head_weapons'): '*weapon',
	('place', 'place_weapons'): '*weapon',
	('place', 'place_soldier'): 'i_human',
	('motion', 'motion_steps'): 'motion_step',
	('i_visman', 'visman_records'): 'record',
	('record', 'record_unit'): 'unit',
	('i_shellphys', 'shellphys_shells'): 'flying',
	('flying', 'flying_shooter'): 'unit',
	('i_select', 'select_current'): 'unit',
	('i_gamecam', 'gamecam_target'): 'unit',
	('object', 'object_links'): 'link',
	('object', 'object_handlers'): '*handler',
	('object', 'object_handler_names'): '*char',
	('i_objman', 'objman_objects'): '*object',
	('body', 'body_unit'): 'unit',
	('wheel', 'wheel_track'): 'track',
	('parts_node', 0): 'parts_node',
	('parts_node', 8): 'parts_node',
	('parts_node', 16): 'parts_node',
}

# A function that fills a structure of its caller -> (register, offset, class of the pointer there).
OUTPUTS = {'coldet_vt_ray': (8, 0x60, 'body')}

# A virtual function -> what it returns.
RETURNS = {'sightman_vt_type': 'sight_type', 'unit_vt_vehicle': 'i_techn', 'objman_vt_texts': 'h_text'}

# A function -> its arguments.
PARAMS = {
	'techn_fire_round': {0: 'i_techn', 1: 'weapon'},
	'techn_fire_burst': {0: 'i_techn', 1: 'weapon', 3: 'unit'},
	'techn_carry': {0: 'i_techn'},
	'techn_fire_end': {0: 'i_techn'},
	'techn_take_hits': {0: 'i_techn'},
	'human_launch': {0: 'i_human'},
	'human_set_busy': {0: 'i_human'},
	'human_set_target': {0: 'i_human', 1: 'unit'},
	'human_reload': {0: 'i_human'},
	'human_muzzle': {0: 'i_human'},
	'plane_steer_call': {0: 'i_techn', 1: 'plane'},
	'techn_drive_calls': {0: 'i_techn'},
	'human_think_calls': {0: 'i_human'},
	'human_attack_call': {0: 'i_human'},
	'helicopter_call': {0: 'i_techn'},
	'input_key': {0: 'i_input'},
	'input_button': {0: 'i_input'},
}

# The library of each address.
ADDRESS = {
	'objman_global': 'base_shell',
	'input_key': 'basic_input',
	'input_button': 'basic_input',
	'gamecam_clear_call': 'basic_game',
	**dict.fromkeys(
		[
			'map_edge',
			'techn_turn',
			'techn_multiply',
			'techn_carry',
			'techn_vtable',
			'techn_pillbox_call',
			'techn_drive_calls',
			'plane_steer_call',
			'helicopter_call',
			'human_think_calls',
			'human_attack_call',
			'techn_fire_round',
			'techn_fire_burst',
			'physic_weapons',
			'model_nodes',
			'techn_fire_end',
			'effects',
			'techn_take_hits',
			'human_launch',
			'human_animations',
			'human_vtable',
			'human_set_busy',
			'human_set_target',
			'human_reload',
			'human_muzzle',
			'part_turret',
			'part_gun_mechanism',
			'part_battery',
			'part_ammo',
			'part_engine',
			'part_engine2',
			'part_fuel',
			'part_radio',
			'part_transmission',
			'part_weapon',
			'part_sight',
			'part_autoloader',
			'helicopter_avoid',
		],
		'adv_physic',
	),
}

# The places that are one instruction, not a function or a variable.
SITES = {"techn_pillbox_call", "gamecam_clear_call"}


def class_of(name):
	fits = [p for p in PREFIX if name.startswith(p)]
	return PREFIX[max(fits, key=len)] if fits and name not in ADDRESS else None


def extend(spec):
	"""Adds what a mod says about its own places: a Python file with some of the names above."""
	for name, value in runpy.run_path(str(spec)).items():
		if name.isupper():
			known = globals()[name]
			known.extend(v for v in value if v not in known) if isinstance(known, list) else known.update(value)
