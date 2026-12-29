// Every address and offset of the 64-bit engine lives in this file, those of the 32-bit one in build32.h.
#pragma once

#ifndef _WIN64
	#include "build32.h"
#else

	#include <cstdint>
	#include <cstring>

namespace build
{
	// A place in the engine that can move when the game is updated: the address of a function or of a variable in its
	// library, the offset of a field, the size of a structure. The number here is that of the build that engine.map was
	// made from. engine_locate() puts that of the running game in. tools/gtmap reads and writes these lines.
	namespace engine // apart, so that a place as an argument does not bring at() and slot() into the call
	{
		struct place
		{
			const char*          name;
			uintptr_t            value;
			place*               next;
			static inline place* first = nullptr;

			place( const char* n, uintptr_t v ) :
				name( n ),
				value( v ),
				next( first )
			{
				first = this;
			}
			place( const place& ) = delete;
			operator uintptr_t() const
			{
				return value;
			}
		};
	} // namespace engine
	#define PLACE( name, value ) inline engine::place name( #name, value )

	inline constexpr uintptr_t none = 0xfff00000; // the value of a place that is not found: at() reads 0 there and forgets what is written

	// base_shell: the one object manager of the process
	PLACE( objman_global, 0xd3468 );

	inline constexpr uintptr_t array_count = 0xc; // u32 after the pointer of every engine array

	// i_objman
	PLACE( objman_vt_find, 0x48 );      // void* find( objman, const char* key[2] )
	PLACE( objman_objects, 0xf0 );      // void** values
	PLACE( objman_object_count, 0xfc ); // u32
	PLACE( objman_pass_pairs, 0x2568 ); // { void* obj; handler fn }[]
	PLACE( objman_pass_count, 0x2574 ); // u32

	// every engine object
	PLACE( object_name, 0x08 );                  // char[0x40] "class:instance"
	PLACE( object_handlers, 0x80 );              // handler[]
	PLACE( object_handler_count, 0x8c );         // u32
	PLACE( object_handler_names, 0x98 );         // char*[]
	PLACE( object_links, 0xe0 );                 // link[]
	PLACE( object_link_count, 0xe8 );            // u32
	inline constexpr uintptr_t link_size = 0x30; // { char* cls; char* inst; void** slot; ... }

	// engine messages
	PLACE( message_name, 0x08 ); // const char*

	// input: i_input turns window messages into records, i_proxy queues them, i_redef maps them to controls
	struct input_record
	{
		uint32_t    code;  // keyboard: virtual key. mouse: 1 left, 2 right, 4 middle, 5, 6
		uint32_t    flags; // record_released, 0x10000 Shift, 0x20000 Ctrl, 0x40000 Alt
		float       value; // -1 press, +1 release
		uint32_t    lparam;
		const char* device; // "keyboard", "mouse", "amouse"
		uint64_t    zero = 0;
	};
	inline constexpr uint32_t record_released = 0x100000;
	PLACE( setinput_records, 0x18 ); // input_record* in a "setinput" message
	PLACE( setinput_count, 0x20 );   // u32
	PLACE( input_key, 0xb1b0 );      // basic_input: void key( i_input*, u32 vk, bool down, u32 lparam )
	PLACE( input_button, 0xb400 );   // basic_input: void button( i_input*, u32 code, bool down )
	PLACE( user_vt_dispatch, 0x18 ); // i_user: void dispatch( user, input_record*, const char* control )
	PLACE( winmes_message, 0x18 );   // u32 window message in a "winmes" message
	PLACE( winmes_lparam, 0x28 );

	// i_select
	PLACE( select_vt_set, 0x50 );   // void set( select, unit*, bool whole_squad, 0 )
	PLACE( select_current, 0x460 ); // unit*

	// i_gamespec
	PLACE( gamespec_player_side, 0x260 ); // u32, compare with unit_side

	// units: i_techn (vehicles, guns) and i_human
	PLACE( unit_vt_is_human, 0xd0 );
	PLACE( unit_vt_is_techn, 0xd8 );
	PLACE( unit_vt_vehicle, 0x5c0 ); // i_human: techn* vehicle( human, int* seat )
	PLACE( unit_name, 0x50 );        // char*
	PLACE( unit_position, 0x1c0 );   // float[3], y is up
	PLACE( unit_velocity, 0x1e0 );   // float[3], m/s
	PLACE( unit_forward, 0x270 );    // float[3]; +0x260 is up, +0x280 right
	PLACE( unit_side, 0x820 );       // u32

