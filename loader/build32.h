// Every address and offset of the 32-bit engine: Steel Armor: Blaze of War, GRAVITECH2 5.81 of September 2015.
#pragma once

#include <cstdint>
#include <cstring>

namespace build
{
	inline constexpr uintptr_t todo = 0xffff0000; // not found yet
	inline constexpr uintptr_t none = 0xfff00000; // this engine has no such field: at() reads 0 there and forgets what is written

	// what only this engine has, or has in another form: see inner.cpp
	inline constexpr uintptr_t techn_fights       = 0x1582;  // u8: a fit crew is aboard
	inline constexpr uintptr_t techn_players_head = 0x8a8;   // u32: the head that the player moves, or ~0
	inline constexpr uintptr_t techn_model        = 0xd08;   // u32: its number in i_gobjects
	inline constexpr uintptr_t wheel_steers       = 0x26c;   // u8
	inline constexpr uintptr_t group_sights       = 0x40;    // sight[]
	inline constexpr uintptr_t shell_def_barrel   = 0xa8;    // float: the barrel, in calibres, that shell_def_speeds are for
	inline constexpr uintptr_t weapon_def_barrel  = 0x8c;    // float: the barrel of this weapon
	inline constexpr uintptr_t human_vt_is_player = 0x390;   // u8 (): the player works at his place
	inline constexpr uintptr_t human_fear         = 0x870;   // float[4]: the step works the suppression out from it
	inline constexpr uintptr_t human_panic        = 0x18ce;  // u8
	inline constexpr uintptr_t record_visible     = 0x6e;    // u8: seen and identified
	inline constexpr uintptr_t record_known       = 0x50;    // float, more than 0: in the list of spotted units
	inline constexpr uintptr_t record_lost        = 0x54;    // float seconds since he was lost, up to 10, else -1
	inline constexpr uintptr_t intereff_waits     = 0x791;   // u8: the battle waits for the start
	inline constexpr uintptr_t intereff_truce     = 0x6e8;   // u32: 0 while it asks for a truce
	inline constexpr uintptr_t cocpits_vt_outside = 0x1c4;   // u8 (): the view from outside, which the game has on F3
	inline constexpr uintptr_t cocpits_vt_go_out  = 0x1c0;   // void ( u8 )
	inline constexpr uintptr_t shell_flight_time  = 0x75120; // ecx weapon def, edi shell def, stack: speed, drop, flat, up, drag, u8 high arc; seconds in xmm0
	inline constexpr uintptr_t animch_items       = 0xe0;    // the animations that run, 0x110 bytes each
	inline constexpr uintptr_t animch_item_size   = 0x110;
	inline constexpr uintptr_t animch_item_pose   = 0x84;  // u32
	inline constexpr uintptr_t shellphys_live     = 0x12c; // u32[]: indices into shellphys_shells, which is a pool

	struct library
	{
		const char* name;
		uint32_t    timestamp; // PE TimeDateStamp
		uint32_t    image_size;
	};

	inline constexpr library libraries[] = {
		{ "adv_game.codelib", 0x56067de5, 0x163000 },
		{ "adv_opgame.codelib", 0x56067d2c, 0xa3000 },
		{ "adv_qbattle.codelib", 0x56067cce, 0x30000 },
		{ "adv_render.codelib", 0x56067ce2, 0x4f000 },
		{ "adv_tnksim.codelib", 0x56067ce1, 0x52000 },
		{ "base_editors.codelib", 0x56067c5d, 0xe9000 },
		{ "base_encycl.codelib", 0x56067cbd, 0x1f000 },
		{ "base_main.codelib", 0x56067b5e, 0x2d000 },
		{ "base_modtools.codelib", 0x56067c22, 0x4e000 },
		{ "base_shell.codelib", 0x56067cd0, 0x4d000 },
		{ "base_stats.codelib", 0x56067b49, 0xd000 },
		{ "base_updater.codelib", 0x56067c00, 0x2a000 },
		{ "basic_game.codelib", 0x56067d36, 0xd7000 },
		{ "basic_input.codelib", 0x56067cbf, 0x20000 },
		{ "basic_physic.codelib", 0x56067d90, 0xed000 },
		{ "basic_render.codelib", 0x56067cd8, 0x4d000 },
		{ "basic_sound.codelib", 0x56067b54, 0x3c000 },
		{ "basic_video.codelib", 0x56067b56, 0x45000 },
	};

	inline constexpr uintptr_t array_count = 0x8; // u32 after the pointer of every engine array

	// i_objman: it lives in the stack frame of base_shell's ShellStart
	inline constexpr uintptr_t objman_vtable       = 0x3c3f4; // base_shell
	inline constexpr uintptr_t objman_vt_listeners = 0x14;    // { u32; pair* begin; pair* end }* listeners( objman, const char* message ): { void* obj; handler fn }
	inline constexpr uintptr_t objman_vt_find      = 0x28;    // void* find( objman, const char* key[2] )
	inline constexpr uintptr_t objman_objects      = 0xac;    // void** values
	inline constexpr uintptr_t objman_object_count = 0xb4;    // u32

	// every engine object
	inline constexpr uintptr_t object_name          = 0x4;  // char[0x40] "class:instance"
	inline constexpr uintptr_t object_handlers      = 0x60; // handler[]
	inline constexpr uintptr_t object_handler_count = 0x68; // u32
	inline constexpr uintptr_t object_handler_names = 0x70; // char*[]
	inline constexpr uintptr_t object_links         = 0xa0; // link[]
	inline constexpr uintptr_t object_link_count    = 0xa4; // u32
	inline constexpr uintptr_t link_size            = 0x10; // { char* cls; char* inst; void** slot; ... }

	// engine messages
	inline constexpr uintptr_t message_name = 0x4; // const char*