	// i_techn: what the driver writes each simulation step and the physics reads after it
	PLACE( techn_drive_calls, 0x33300 );   // adv_physic: each "call ai_drive( techn, dt )" in the techn step
	PLACE( techn_pillbox_call, 0x15c63b ); // adv_physic: "call move( techn, dt )", the whole step of a pillbox
	PLACE( techn_steer, 0x1920 );          // float -1..1, wheels
	PLACE( techn_lever_left, 0x1924 );     // float, 1 released, lower pulled
	PLACE( techn_lever_right, 0x1928 );
	PLACE( techn_track_count, 0x18fc );   // u32, 2 for a tracked vehicle
	PLACE( techn_gas, 0x194c );           // float 0..1
	PLACE( techn_clutch, 0x1950 );        // float, 1 disengaged
	PLACE( techn_brake, 0x1954 );         // float 0..1
	PLACE( techn_rpm, 0x1a1c );           // float
	PLACE( techn_rpm_idle, 0x1a48 );      // float; the maximum follows it
	PLACE( techn_neutral, 0x1a10 );       // u32 index of the neutral gear
	PLACE( techn_gear, 0x1a60 );          // u32 index of the current gear
	PLACE( techn_top_gear, 0x1a68 );      // u32 index of the highest gear, 0 without an engine
	PLACE( techn_running, 0x1b00 );       // u8 engine runs
	PLACE( techn_starter, 0x1b0a );       // u8
	PLACE( techn_direction, 0x1b18 );     // i32: 1 forward, 0 neutral, -1 reverse
	PLACE( techn_sleep_timer, 0x39d8 );   // float
	PLACE( techn_steered_wheel, 0x3d71 ); // u8: it has a wheel that steers, so it cannot turn on the spot

	// i_techn: aircraft. The game flies them without physics: a plane turns to a direction, a helicopter goes to a point
	PLACE( techn_aircraft, 0x3ba0 );       // u32: 0 a ground vehicle, 1 to 3 a plane, 4 and 5 a helicopter
	PLACE( techn_flight, 0x3d74 );         // u32: 0 it flies; above that it leaves, falls or lands
	PLACE( techn_beyond, 0x3e67 );         // u8: it waits beyond the edge of the map
	PLACE( techn_cruise, 0x1ce4 );         // float m/s
	PLACE( techn_task, 0x3874 );           // u32, set by ai_drive in each step: 0 attack, 1 no order (an aircraft stands still), 2 move
	PLACE( techn_flight_point, 0x900 );    // float[4]: where a helicopter goes
	PLACE( techn_flight_height, 0x3a0c );  // float m over the ground
	PLACE( techn_hover, 0x3c50 );          // u8: a helicopter holds at the point
	PLACE( techn_bombs_free, 0x3eb5 );     // u8: bombs may fall in the first pass too
	PLACE( plane_steer_call, 0x52220 );    // adv_physic: "call steer( techn, command*, dt )"
	PLACE( helicopter_avoid, 0x16c880 );   // adv_physic: "call avoid( techn, point, height, float nose[4], u8* ground )" in fly; a nose longer than 0.1 is the direction it faces
	PLACE( helicopter_call, 0x16bb90 );    // adv_physic: "call fly( techn, dt )"
	PLACE( plane_direction, 0x10 );        // command: float[4], used when plane_by_direction is 1
	PLACE( plane_speed, 0x24 );            // float m/s
	PLACE( plane_roll, 0x28 );             // float rad/s, 0: it banks into its turns; the dive angle follows
	PLACE( plane_by_direction, 0x30 );     // u8; the next byte switches the ground avoidance off
	PLACE( map_edge, 0x172f10 );           // adv_physic: float( void*, const float position[4] ): metres to the edge of the map
	PLACE( techn_engine_request, 0x3bec ); // u8; +1 keeps it
	PLACE( techn_driver_present, 0x3bee ); // u8, set by the AI driver each step
	PLACE( techn_asleep, 0x3c32 );         // u8: physics skipped
	PLACE( unit_flags, 0x808 );            // u32; bit 3: it fights, that is a fit crew is aboard, and an aircraft flies
	PLACE( techn_carried, 0x3c56 );        // u8
	PLACE( techn_stood, 0x3838 );          // float seconds since a towed gun last rolled: its gunner needs 1