	// input: i_input turns window messages into records, i_proxy queues them, i_redef maps them to controls
	struct input_record
	{
		uint32_t    code;  // keyboard: virtual key. mouse: 1 left, 2 right, 4 middle, 5, 6
		uint32_t    flags; // record_released, 0x10000 Shift, 0x20000 Ctrl, 0x40000 Alt
		float       value; // -1 press, +1 release
		uint32_t    lparam;
		const char* device; // "keyboard", "mouse", "amouse"
	};
	struct input_message
	{
		const void*   vtable;
		const char*   name; // "setinput"
		uint32_t      zero;
		input_record* records;
		uint32_t      count;
	};
	inline constexpr uintptr_t input_message_vtable = 0x162cc; // basic_input
	inline constexpr uintptr_t object_vt_send       = 0x10;    // void send( object, message* ), of every engine object
	inline constexpr uint32_t  record_released      = 0x100000;
	inline constexpr uintptr_t setinput_records     = 0xc;  // input_record* in a "setinput" message
	inline constexpr uintptr_t setinput_count       = 0x10; // u32
	inline constexpr uintptr_t user_vt_dispatch     = 0x14; // i_user: void dispatch( user, input_record*, const char* control )
	inline constexpr uintptr_t winmes_message       = 0xc;  // u32 window message in a "winmes" message
	inline constexpr uintptr_t winmes_lparam        = 0x14;

	// i_select
	inline constexpr uintptr_t select_vt_set  = 0x48;  // void set( select, unit*, bool whole_squad )
	inline constexpr uintptr_t select_current = 0x2cc; // unit*
	inline constexpr uintptr_t select_own     = 0x2c4; // unit*: the tank that the player sits in

	// i_gamespec
	inline constexpr uintptr_t gamespec_player_side = 0x274; // u32, compare with unit_side

	// units: i_techn (vehicles, guns) and i_human
	inline constexpr uintptr_t unit_vt_is_human = 0x74;
	inline constexpr uintptr_t unit_vt_is_techn = 0x78;
	inline constexpr uintptr_t unit_vt_vehicle  = 0x2bc;  // i_human: techn* vehicle( human, int* seat )
	inline constexpr uintptr_t unit_name        = 0x48;   // char*
	inline constexpr uintptr_t unit_position    = 0x1c0;  // float[3], y is up
	inline constexpr uintptr_t unit_velocity    = 0x1e0;  // float[3], m/s
	inline constexpr uintptr_t unit_forward     = 0x270;  // float[3]; +0x260 is up, +0x280 right
	inline constexpr uintptr_t unit_side        = 0x54c;  // u32
	inline constexpr uintptr_t techn_size       = 0x15f0; // bytes the game allocates for an i_techn
	inline constexpr uintptr_t human_size       = 0x1c70; // and for an i_human

	// i_techn: what the driver writes each simulation step and the physics reads after it
	inline constexpr uintptr_t techn_drive_calls[]  = { 0x34752 }; // adv_physic: each "call ai_drive( techn, dt )" in the techn step
	inline constexpr uintptr_t techn_pillbox_call[] = { none };    // adv_physic: "call move( techn, dt )", the whole step of a pillbox
	inline constexpr uintptr_t techn_steer          = 0xd40;       // float -1..1, wheels
	inline constexpr uintptr_t techn_lever_left     = 0xd44;       // float, 1 released, lower pulled
	inline constexpr uintptr_t techn_lever_right    = 0xd48;
	inline constexpr uintptr_t techn_track_count    = 0xd24;  // u32, 2 for a tracked vehicle
	inline constexpr uintptr_t techn_gas            = 0xd6c;  // float 0..1
	inline constexpr uintptr_t techn_clutch         = 0xd70;  // float, 1 disengaged
	inline constexpr uintptr_t techn_brake          = 0xd74;  // float 0..1
	inline constexpr uintptr_t techn_rpm            = 0xe24;  // float
	inline constexpr uintptr_t techn_rpm_idle       = 0xe58;  // float; the maximum follows it
	inline constexpr uintptr_t techn_neutral        = 0xe18;  // u32 index of the neutral gear
	inline constexpr uintptr_t techn_gear           = 0xe70;  // u32 index of the current gear
	inline constexpr uintptr_t techn_top_gear       = 0xe78;  // u32 index of the highest gear, 0 without an engine
	inline constexpr uintptr_t techn_running        = 0xf14;  // u8 engine runs
	inline constexpr uintptr_t techn_starter        = 0xf1e;  // u8
	inline constexpr uintptr_t techn_direction      = 0xf2c;  // i32: 1 forward, 0 neutral, -1 reverse
	inline constexpr uintptr_t techn_sleep_timer    = 0x13a0; // float
	inline constexpr uintptr_t techn_steered_wheel  = none;   // u8: it has a wheel that steers, so it cannot turn on the spot