	// i_techn: a gun its crew turns and pushes. ai_drive writes the first four in each step
	PLACE( techn_rolling, 0x3c29 );     // u8: the crew rolls it now
	PLACE( techn_roll_speed, 0x3840 );  // float m/s along forward
	PLACE( techn_roll_turn, 0x383c );   // float, positive left; the AI writes 0.5 either way
	PLACE( techn_small_turn, 0x3c5c );  // u8: the men stay at their places
	PLACE( techn_trails_time, 0x108c ); // float seconds the men stay at the trails after a roll
	PLACE( techn_manual, 0x3bf7 );      // u8: this gun can be turned by its crew
	PLACE( techn_immobile, 0x3bf8 );    // u8: a mortar or a tripod gun: it does not roll, its crew carries it
	PLACE( techn_pillbox, 0x3bf9 );     // u8: it stays where it is
	PLACE( techn_fixed, 0x3c6d );       // u8: it does not turn
	PLACE( techn_turn, 0x124e0 );       // adv_physic: void( float matrix[16], float rad ): turns an identity matrix about up
	PLACE( techn_multiply, 0x123a0 );   // adv_physic: void( float matrix[16], float by[16] )
	PLACE( unit_matrix, 0x100 );
	PLACE( techn_carry, 0x41550 );     // adv_physic: void( techn, float point[4], float direction[4] ): at most 20 m
	PLACE( techn_push_men, 0x39cc );   // u32 men it takes to push it
	PLACE( techn_turn_men, 0x39d0 );   // u32 men it takes to turn it
	PLACE( techn_push_speed, 0x3a78 ); // float m/s
	PLACE( techn_men, 0x3864 );        // u32 fit men who can do it

	// i_techn: turrets and weapons
	PLACE( techn_vtable, 0x1d9278 );     // adv_physic
	PLACE( techn_vt_place, 0x148 );      // u32 place( techn, const char* name ): "wp_gunner"
	PLACE( techn_vt_aim, 0x5e8 );        // void aim( techn, u32 place, float dir[4], float hold, float, float, u8 no_wait, u8 hold_elevation )
	PLACE( techn_vt_fire, 0x5f0 );       // bool fire( techn, u32 place, u32 weapon, u32 shots, unit* target )
	PLACE( techn_vt_hatch, 0x688 );      // u8 hatch( techn, u32 place, u8 out ): sends him into the open hatch or back
	PLACE( techn_vt_loaded, 0x600 );     // bool loaded( techn, u32 place, u32 weapon, u32* shell )
	PLACE( techn_vt_muzzle, 0x620 );     // bool muzzle( techn, u32 place, u32 weapon, float out[4] )
	PLACE( techn_vt_range, 0x828 );      // void range( techn, u32 place, float metres ): sets the sight for the shell's drop
	PLACE( techn_fire_round, 0x199e10 ); // adv_physic: void fire_round( techn, weapon*, 0, 0 )
	PLACE( techn_fire_burst, 0x19c0e0 ); // adv_physic: void fire_burst( techn, weapon*, u32 shots, unit* target ); it reads the target when weapon is the main gun
	PLACE( techn_main_weapon, 0x1cbc );  // u32 index of the main gun in techn_weapons
	PLACE( techn_weapons, 0x1d58 );      // weapon[], one after the other
	PLACE( techn_weapon_size, 0x1e0 );
	PLACE( techn_fire_timer, 0x37f0 ); // float, the engine sets 30 on a fire request
	PLACE( techn_vt_ammo, 0x5f8 );     // void ammo( techn, u32 place, u32 weapon, u32 shell, float fuse, u32 variant, u8 )
	PLACE( techn_shells, 0x1d40 );     // shell[]; the count follows at +0xc
	PLACE( shell_size, 0x120 );
	PLACE( shell_def, 0x00 );          // def*: +0xc8 is the name of the weapon it fits
	PLACE( shell_def_name, 0xb8 );     // char* "M3_M61"
	PLACE( shell_def_weapon, 0xc8 );   // char*
	PLACE( shell_reserve, 0x10 );      // u32 rounds in the hull
	PLACE( shell_places, 0x18 );       // u32 count of ready racks; u32 rounds in each follow
	PLACE( shell_def_range, 0x70 );    // float m, times weapon_def_speed: the farthest it goes
	PLACE( shell_def_flags, 0xc0 );    // u32; bit 15: it flies in a high arc
	PLACE( shell_def_speeds, 0x20 );   // float[] m/s, one for each charge
	PLACE( shell_def_charges, 0xdc );  // u32
	PLACE( shell_def_drop, 0xf0 );     // float m/s2: a shell falls half of it times the flight time squared
	PLACE( weapon_def_speed, 0x124 );  // float factor on the shell's speed
	PLACE( weapon_charge, 0x124 );     // u32 index of the charge in use
	PLACE( physic_weapons, 0x20be38 ); // adv_physic: i_weapons*, the flight tables
	PLACE( weapons_vt_flight, 0x68 );  // float seconds( weapons, weapon def*, shell def*, float speed, float flat, float up, u8 high_arc, u8 1 ); 0 or less: out of range
	PLACE( weapon_def, 0x58 );         // def*: +0x80 is its name
	PLACE( weapon_node, 0x68 );        // u32: the muzzle in the model, ~0 for none
	PLACE( model_nodes, 0x20bf08 );    // adv_physic: i_gobjects*
	PLACE( nodes_vt_matrix, 0xf8 );    // float* ( nodes, u32 node ): right, up, forward and position, four floats each
	PLACE( nodes_vt_parent, 0x168 );   // void( nodes, u32* out, u32 node ): ~0 above the last one
	PLACE( weapon_def_name, 0x80 );    // char*
	PLACE( weapon_def_flags, 0x88 );   // u32; bit 0: automatic, it fires its pending shots by itself; bit 14: thrown
	PLACE( techn_heads, 0x2020 );      // head[]; the count follows at +0xc
	PLACE( head_size, 0x160 );
	PLACE( head_weapons, 0x70 );   // weapon*[]; the count follows at +0xc
	PLACE( head_node, 0xa8 );      // u32: the part of the model that turns
	PLACE( head_azimuth, 0xe8 );   // float rad from the hull's forward, negative left
	PLACE( head_elevation, 0xf0 ); // float rad, positive is gun down
	PLACE( head_middle, 0xe0 );    // float rad: middle of its traverse, then half of the traverse
	PLACE( head_half, 0xe4 );
	PLACE( head_lowest, 0xf8 ); // float limits of head_elevation
	PLACE( head_highest, 0xfc );
	PLACE( head_manned, 0x14a );     // u8
	PLACE( techn_places, 0x2050 );   // place[]; the count follows at +0xc
	PLACE( techn_given_up, 0x3c59 ); // u8: damaged beyond use, its crew leaves it
	PLACE( place_flags, 0x28 );      // u32: 0x400 for a rider on the hull
	PLACE( place_kind, 0x2c );       // u32: 5 for a passenger
	PLACE( place_size, 0x190 );
	PLACE( place_out, 0x80 );       // u8: he stands in the open hatch
	PLACE( place_name, 0xb0 );      // char* "wp_gunner"
	PLACE( place_head, 0xcc );      // u32 index of its head; no head when it is not below the head count
	PLACE( place_node, 0x58 );      // u32 its seat in the model, ~0 for none
	PLACE( place_closed, 0x89 );    // u8: nobody may take it
	PLACE( place_priority, 0xe0 );  // float: how much the crew needs it
	PLACE( place_soldier, 0xe8 );   // human* who sits there
	PLACE( place_weapons, 0x110 );  // weapon*[] he serves that are on no head, such as smoke launchers; the count follows at +0xc
	PLACE( weapon_fetch, 0xf0 );    // float seconds until the loader has the round
	PLACE( weapon_reload, 0xf4 );   // float seconds from then on
	PLACE( weapon_motion, 0x16c );  // u32 index of the loading animation in techn_motions
	PLACE( weapon_hatch, 0x1c3 );   // u8: only a man in the open hatch can use it
	PLACE( techn_motions, 0x3b50 ); // motion[]; the count follows at +0xc
	PLACE( motion_size, 0x140 );
	PLACE( motion_steps, 0x110 ); // step*; the count follows at +0xc
	PLACE( motion_time, 0x128 );  // float s since its start
	PLACE( motion_shell, 0x134 ); // u32 shell index, ~0 while it does not run
	PLACE( motion_step_size, 0x28 );
	PLACE( motion_step_start, 0x14 ); // float s
	PLACE( weapon_loaded, 0xf8 );     // u32 shell index; no shell when it is not below the shell count
	PLACE( weapon_loading, 0xfc );    // u32 shell index on its way into the weapon
	PLACE( weapon_last, 0x100 );      // u32 shell index of the last shot
	PLACE( weapon_requested, 0x104 ); // u32 shell index the crew loads now; ammo() sets it, one round uses it up
	PLACE( weapon_shots, 0x11c );     // u32 total shots; +4 shots of this burst
	PLACE( weapon_pending, 0x130 );   // u32 shots still to fire
	PLACE( weapon_target, 0x148 );    // unit*, may be null