	// i_techn: aircraft. The game flies them without physics: a plane turns to a direction, a helicopter goes to a point
	inline constexpr uintptr_t techn_aircraft       = 0x1595;      // u32: 0 a ground vehicle, 1 to 3 a plane, 4 and 5 a helicopter
	inline constexpr uintptr_t techn_flight         = none;        // u32: 0 it flies; above that it leaves, falls or lands
	inline constexpr uintptr_t techn_beyond         = none;        // u8: it waits beyond the edge of the map
	inline constexpr uintptr_t techn_cruise         = 0x1040;      // float m/s
	inline constexpr uintptr_t techn_task           = 0x12a4;      // u32, set by ai_drive in each step: 0 attack, 1 no order (an aircraft stands still), 2 move
	inline constexpr uintptr_t techn_flight_point   = 0x620;       // float[4]: where a helicopter goes
	inline constexpr uintptr_t techn_flight_height  = 0x13d4;      // float m over the ground
	inline constexpr uintptr_t techn_hover          = 0x15bb;      // u8: a helicopter holds at the point
	inline constexpr uintptr_t techn_bombs_free     = none;        // u8: bombs may fall in the first pass too
	inline constexpr uintptr_t plane_steer_call[]   = { none };    // adv_physic: "call steer( techn, command*, dt )"
	inline constexpr uintptr_t helicopter_avoid[]   = { none };    // adv_physic: "call avoid( techn, point, height, float nose[4], u8* ground )" in fly; a nose longer than 0.1 is the direction it faces
	inline constexpr uintptr_t helicopter_call[]    = { 0x3555b }; // adv_physic: "call fly( techn, dt )"
	inline constexpr uintptr_t plane_direction      = none;        // command: float[4], used when plane_by_direction is 1
	inline constexpr uintptr_t plane_speed          = none;        // float m/s
	inline constexpr uintptr_t plane_roll           = none;        // float rad/s, 0: it banks into its turns; the dive angle follows
	inline constexpr uintptr_t plane_by_direction   = none;        // u8; the next byte switches the ground avoidance off
	inline constexpr uintptr_t map_edge             = none;        // adv_physic: float( void*, const float position[4] ): metres to the edge of the map
	inline constexpr uintptr_t techn_engine_request = 0x155c;      // u8; +1 keeps it
	inline constexpr uintptr_t techn_driver_present = 0x155e;      // u8, set by the AI driver each step
	inline constexpr uintptr_t techn_asleep         = 0x1599;      // u8: physics skipped
	inline constexpr uintptr_t unit_flags           = none;        // u32; bit 3: it fights, that is a fit crew is aboard, and an aircraft flies
	inline constexpr uintptr_t techn_carried        = 0x15c1;      // u8
	inline constexpr uintptr_t techn_stood          = 0x1268;      // float seconds since a towed gun last rolled: its gunner needs 1

	// i_techn: a gun its crew turns and pushes. ai_drive writes the first four in each step
	inline constexpr uintptr_t techn_rolling       = 0x158e;  // u8: the crew rolls it now
	inline constexpr uintptr_t techn_roll_speed    = 0x1270;  // float m/s along forward
	inline constexpr uintptr_t techn_roll_turn     = 0x126c;  // float, positive left; the AI writes 0.5 either way
	inline constexpr uintptr_t techn_small_turn    = 0x15c7;  // u8: the men stay at their places
	inline constexpr uintptr_t techn_trails_time   = none;    // float seconds the men stay at the trails after a roll
	inline constexpr uintptr_t techn_manual        = 0x1567;  // u8: this gun can be turned by its crew
	inline constexpr uintptr_t techn_immobile      = 0x1568;  // u8: a mortar or a tripod gun: it does not roll, its crew carries it
	inline constexpr uintptr_t techn_pillbox       = none;    // u8: it stays where it is
	inline constexpr uintptr_t techn_fixed         = 0x15da;  // u8: it does not turn
	inline constexpr uintptr_t techn_turn          = none;    // adv_physic: void( float matrix[16], float rad ): turns an identity matrix about up
	inline constexpr uintptr_t techn_multiply      = 0xb3ae0; // adv_physic: void( float matrix[16], float by[16] )
	inline constexpr uintptr_t unit_matrix         = 0xb0;
	inline constexpr uintptr_t techn_carry         = 0x16f90;              // adv_physic: void( techn, float point[4], float direction[4] ): at most 20 m
	inline constexpr uintptr_t techn_carry_calls[] = { 0x14100, 0x2f75d }; // adv_physic: every call of it, for the orders of the squad
	inline constexpr uintptr_t techn_push_men      = 0x1390;               // u32 men it takes to push it
	inline constexpr uintptr_t techn_turn_men      = 0x1394;               // u32 men it takes to turn it
	inline constexpr uintptr_t techn_push_speed    = 0x1414;               // float m/s
	inline constexpr uintptr_t techn_men           = 0x1290;               // u32 fit men who can do it