	// i_techn: damage. A part of the model that a hit can break has a level; other fields say what no longer works
	PLACE( techn_parts_map, 0x17b8 ); // tree of nodes: left, parent, right, then the fields below
	PLACE( parts_node_nil, 0x19 );    // u8: no node
	PLACE( parts_node_parts, 0x28 );  // part[]
	PLACE( parts_node_count, 0x34 );  // u32
	PLACE( part_size, 0x78 );
	PLACE( part_handler, 0x50 ); // the function that takes its hits; it tells the kind of part
	PLACE( part_level, 0x5c );   // float 0 intact .. 1 broken
	PLACE( part_hit, 0x60 );     // float, the hit of this step
	PLACE( part_index, 0x64 );   // u32
	PLACE( part_broken, 0x70 );  // u8
	PLACE( part_turret, 0x6b1e0 );
	PLACE( part_gun_mechanism, 0x6ace0 );
	PLACE( part_battery, 0x6b4f0 );
	PLACE( part_ammo, 0x6b570 );
	PLACE( part_engine, 0x6c690 );
	PLACE( part_engine2, 0x6d830 );
	PLACE( part_fuel, 0x6b810 );
	PLACE( part_radio, 0x6cc80 );
	PLACE( part_transmission, 0x6caf0 );
	PLACE( part_weapon, 0x6d140 );
	PLACE( part_sight, 0x6d000 );
	PLACE( part_autoloader, 0x6d770 );
	PLACE( techn_engine_damage, 0x1adc ); // float, 2 is destroyed
	PLACE( techn_engine_broken, 0x1b0c ); // u8, then the transmission and the gearbox
	PLACE( techn_battery, 0x1aa8 );       // float, 0 when it is hit
	PLACE( techn_fuel, 0x19d8 );          // double, then the size of the tanks
	PLACE( techn_fuel_holes, 0x1af8 );    // u32; +4 u8: the fuel burns
	PLACE( techn_fuel_out, 0x1b09 );      // u8
	PLACE( techn_autoloader, 0x129c );    // float, its damage
	PLACE( techn_has_radio, 0x3c6f );     // u8: a radio that works
	PLACE( techn_fire_control, 0x3c6b );  // u8: it is broken
	PLACE( techn_lost_wheel, 0x3c61 );    // u8: it cannot move
	PLACE( techn_why_given_up, 0x3a68 );  // const char*
	PLACE( techn_burns, 0x3c06 );         // u8
	PLACE( techn_fire_time, 0x185c );     // float s
	PLACE( techn_fire_groups, 0x17cc );   // u32 mask of the parts that burn
	PLACE( techn_flames, 0x17d8 );        // flame[]; the count follows at +0xc
	PLACE( flame_size, 0x14 );            // +4 u32 its effect, ~0 for none; +0x10 u8
	PLACE( techn_fire_end, 0x17dd50 );    // adv_physic: void( techn ): stops the smoke and the other flames
	PLACE( effects, 0x20bf40 );           // adv_physic: the effects object
	PLACE( effects_vt_stop, 0x20 );       // void( effects, u32 effect )
	PLACE( techn_wheels, 0x18d8 );        // wheel[]; the count follows at +0xc
	PLACE( wheel_size, 0x2f0 );
	PLACE( wheel_side, 0x10 );     // float m from the middle of the hull, positive right
	PLACE( wheel_track, 0x130 );   // the track it carries, or null
	PLACE( wheel_radius, 0x17c );  // float m
	PLACE( wheel_spring, 0x188 );  // float, weaker with each hit
	PLACE( wheel_damage, 0x27c );  // float 0..1
	PLACE( wheel_off, 0x2de );     // u8
	PLACE( techn_tracks, 0x18f0 ); // track[]; the count follows at +0xc
	PLACE( track_size, 0x410 );
	PLACE( track_off, 0x1cd );          // u8
	PLACE( track_repair, 0x190 );       // float: the crew's work on it; it is on again at techn_track_work
	PLACE( track_wheels, 0x350 );       // { wheel*, u64 }[]
	PLACE( techn_track_work, 0x1d00 );  // float
	PLACE( head_speeds, 0xb4 );         // float[3] rad/s: now, with power, by hand
	PLACE( head_recoil, 0x140 );        // u32: 0 works, 1 damaged, 2 broken
	PLACE( head_broken, 0x14b );        // u8: the turret does not turn
	PLACE( weapon_broken, 0x1c7 );      // u8
	PLACE( techn_hits, 0x14d4 );        // u32 count of the hits of this step, then at +0x20 of their effects
	PLACE( techn_take_hits, 0x77660 );  // adv_physic: void( techn ): applies them
	PLACE( unit_vt_blast, 0x298 );      // void( unit, int kind, source*, i64, sphere* ): near explosions, flames
	PLACE( techn_vt_wave, 0x780 );      // void( techn, source*, u32, float* point, float )
	PLACE( techn_vt_splinters, 0xb30 ); // void( techn, source*, u64, float* point, float, int, u32 )
	PLACE( human_vt_hit, 0x290 );       // void( human, hit*, int kind, source*, int )
	PLACE( human_vt_wave, 0x8a0 );      // void( human, float*, float, u64 ): the wave of an explosion
	PLACE( shell_stock, 0x14 );         // u32 rounds of a full stock