	// i_techn: turrets and weapons
	inline constexpr uintptr_t techn_vtable      = 0xcf754; // adv_physic
	inline constexpr uintptr_t techn_vt_place    = 0xb0;    // u32 place( techn, const char* name ): "wp_gunner"
	inline constexpr uintptr_t techn_vt_aim      = 0x2d0;   // void aim( techn, u32 place, float dir[4], float hold, float, float, u8 no_wait, u8 hold_elevation )
	inline constexpr uintptr_t techn_vt_fire     = 0x2d4;   // bool fire( techn, u32 place, u32 weapon, u32 shots, unit* target )
	inline constexpr uintptr_t techn_vt_hatch    = 0x320;   // u8 hatch( techn, u32 place, u8 out ): sends him into the open hatch or back
	inline constexpr uintptr_t techn_vt_loaded   = 0x2dc;   // bool loaded( techn, u32 place, u32 weapon, u32* shell )
	inline constexpr uintptr_t techn_vt_muzzle   = 0x2ec;   // bool muzzle( techn, u32 place, u32 weapon, float out[4] )
	inline constexpr uintptr_t techn_vt_range    = 0x404;   // void range( techn, u32 place, float metres ): sets the sight for the shell's drop
	inline constexpr uintptr_t techn_fire_round  = 0x562d0; // adv_physic: void fire_round( techn, weapon*, 0, 0 )
	inline constexpr uintptr_t techn_fire_burst  = 0x5c260; // adv_physic: void fire_burst( techn, weapon*, u32 shots, unit* target ); it reads the target when weapon is the main gun
	inline constexpr uintptr_t techn_main_weapon = 0x1034;  // u32 index of the main gun in techn_weapons
	inline constexpr uintptr_t techn_weapons     = 0x1084;  // weapon[], one after the other
	inline constexpr uintptr_t techn_weapon_size = 0x170;
	inline constexpr uintptr_t techn_fire_timer  = 0x123c; // float, the engine sets 30 on a fire request
	inline constexpr uintptr_t techn_vt_ammo     = 0x2d8;  // void ammo( techn, u32 place, u32 weapon, u32 shell, float fuse, u32 variant, u8 )
	inline constexpr uintptr_t techn_shells      = 0x1074; // shell[]
	inline constexpr uintptr_t shell_size        = 0x138;
	inline constexpr uintptr_t shell_def         = 0x00;    // def*: +0xc8 is the name of the weapon it fits
	inline constexpr uintptr_t shell_def_name    = 0x98;    // char* "M3_M61"
	inline constexpr uintptr_t shell_def_weapon  = 0xa4;    // char*
	inline constexpr uintptr_t shell_reserve     = 0x70;    // u32 rounds in the hull
	inline constexpr uintptr_t shell_in_reach    = 0x68;    // u32: these and the ones in the crates near it
	inline constexpr uintptr_t shell_places      = 0x1c;    // u32 count of ready racks; u32 rounds in each follow
	inline constexpr uintptr_t shell_def_range   = 0x50;    // float m, times weapon_def_speed: the farthest it goes
	inline constexpr uintptr_t shell_def_flags   = 0x9c;    // u32; bit 15: it flies in a high arc
	inline constexpr uintptr_t shell_def_speeds  = 0x20;    // float[] m/s, one for each charge
	inline constexpr uintptr_t shell_def_charges = 0xb8;    // u32
	inline constexpr uintptr_t shell_def_drop    = 0xd0;    // float m/s2: a shell falls half of it times the flight time squared
	inline constexpr uintptr_t weapon_def_speed  = none;    // float factor on the shell's speed
	inline constexpr uintptr_t weapon_charge     = 0xc8;    // u32 index of the charge in use
	inline constexpr uintptr_t physic_weapons    = 0xd6378; // adv_physic: i_weapons*, the flight tables
	inline constexpr uintptr_t weapons_vt_flight = none;    // float seconds( weapons, weapon def*, shell def*, float speed, float flat, float up, u8 high_arc, u8 1 ); 0 or less: out of range
	inline constexpr uintptr_t weapon_def        = 0x50;    // def*: +0x80 is its name
	inline constexpr uintptr_t weapon_node       = 0x58;    // u32: the muzzle in the model, ~0 for none
	inline constexpr uintptr_t model_nodes       = 0xd642c; // adv_physic: i_gobjects*
	inline constexpr uintptr_t nodes_vt_matrix   = 0x84;    // float* ( nodes, u32 node ): right, up, forward and position, four floats each
	inline constexpr uintptr_t nodes_vt_parent   = 0xb8;    // void( nodes, u32* out, u32 node ): ~0 above the last one
	inline constexpr uintptr_t weapon_def_name   = 0x80;    // char*
	inline constexpr uintptr_t weapon_def_flags  = 0x84;    // u32; bit 0: automatic, it fires its pending shots by itself; bit 14: thrown
	inline constexpr uintptr_t techn_heads       = 0x10f8;  // head[]
	inline constexpr uintptr_t head_size         = 0x170;
	inline constexpr uintptr_t head_weapons      = 0x70;  // weapon*[]
	inline constexpr uintptr_t head_node         = 0x94;  // u32: the part of the model that turns
	inline constexpr uintptr_t head_azimuth      = 0x9c;  // float rad from the hull's forward, negative left
	inline constexpr uintptr_t head_elevation    = 0xcc;  // float rad, positive is gun down
	inline constexpr uintptr_t head_middle       = 0x100; // float rad: middle of its traverse, then half of the traverse
	inline constexpr uintptr_t head_half         = 0x104;
	inline constexpr uintptr_t head_lowest       = 0x108; // float limits of head_elevation
	inline constexpr uintptr_t head_highest      = 0x10c;
	inline constexpr uintptr_t head_manned       = 0x15a;  // u8
	inline constexpr uintptr_t techn_places      = 0x1108; // place[]
	inline constexpr uintptr_t techn_given_up    = 0x15c4; // u8: damaged beyond use, its crew leaves it
	inline constexpr uintptr_t place_flags       = 0x20;   // u32: 0x400 for a rider on the hull
	inline constexpr uintptr_t place_kind        = 0x24;   // u32: 5 for a passenger
	inline constexpr uintptr_t place_size        = 0x100;
	inline constexpr uintptr_t place_out         = 0x74;   // u8: he stands in the open hatch
	inline constexpr uintptr_t place_name        = 0x80;   // char* "wp_gunner"
	inline constexpr uintptr_t place_head        = 0x8c;   // u32 index of its head; no head when it is not below the head count
	inline constexpr uintptr_t place_node        = 0x58;   // u32 its seat in the model, ~0 for none
	inline constexpr uintptr_t place_closed      = 0x7d;   // u8: nobody may take it
	inline constexpr uintptr_t place_priority    = 0xa0;   // float: how much the crew needs it
	inline constexpr uintptr_t place_soldier     = 0xa4;   // human* who sits there
	inline constexpr uintptr_t place_weapons     = 0xbc;   // weapon*[] he serves that are on no head, such as smoke launchers
	inline constexpr uintptr_t weapon_fetch      = 0x90;   // float seconds until the loader has the round
	inline constexpr uintptr_t weapon_reload     = 0x94;   // float seconds from then on
	inline constexpr uintptr_t weapon_motion     = 0x114;  // u32 index of the loading animation in techn_motions
	inline constexpr uintptr_t weapon_hatch      = 0x163;  // u8: only a man in the open hatch can use it
	inline constexpr uintptr_t techn_motions     = 0x1524; // motion[]
	inline constexpr uintptr_t motion_size       = 0x140;
	inline constexpr uintptr_t motion_steps      = 0x110; // step*
	inline constexpr uintptr_t motion_time       = 0x120; // float s since its start
	inline constexpr uintptr_t motion_shell      = 0x12c; // u32 shell index, ~0 while it does not run
	inline constexpr uintptr_t motion_step_size  = 0x20;
	inline constexpr uintptr_t motion_step_start = 0x0c; // float s
	inline constexpr uintptr_t weapon_loaded     = 0x98; // u32 shell index; no shell when it is not below the shell count
	inline constexpr uintptr_t weapon_loading    = 0x9c; // u32 shell index on its way into the weapon
	inline constexpr uintptr_t weapon_last       = 0xa0; // u32 shell index of the last shot
	inline constexpr uintptr_t weapon_requested  = 0xa4; // u32 shell index the crew loads now; ammo() sets it, one round uses it up
	inline constexpr uintptr_t weapon_shots      = 0xc0; // u32 total shots; +4 shots of this burst
	inline constexpr uintptr_t weapon_pending    = 0xd4; // u32 shots still to fire
	inline constexpr uintptr_t weapon_target     = 0xec; // unit*, may be null