	// sights. A sight handle is an index into the types of i_sightman
	PLACE( techn_sights, 0x1ff0 ); // sight[]; the count follows at +0xc
	PLACE( sight_size, 0x60 );
	PLACE( sight_camera, 0x10 );         // u32 node, ~0 for none: its matrix looks through the sight
	PLACE( sight_type, 0x28 );           // u32 handle
	PLACE( place_sight, 0xd4 );          // u32 index of the sight he uses now
	PLACE( place_sight_group, 0xdc );    // u32 index in techn_sight_groups
	PLACE( techn_sight_groups, 0x2008 ); // group[]; the count follows at +0xc
	PLACE( sight_group_size, 0x48 );
	PLACE( sight_group_first, 0x08 );  // u32 index in techn_sights, then the count
	PLACE( place_hatch_node, 0x5c );   // u32
	PLACE( sightman_vt_type, 0x28 );   // type* ( sightman, u32 handle )
	PLACE( sight_type_name, 0x58 );    // char* "m38"
	PLACE( sight_type_fov, 0x60 );     // float rad, then the lowest and the highest magnification
	PLACE( weapon_fire_node, 0x70 );   // u32: the shell starts here when it is not ~0, else at weapon_node
	PLACE( shell_def_drag, 0xec );     // float 1/s
	PLACE( shell_def_wind, 0xfc );     // float: how much of the wind it takes
	PLACE( shell_def_spread, 0xf4 );   // float, sideways and then up
	PLACE( weapon_def_spread, 0x110 ); // float factor on it
	PLACE( weatherman_wind, 0x1c0 );   // i_weatherman, float[4]: direction and speed

	// i_coldet: the engine's own ray test against the ground, the buildings and the models of the units
	PLACE( coldet_vt_ray, 0x28 ); // bool ray( coldet, float from_to[8], ray_result*, u32 flags, unit* skip, unit* skip )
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
	PLACE( body_unit, 0x98 ); // unit*, null for a building or a tree

	// i_shellphys: the shells in the air
	PLACE( shellphys_shells, 0x450 ); // shell[]; the count follows at +0xc
	PLACE( flying_size, 0x230 );
	PLACE( flying_start, 0x10 );    // float[4], then the direction, the position and the velocity
	PLACE( flying_shooter, 0x1a8 ); // unit*
	PLACE( flying_time, 0x1d0 );    // float s

	// i_visman: what the player's side knows of each unit
	PLACE( visman_records, 0x168 ); // record[]; the count follows at +0xc
	PLACE( record_size, 0x140 );
	PLACE( record_marker, 0x20 ); // float[4]: where the map shows a contact or the last known place
	PLACE( record_unit, 0xf0 );
	PLACE( record_enemy, 0x11d );    // u8
	PLACE( record_gone, 0x120 );     // u8
	PLACE( record_level, 0x123 );    // u8: 0 unknown, 1 a contact, 2 and 3 seen, 4 lost
	PLACE( record_seen, 0x124 );     // u8: seen at least once
	PLACE( visman_show_all, 0x1cc ); // u8: the option of the game that shows every enemy
	PLACE( visman_replay, 0x1cf );   // u8 in the statistics, and u8 in a replay
	PLACE( gamespec_area, 0x130 );   // float[4] of the battle: least x and z, greatest x and z

	// texts of the game: textman = objman->vt[objman_vt_texts]( objman )
	PLACE( objman_vt_texts, 0x110 );
	PLACE( texts_vt_get, 0x08 );    // const char* get( texts, const char* key, u32 index, 0 )
	PLACE( shell_def_text, 0x108 ); // char* key of its texts: 0 the full name, 1 the short name, 2 the kind