	// i_techn: damage. A part of the model that a hit can break has a level; other fields say what no longer works
	inline constexpr uintptr_t techn_parts_map        = 0xcac; // tree of nodes: left, parent, right, then the fields below
	inline constexpr uintptr_t parts_node_nil         = 0x21;  // u8: no node
	inline constexpr uintptr_t parts_node_parts       = 0x10;  // part[]
	inline constexpr uintptr_t parts_node_count       = 0x18;  // u32
	inline constexpr uintptr_t part_size              = 0x3c;
	inline constexpr uintptr_t part_handler           = 0x2c; // the function that takes its hits; it tells the kind of part
	inline constexpr uintptr_t part_level             = none; // float 0 intact .. 1 broken
	inline constexpr uintptr_t part_hit               = none; // float, the hit of this step
	inline constexpr uintptr_t part_index             = none; // u32
	inline constexpr uintptr_t part_broken            = none; // u8
	inline constexpr uintptr_t part_turret            = 0x20f30;
	inline constexpr uintptr_t part_gun_mechanism     = 0x20bf0;
	inline constexpr uintptr_t part_battery           = 0x21340;
	inline constexpr uintptr_t part_ammo              = 0x21380;
	inline constexpr uintptr_t part_engine            = 0x21b10;
	inline constexpr uintptr_t part_engine2           = none; // it shares an empty handler with the water tank and the autoloader
	inline constexpr uintptr_t part_fuel              = 0x216c0;
	inline constexpr uintptr_t part_radio             = 0x220d0;
	inline constexpr uintptr_t part_transmission      = 0x21e30;
	inline constexpr uintptr_t part_weapon            = 0x22b50;
	inline constexpr uintptr_t part_sight             = 0x22930;
	inline constexpr uintptr_t part_autoloader        = none;
	inline constexpr uintptr_t techn_engine_damage    = 0xef8;   // float, 2 is destroyed
	inline constexpr uintptr_t techn_engine_broken    = 0xf20;   // u8, then the transmission and the gearbox
	inline constexpr uintptr_t techn_battery          = 0xec4;   // float, 0 when it is hit
	inline constexpr uintptr_t techn_fuel             = 0xe90;   // double, then the size of the tanks
	inline constexpr uintptr_t techn_fuel_holes       = 0xf0c;   // u32; +4 u8: the fuel burns
	inline constexpr uintptr_t techn_fuel_out         = 0xf1d;   // u8
	inline constexpr uintptr_t techn_autoloader       = none;    // float, its damage
	inline constexpr uintptr_t techn_has_radio        = 0x15dc;  // u8: a radio that works
	inline constexpr uintptr_t techn_fire_control     = 0x15d7;  // u8: it is broken
	inline constexpr uintptr_t techn_lost_wheel       = 0x15cc;  // u8: it cannot move
	inline constexpr uintptr_t techn_why_given_up     = none;    // const char*
	inline constexpr uintptr_t techn_burns            = 0x1575;  // u8
	inline constexpr uintptr_t techn_cook_off         = 0x1576;  // u8: its ammunition explodes soon
	inline constexpr uintptr_t techn_hopeless_time    = 0x140c;  // float s with a broken main gun; the crew gives up at 20
	inline constexpr uintptr_t techn_fire_time        = 0xcd0;   // float s
	inline constexpr uintptr_t techn_fire_groups      = 0xcb8;   // u32 mask of the parts that burn
	inline constexpr uintptr_t techn_flames           = 0xcbc;   // flame[]
	inline constexpr uintptr_t flame_size             = 0x14;    // +4 u32 its effect, ~0 for none; +0x10 u8
	inline constexpr uintptr_t techn_fire_end         = none;    // adv_physic: void( techn ): stops the smoke and the other flames
	inline constexpr uintptr_t effects                = 0xd6370; // adv_physic: the effects object
	inline constexpr uintptr_t effects_vt_stop        = 0x18;    // void( effects, u32 effect )
	inline constexpr uintptr_t techn_wheels           = 0xd0c;   // wheel[]
	inline constexpr uintptr_t wheel_size             = 0x280;
	inline constexpr uintptr_t wheel_side             = 0x10;    // float m from the middle of the hull, positive right
	inline constexpr uintptr_t wheel_track            = 0x24c;   // the track it carries, or null
	inline constexpr uintptr_t wheel_radius           = 0x154;   // float m
	inline constexpr uintptr_t wheel_spring           = 0x160;   // float, weaker with each hit
	inline constexpr uintptr_t wheel_damage           = none;    // float 0..1
	inline constexpr uintptr_t wheel_off              = 0x27a;   // u8
	inline constexpr uintptr_t wheel_hits             = 0x1fc;   // float sum of its hits, then the sum that breaks it
	inline constexpr uintptr_t wheel_springs          = 0x158;   // float[3], weaker with each hit after that
	inline constexpr uintptr_t wheel_update           = 0x3be00; // esi wheel: after a change of its springs
	inline constexpr uintptr_t techn_tracks           = 0xd1c;   // track[]
	inline constexpr uintptr_t track_size             = 0x270;
	inline constexpr uintptr_t track_off              = 0x1d3;    // u8
	inline constexpr uintptr_t track_repair           = 0x198;    // float: the crew's work on it; it is on again at techn_track_work
	inline constexpr uintptr_t track_wheels           = 0x1f8;    // { wheel*, u64 }[]
	inline constexpr uintptr_t techn_track_work       = 0x105c;   // float
	inline constexpr uintptr_t track_hits             = 0x1b8;    // float sum of its hits
	inline constexpr uintptr_t track_limit            = 0x1b4;    // float: the sum that throws it off
	inline constexpr uintptr_t track_model            = 0xd0;     // u32 its number in track_models
	inline constexpr uintptr_t track_models           = 0xd6330;  // basic_physic: i_pileff*
	inline constexpr uintptr_t track_models_vt_links  = 0x38;     // link* ( track_models, u32 model, u32 0 )
	inline constexpr uintptr_t track_throw            = 0x1a820;  // stdcall void( track, wheel*, link* ): the track comes off at that wheel
	inline constexpr uintptr_t head_speeds            = 0xc0;     // float[3] rad/s: now, with power, by hand
	inline constexpr uintptr_t head_limits            = 0x120;    // float[4]: where a broken drive leaves it
	inline constexpr uintptr_t head_stabilised        = 0x15e;    // u8[2]: up and down, sideways
	inline constexpr uintptr_t head_recoil            = 0x15c;    // u8: the gun does not go up and down
	inline constexpr uintptr_t head_broken            = 0x15b;    // u8: the turret does not turn
	inline constexpr uintptr_t weapon_broken          = 0x167;    // u8
	inline constexpr uintptr_t techn_hits             = none;     // u32 count of the hits of this step, then at +0x20 of their effects
	inline constexpr uintptr_t techn_take_hits        = none;     // adv_physic: void( techn ): applies them
	inline constexpr uintptr_t techn_take_hits_call[] = { none }; // adv_physic: "call take_hits( techn )"
	inline constexpr uintptr_t unit_vt_blast          = none;     // void( unit, int kind, source*, i64, sphere* ): near explosions, flames
	inline constexpr uintptr_t techn_vt_hit           = 0x148;    // void( techn, hit*, int kind, source*, u32 ): shells, splinters, near explosions, flames
	inline constexpr uintptr_t techn_hurt_part_call   = 0x28664;  // edi techn, 9 stack args, ret 0x24, returns u8: a hit only makes a list for this one, which hurts part after part in the next step
	inline constexpr uintptr_t techn_vt_wave          = 0x398;    // void( techn, source*, u32, float* point, float )
	inline constexpr uintptr_t techn_vt_splinters     = none;     // void( techn, source*, u64, float* point, float, int, u32 )
	inline constexpr uintptr_t human_vt_hit           = 0x148;    // void( human, hit*, int kind, source*, int )
	inline constexpr uintptr_t human_vt_wave          = 0x320;    // void( human, float*, float, u64 ): the wave of an explosion
	inline constexpr uintptr_t shell_stock            = 0x64;     // u32 rounds of a full stock

	// sights. A sight handle is an index into the types of i_sightman
	inline constexpr uintptr_t techn_sights       = none; // sight[]
	inline constexpr uintptr_t sight_size         = 0x44;
	inline constexpr uintptr_t sight_camera       = 0x04;   // u32 node, ~0 for none: its matrix looks through the sight
	inline constexpr uintptr_t sight_type         = 0x1c;   // u32 handle
	inline constexpr uintptr_t place_sight        = 0x94;   // u32 index of the sight he uses now
	inline constexpr uintptr_t place_sight_group  = 0x9c;   // u32 index in techn_sight_groups
	inline constexpr uintptr_t techn_sight_groups = 0x10e8; // group[]
	inline constexpr uintptr_t sight_group_size   = 0x70;
	inline constexpr uintptr_t sight_group_first  = none;  // u32 index in techn_sights, then the count
	inline constexpr uintptr_t place_hatch_node   = 0x5c;  // u32
	inline constexpr uintptr_t sightman_vt_type   = 0x1c;  // type* ( sightman, u32 handle )
	inline constexpr uintptr_t sightman_vt_crack  = 0x28;  // void( sightman, u32 handle, float damage ), then its float damage( sightman, u32 handle )
	inline constexpr uintptr_t sight_type_name    = 0x54;  // char* "m38"
	inline constexpr uintptr_t sight_type_fov     = 0x58;  // float rad, then the lowest and the highest magnification
	inline constexpr uintptr_t weapon_fire_node   = 0x60;  // u32: the shell starts here when it is not ~0, else at weapon_node
	inline constexpr uintptr_t shell_def_drag     = 0xc8;  // float 1/s
	inline constexpr uintptr_t shell_def_wind     = 0xcc;  // float: how much of the wind it takes
	inline constexpr uintptr_t shell_def_spread   = 0xd4;  // float, sideways and then up
	inline constexpr uintptr_t weapon_def_spread  = 0x100; // float factor on it
	inline constexpr uintptr_t weatherman_wind    = 0x170; // i_weatherman, float[4]: direction and speed

	// i_coldet: the engine's own ray test against the ground, the buildings and the models of the units
	inline constexpr uintptr_t coldet_vt_ray = 0x1c; // bool ray( coldet, float from_to[8], ray_result*, u32 flags, unit* skip, unit* skip )
	struct alignas( 16 ) ray_result
	{
		float   point[4];
		float   unknown0[8];
		float   normal[4];
		float   unknown1[4];
		float   distance[4];
		void*   body;
		int32_t part;
		int32_t type; // 1 the ground, 2 an object
		float   unknown2[4];
	};
	static_assert( sizeof( ray_result ) == 0x80 );
	inline constexpr uintptr_t body_unit = 0x8c; // unit*, null for a building or a tree

	// i_shellphys: the shells in the air
	inline constexpr uintptr_t shellphys_shells = 0x14c; // shell[]
	inline constexpr uintptr_t flying_size      = 0x180;
	inline constexpr uintptr_t flying_start     = 0x10;  // float[4], then the direction, the position and the velocity
	inline constexpr uintptr_t flying_shooter   = 0x118; // unit*
	inline constexpr uintptr_t flying_time      = 0x12c; // float s