	// i_human: a soldier. His think runs in every step while he is on foot and free.
	PLACE( human_think_calls, 0x10fef0 ); // adv_physic: each "call think( human, dt )" in the soldier steps
	PLACE( human_attack_call, 0x1090e0 ); // adv_physic: "call attack( human, dt )", his weapons in one step, on the main thread
	PLACE( human_launch, 0x107e90 );      // adv_physic: void( human, u32 weapon, 1, u32 first ): the shot itself, along human_aim
	PLACE( human_animations, 0x20be68 );  // adv_physic: i_animch*
	PLACE( animch_vt_time, 0x90 );        // float( animch, u32 animation ): seconds into it, -1 while it blends in
	PLACE( animch_vt_length, 0x98 );
	PLACE( animch_vt_marker, 0xf0 );     // float: the moment a grenade leaves the hand
	PLACE( animch_vt_pose, 0x128 );      // u32: the pose bits it plays
	PLACE( human_animation, 0x2628 );    // u32
	PLACE( human_vt_fit, 0x418 );        // bool fit( human )
	PLACE( human_vt_ready, 0x618 );      // bool ready( human ): he can work at his place
	PLACE( human_vt_mount, 0x628 );      // void( human, techn*, u32 place ): he walks to it and gets in
	PLACE( human_vtable, 0x1d3a88 );     // adv_physic
	PLACE( human_vt_link, 0x740 );       // i32 link( human, char* name ): the index of a point on his body, -1 without it
	PLACE( human_vt_link_place, 0x648 ); // u8 ( human, u32 link, float matrix[16], u8 1, u8 1 ): in the space of human_matrix
	PLACE( human_matrix, 0x8e0 );        // float[16]
	PLACE( human_vt_leave, 0x5d8 );      // void( human, techn*, float delay, u8 at_exit, char force )
	PLACE( human_set_busy, 0x89190 );    // adv_physic: void( human, float seconds, object* cause, const char* reason )
	PLACE( human_set_target, 0x7e330 );  // adv_physic: void( human, unit* ); null clears the fire target
	PLACE( human_reload, 0x107440 );     // adv_physic: void( human, u32 weapon, u32 shell, u32 charge )
	PLACE( human_muzzle, 0x10dcb0 );     // adv_physic: float* ( human, float out[4], 0 ); needs a first weapon
	PLACE( human_health, 0x7f8 );        // float, 1 is fit
	PLACE( human_goal, 0xa30 );          // float[4]: the point he goes to while human_busy is above zero
	PLACE( human_aim, 0xc10 );           // float[4]: the aim point minus the muzzle
	PLACE( human_pose, 0x2680 );         // u32 pose and gait bits; the think writes them in every step
	PLACE( human_weapon, 0x26f0 );       // u32 index of the weapon in use
	PLACE( human_yaw, 0x27ec );          // float rad, 0 is +z, pi/2 is +x
	PLACE( human_lying, 0x2808 );        // float 0 upright .. 1 lying
	PLACE( human_busy, 0x29bc );         // float seconds left of the walk to human_goal; -1 ends it
	PLACE( human_fire_pose, 0x2b6c );    // float seconds he holds the firing pose
	PLACE( human_suppression, 0x2b20 );  // float: above 1 he lies in panic; fire near him raises it
	PLACE( human_aim_hold, 0x2c90 );     // float seconds he keeps turned along human_aim
	PLACE( human_target_pause, 0x2c98 ); // float seconds his AI chooses no target
	PLACE( human_on_foot, 0x32f9 );      // u8
	PLACE( human_leaving, 0x3477 );      // u8: he gets out of his vehicle after a delay
	PLACE( human_secondary, 0x347b );    // u8: the weapon in use is not the first
	PLACE( human_aimed, 0x347c );        // u8: he faces along human_aim
	PLACE( human_target, 0x3530 );       // unit*
	PLACE( human_vehicle, 0x35a8 );      // techn* he sits in
	PLACE( human_scripted, 0x3f38 );     // u8: a scripted move runs
	PLACE( human_weapons, 0x4160 );      // weapon[], one after the other; the count follows at +0xc
	PLACE( human_weapon_size, 0x200 );
	PLACE( human_shells, 0x4178 );  // shell[] as techn_shells
	PLACE( human_turning, 0x4308 ); // u8: his body is far off the aim, shots wait

	// i_intereff: the interface of a battle
	PLACE( intereff_mode, 0x350 );        // u32: 0 deployment, 1 and 2 battle, 3 statistics
	PLACE( intereff_speed_up, 0x3bc );    // u32 levels of time speed it adds each half second
	PLACE( intereff_vt_pace, 0xc0 );      // u8 pace( intereff, int ), for the mission script: 0 pause, 1 normal, 2 fast
	PLACE( gamespec_vt_set_speed, 0xa0 ); // void( gamespec, int ): the level of time speed, -3..10
	PLACE( gamespec_vt_speed, 0xa8 );     // int( gamespec )
	PLACE( intereff_menu, 0x1005 );       // u8 the menu of the Escape key is open
	PLACE( intereff_deployment, 0x1009 ); // u8, and at +1 its start
	PLACE( intereff_ended, 0x100c );      // u8 the battle is over
	PLACE( intereff_question, 0xf18 );    // u32 the message box, 7 for none
	PLACE( intereff_leaving, 0xeec );     // u32 stage of the save before it leaves the battle, 0 for none
	PLACE( mapeff_shown, 0x288 );         // i_mapeff, u8: the map or the briefing covers the screen