	// i_visman: what the player's side knows of each unit
	inline constexpr uintptr_t visman_records  = 0xd8; // record[]
	inline constexpr uintptr_t record_size     = 0x80;
	inline constexpr uintptr_t record_marker   = 0x00; // float[4]: where the map shows a contact or the last known place
	inline constexpr uintptr_t record_unit     = 0x34;
	inline constexpr uintptr_t record_enemy    = 0x6f;  // u8
	inline constexpr uintptr_t record_gone     = 0x73;  // u8
	inline constexpr uintptr_t record_level    = none;  // u8: 0 unknown, 1 a contact, 2 and 3 seen, 4 lost
	inline constexpr uintptr_t record_seen     = none;  // u8: seen at least once
	inline constexpr uintptr_t visman_show_all = 0x10c; // u8: the option of the game that shows every enemy
	inline constexpr uintptr_t visman_replay   = 0x110; // u8 in the statistics, and u8 in a replay
	inline constexpr uintptr_t gamespec_area   = 0xb0;  // float[4] of the battle: least x and z, greatest x and z

	// texts of the game: textman = objman->vt[objman_vt_texts]( objman )
	inline constexpr uintptr_t objman_vt_texts = 0x98;
	inline constexpr uintptr_t texts_vt_get    = 0x08; // const char* get( texts, const char* key, u32 index, 0 )
	inline constexpr uintptr_t shell_def_text  = 0xe0; // char* key of its texts: 0 the full name, 1 the short name, 2 the kind

	// i_human: a soldier. His think runs in every step while he is on foot and free.
	inline constexpr uintptr_t human_think_calls[] = { 0x86026 }; // adv_physic: each "call think( human, dt )" in the soldier steps
	inline constexpr uintptr_t human_attack_call[] = { 0x890cc }; // adv_physic: "call attack( human, dt )", his weapons in one step, on the main thread
	inline constexpr uintptr_t human_launch        = 0x97490;     // adv_physic: void( human, u32 weapon, 1, u32 first ): the shot itself, along human_aim
	inline constexpr uintptr_t human_animations    = 0xd63f8;     // adv_physic: i_animch*
	inline constexpr uintptr_t animch_vt_time      = 0x50;        // float( animch, u32 animation ): seconds into it, -1 while it blends in
	inline constexpr uintptr_t animch_vt_length    = none;
	inline constexpr uintptr_t animch_vt_marker    = 0x7c;    // float: the moment a grenade leaves the hand
	inline constexpr uintptr_t animch_vt_pose      = none;    // u32: the pose bits it plays
	inline constexpr uintptr_t human_animation     = 0x13d8;  // u32
	inline constexpr uintptr_t human_vt_fit        = 0x208;   // bool fit( human )
	inline constexpr uintptr_t human_vt_ready      = 0x2f0;   // bool ready( human ): he can work at his place
	inline constexpr uintptr_t human_vt_mount      = 0x2f8;   // void( human, techn*, u32 place ): he walks to it and gets in
	inline constexpr uintptr_t human_vtable        = 0xd05f4; // adv_physic
	inline constexpr uintptr_t human_vt_link       = 0x394;   // i32 link( human, char* name ): the index of a point on his body, -1 without it
	inline constexpr uintptr_t human_vt_link_place = 0x308;   // u8 ( human, u32 link, float matrix[16], u8 1, u8 1 ): in the space of human_matrix
	inline constexpr uintptr_t human_matrix        = 0x600;   // float[16]
	inline constexpr uintptr_t human_vt_leave      = 0x2c8;   // void( human, techn*, float delay, u8 at_exit, char force )
	inline constexpr uintptr_t human_set_busy      = none;    // adv_physic: void( human, float seconds, object* cause, const char* reason )
	inline constexpr uintptr_t human_set_target    = none;    // adv_physic: void( human, unit* ); null clears the fire target
	inline constexpr uintptr_t human_reload        = 0x97290; // adv_physic: void( human, u32 weapon, u32 shell, u32 charge )
	inline constexpr uintptr_t human_muzzle        = 0x9cb90; // adv_physic: float* ( human, float out[4], 0 ); needs a first weapon
	inline constexpr uintptr_t human_health        = 0x538;   // float, 1 is fit
	inline constexpr uintptr_t human_goal          = 0x750;   // float[4]: the point he goes to while human_busy is above zero
	inline constexpr uintptr_t human_aim           = 0x900;   // float[4]: the aim point minus the muzzle
	inline constexpr uintptr_t human_pose          = 0x1414;  // u32 pose and gait bits; the think writes them in every step
	inline constexpr uintptr_t human_weapon        = 0x1484;  // u32 index of the weapon in use
	inline constexpr uintptr_t human_yaw           = 0x14d0;  // float rad, 0 is +z, pi/2 is +x
	inline constexpr uintptr_t human_lying         = 0x14f0;  // float 0 upright .. 1 lying
	inline constexpr uintptr_t human_busy          = 0x1524;  // float seconds left of the walk to human_goal; -1 ends it
	inline constexpr uintptr_t human_fire_pose     = 0x16c4;  // float seconds he holds the firing pose
	inline constexpr uintptr_t human_suppression   = 0x1620;  // float: above 1 he lies in panic; fire near him raises it
	inline constexpr uintptr_t human_aim_hold      = 0x1764;  // float seconds he keeps turned along human_aim
	inline constexpr uintptr_t human_target_pause  = 0x176c;  // float seconds his AI chooses no target
	inline constexpr uintptr_t human_on_foot       = 0x18a8;  // u8
	inline constexpr uintptr_t human_leaving       = 0x18b3;  // u8: he gets out of his vehicle after a delay
	inline constexpr uintptr_t human_secondary     = 0x18b8;  // u8: the weapon in use is not the first
	inline constexpr uintptr_t human_aimed         = 0x18b9;  // u8: he faces along human_aim
	inline constexpr uintptr_t human_target        = 0x1838;  // unit*
	inline constexpr uintptr_t human_vehicle       = 0x1868;  // techn* he sits in
	inline constexpr uintptr_t human_scripted      = none;    // u8: a scripted move runs
	inline constexpr uintptr_t human_weapons       = 0x1ab0;  // weapon[], one after the other
	inline constexpr uintptr_t human_weapon_size   = 0x180;
	inline constexpr uintptr_t human_shells        = 0x1aa0; // shell[] as techn_shells
	inline constexpr uintptr_t human_turning       = none;   // u8: his body is far off the aim, shots wait