	// i_gamecam: the free camera
	PLACE( gamecam_vt_to_map, 0x98 ); // u8 to_map( gamecam ): 1 when the camera is so high, or low, that the game shows the map, or hides it
	PLACE( gamecam_vt_attach, 0x58 ); // void attach( gamecam, unit* or null, 0 )
	PLACE( gamecam_move, 0x190 );     // float[6] move and turn rates from the camera keys
	inline constexpr size_t gamecam_move_size = 6 * sizeof( float );
	PLACE( gamecam_yaw, 0x1f0 );      // float rad, 0 looks along +z, pi/2 along +x
	PLACE( gamecam_pitch, 0x1f4 );    // float rad, positive looks down
	PLACE( gamecam_position, 0x200 ); // float[3]
	PLACE( gamecam_right, 0x2b0 );    // float[3] of the matrix the renderer got; +0x10 is up
	PLACE( gamecam_forward, 0x2d0 );  // float[3]
	PLACE( gamecam_eye, 0x2e0 );      // float[3]
	PLACE( gamecam_target, 0x408 );   // unit* the camera is attached to
	PLACE( gamecam_height, 0x3dc );   // float metres above the ground; the game sets the eye's y from it

	PLACE( gamecam_clear_call, 0x32f08 ); // basic_game, in the tick: "call clear( gamecam, float eye[4] )" moves the eye out of units and walls
	PLACE( gamecam_fov, 0x3d8 );          // float rad, the vertical field of view

	// i_simplefont and i_lines2d: 2D drawing in screen pixels, inside a "render" message
	PLACE( font_vt_color, 0x18 );               // void color( font, u32 argb, 0 )
	PLACE( font_vt_text, 0x20 );                // void text( font, int x, int y, const char*, float scale, u8, float, char )
	PLACE( font_vt_measure, 0x28 );             // void measure( font, int out[4], const char*, float scale, float, u32 length, u8 ): width at [2], height at [3]
	PLACE( font_vt_face, 0x40 );                // u32 face( font, const char* name )
	PLACE( font_vt_select, 0x48 );              // void select( font, u32 face )
	PLACE( font_vt_flush, 0x60 );               // void flush( font )
	PLACE( font_vt_matrix, 0x78 );              // float* matrix( font ): pixels to view, [0] = 2 / width, [5] = -2 / height
	PLACE( font_vt_align, 0x98 );               // void align( font, u32 )
	inline constexpr char font_face[] = "head"; // the face of the battle clock
	struct face
	{
		const char* name;
		float       height, below; // pixels; the face serves text sizes below this one
	};
	inline constexpr face font_faces[] = { { "micro", 15, 17 }, { "regular", 25, 1e9f } };
	PLACE( lines_vt_fill, 0x40 );   // void fill( lines, u32 argb ): the colour of polygons
	PLACE( lines_vt_shape, 0x68 );  // void shape( lines, float points[][4], u32 count ): a filled convex polygon
	PLACE( lines_vt_begin, 0x18 );  // void begin( lines, u32 kind, u32 argb, float width )
	PLACE( lines_vt_matrix, 0x78 ); // void matrix( lines, float* )
	PLACE( lines_vt_end, 0x98 );    // void end( lines, 0 )
	PLACE( lines_vt_line, 0xb0 );   // void line( lines, float a[4], float b[4] )

	// i_landbase
	PLACE( landbase_vt_range, 0x40 );  // float range( landbase )
	PLACE( landbase_vt_height, 0xb0 ); // float height( landbase, float point[4] )
	PLACE( landbase_vt_ray, 0xb8 );    // bool ray( landbase, float point[4] in and out, float dir[4], float range, 0 )
} // namespace build

#endif

namespace build
{
	// The field at an offset of an engine object.
	template <typename T>
	T& at( void* base, uintptr_t offset )
	{
		if ( offset >= none )
		{
			thread_local char empty[64];
			return *( T* )memset( empty, 0, sizeof empty );
		}
		return *( T* )( ( char* )base + offset );
	}

	// An address in a library, or null when its place is not found.
	inline char* address( char* library, uintptr_t place )
	{
		return library && place < none ? library + place : nullptr;
	}

#ifdef _WIN64
	// Stands in for a function that is not found. The caller cleans the stack up, so it fits all of them. It returns 0 and 0.0f.
	__attribute__( ( naked ) ) inline void nothing()
	{
		asm( "xorl %eax, %eax\n\txorps %xmm0, %xmm0\n\tret" );
	}
#endif

	// A virtual function of an engine object.
	template <typename F>
	F slot( void* object, uintptr_t offset )
	{
#ifdef _WIN64
		if ( offset >= none )
		{
			return ( F )nothing;
		}
#endif
		return ( F )at<void*>( at<void*>( object, 0 ), offset );
	}
} // namespace build