	// i_intereff: the interface of a battle
	inline constexpr uintptr_t intereff_mode         = 0x264; // u32: 0 deployment, 1 and 2 battle, 3 statistics
	inline constexpr uintptr_t intereff_speed_up     = 0x28c; // u32 levels of time speed it adds each half second
	inline constexpr uintptr_t intereff_vt_pace      = none;  // u8 pace( intereff, int ), for the mission script: 0 pause, 1 normal, 2 fast
	inline constexpr uintptr_t gamespec_vt_set_speed = 0x64;  // void( gamespec, int ): the level of time speed, -3..10
	inline constexpr uintptr_t gamespec_vt_speed     = 0x68;  // int( gamespec )
	inline constexpr uintptr_t intereff_menu         = 0x76a; // u8 the menu of the Escape key is open
	inline constexpr uintptr_t intereff_deployment   = 0x778; // u8, and at +1 its start
	inline constexpr uintptr_t intereff_ended        = 0x77b; // u8 the battle is over
	inline constexpr uintptr_t intereff_question     = none;  // u32 the message box, 7 for none
	inline constexpr uintptr_t intereff_leaving      = 0x654; // u32 stage of the save before it leaves the battle, 0 for none
	inline constexpr uintptr_t mapeff_shown          = 0x3f0; // i_mapeff, u8: the map or the briefing covers the screen

	// i_gamecam: the free camera
	inline constexpr uintptr_t gamecam_vt_to_map = none;  // u8 to_map( gamecam ): 1 when the camera is so high, or low, that the game shows the map, or hides it
	inline constexpr uintptr_t gamecam_vt_attach = 0x2c;  // void attach( gamecam, unit* or null, 0 )
	inline constexpr uintptr_t gamecam_move      = 0x110; // float[12] move and turn rates from the camera keys
	inline constexpr size_t    gamecam_move_size = 12 * sizeof( float );
	inline constexpr uintptr_t gamecam_free_eye  = 0x220; // float[3] of the free camera's own matrix
	inline constexpr uintptr_t gamecam_spring    = 0x240; // float[8] of the spring that the eye hangs on: where it is, how fast it moves
	inline constexpr uintptr_t gamecam_mode      = 0x370; // u32: 2 and more in the tank, where the crew place has the view
	inline constexpr uintptr_t gamecam_yaw       = 0x150; // float rad, 0 looks along +z, pi/2 along +x
	inline constexpr uintptr_t gamecam_pitch     = 0x154; // float rad, positive looks down
	inline constexpr uintptr_t gamecam_position  = 0x140; // float[3]
	inline constexpr uintptr_t gamecam_right     = 0xb0;  // float[3] of the matrix the renderer got; +0x10 is up
	inline constexpr uintptr_t gamecam_forward   = 0xd0;  // float[3]
	inline constexpr uintptr_t gamecam_eye       = 0xe0;  // float[3]
	inline constexpr uintptr_t gamecam_target    = 0x36c; // unit* the camera is attached to
	inline constexpr uintptr_t gamecam_height    = 0x340; // float metres above the ground; the game sets the eye's y from it

	inline constexpr uintptr_t gamecam_clear_call = 0x4263a; // basic_game, in the tick: "call clear( gamecam, float eye[4] )" moves the eye out of units and walls
	inline constexpr uintptr_t gamecam_fov        = 0x334;   // float rad, the vertical field of view

	// i_simplefont and i_lines2d: 2D drawing in screen pixels, inside a "render" message
	inline constexpr uintptr_t font_vt_color   = 0x14; // void color( font, u32 argb, 0 )
	inline constexpr uintptr_t font_vt_text    = 0x18; // void text( font, int x, int y, const char*, float scale, u8, float, char )
	inline constexpr uintptr_t font_vt_measure = 0x1c; // void measure( font, int out[4], const char*, float scale, float, u32 length, u8 ): width at [2], height at [3]
	inline constexpr uintptr_t font_vt_face    = 0x28; // u32 face( font, const char* name )
	inline constexpr uintptr_t font_vt_select  = 0x2c; // void select( font, u32 face )
	inline constexpr uintptr_t font_vt_flush   = 0x38; // void flush( font )
	inline constexpr uintptr_t font_vt_matrix  = 0x48; // float* matrix( font ): pixels to view, [0] = 2 / width, [5] = -2 / height
	inline constexpr uintptr_t font_vt_align   = 0x5c; // void align( font, u32 )
	inline constexpr char      font_face[]     = "menu";
	struct face
	{
		const char* name;
		float       height, below; // pixels; the face serves text sizes below this one
	};
	inline constexpr face      font_faces[]    = { { "small", 12, 14 }, { "menu", 16, 24 }, { "subs", 32, 1e9f } };
	inline constexpr uintptr_t lines_vt_fill   = 0x28; // void fill( lines, u32 argb ): the colour of polygons
	inline constexpr uintptr_t lines_vt_shape  = 0x3c; // void shape( lines, float points[][4], u32 count ): a filled convex polygon
	inline constexpr uintptr_t lines_vt_begin  = 0x14; // void begin( lines, u32 kind, u32 argb, float width )
	inline constexpr uintptr_t lines_vt_matrix = 0x40; // void matrix( lines, float* )
	inline constexpr uintptr_t lines_vt_end    = 0x54; // void end( lines, 0 )
	inline constexpr uintptr_t lines_vt_line   = 0x60; // void line( lines, float a[4], float b[4] )

	// i_landbase
	inline constexpr uintptr_t landbase_vt_range  = 0x28; // float range( landbase )
	inline constexpr uintptr_t landbase_vt_height = 0x5c; // float height( landbase, float point[4] )
	inline constexpr uintptr_t landbase_vt_ray    = 0x60; // bool ray( landbase, float point[4] in and out, float dir[4], float range, 0 )
} // namespace build
