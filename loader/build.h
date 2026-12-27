// Every address and offset of the 64-bit engine lives in this file, those of the 32-bit one in build32.h.
#pragma once

#ifndef _WIN64
	#include "build32.h"
#else

	#include <cstdint>
	#include <cstring>

namespace build
{
	struct library
	{
		const char* name;
		uint32_t    timestamp; // PE TimeDateStamp
		uint32_t    image_size;
	};

	// Addresses and offsets that change between 64-bit builds of GRAVITECH3 6.02.
	struct fields
	{
		uintptr_t objman_global;
		uintptr_t input_key;
		uintptr_t input_button;
		uintptr_t techn_size;
		uintptr_t human_size;
		uintptr_t techn_drive_calls[2];
		uintptr_t techn_pillbox_call[1];
		uintptr_t plane_steer_call[1];
		uintptr_t helicopter_avoid[1];
		uintptr_t helicopter_call[1];
		uintptr_t map_edge;
		uintptr_t techn_turn;
		uintptr_t techn_multiply;
		uintptr_t techn_carry;
		uintptr_t techn_carry_calls[3];
		uintptr_t techn_vtable;
		uintptr_t techn_fire_round;
		uintptr_t techn_fire_burst;
		uintptr_t physic_weapons;
		uintptr_t model_nodes;
		uintptr_t part_turret;
		uintptr_t part_gun_mechanism;
		uintptr_t part_battery;
		uintptr_t part_ammo;
		uintptr_t part_engine;
		uintptr_t part_engine2;
		uintptr_t part_fuel;
		uintptr_t part_radio;
		uintptr_t part_transmission;
		uintptr_t part_weapon;
		uintptr_t part_sight;
		uintptr_t part_autoloader;
		uintptr_t techn_fire_end;
		uintptr_t effects;
		uintptr_t techn_take_hits;
		uintptr_t techn_take_hits_call[1];
		uintptr_t human_think_calls[3];
		uintptr_t human_attack_call[1];
		uintptr_t human_launch;
		uintptr_t human_animations;
		uintptr_t human_vtable;
		uintptr_t human_set_busy;
		uintptr_t human_set_target;
		uintptr_t human_reload;
		uintptr_t human_muzzle;
		uintptr_t human_busy;
		uintptr_t human_fire_pose;
		uintptr_t human_suppression;
		uintptr_t human_aim_hold;
		uintptr_t human_target_pause;
		uintptr_t human_on_foot;
		uintptr_t human_leaving;
		uintptr_t human_secondary;
		uintptr_t human_aimed;
		uintptr_t human_target;
		uintptr_t human_vehicle;
		uintptr_t human_scripted;
		uintptr_t human_weapons;
		uintptr_t human_shells;
		uintptr_t human_turning;
		uintptr_t gamecam_clear_call;
	};

	struct release
	{
		const char* name;
		library     libraries[16];
		fields      values;
	};

	inline constexpr release releases[] = {
		{
				// GRAVITECH3 6.02, "Dec 27 2026 00:49:33 final release"
				"Dec 27 2026",
				{
						{ "adv_game.codelib", 0x6b304576, 0x274000 },
						{ "adv_interf.codelib", 0x6b304516, 0xde000 },
						{ "adv_opgame.codelib", 0x6b304567, 0x1dc000 },
						{ "adv_physic.codelib", 0x6b304534, 0x4a5000 },
						{ "adv_qbattle.codelib", 0x6b30450d, 0x6f000 },
						{ "adv_render.codelib", 0x6b30447b, 0xf2000 },
						{ "base_encycl.codelib", 0x6b30445c, 0x52000 },
						{ "base_main.codelib", 0x6b304497, 0x71000 },
						{ "base_shell.codelib", 0x6b3044a6, 0xe1000 },
						{ "base_updater.codelib", 0x6b304426, 0x44000 },
						{ "basic_game.codelib", 0x6b304559, 0x1eb000 },
						{ "basic_input.codelib", 0x6b304476, 0x30000 },
						{ "basic_physic.codelib", 0x6b3044e9, 0x90000 },
						{ "basic_render.codelib", 0x6b30446e, 0x124000 },
						{ "basic_sound.codelib", 0x6b304439, 0x3c000 },
						{ "basic_steam.codelib", 0x6b304429, 0x18000 },
				},
				{
						.objman_global        = 0xd3468,
						.input_key            = 0xb1b0,
						.input_button         = 0xb400,
						.techn_size           = 0x4590,
						.human_size           = 0x53a0,
						.techn_drive_calls    = { 0x15c357, 0x15c385 },
						.techn_pillbox_call   = { 0x15c23b },
						.plane_steer_call     = { 0x51fd2 },
						.helicopter_avoid     = { 0x16b9d3 },
						.helicopter_call      = { 0x15e8df },
						.map_edge             = 0x172b10,
						.techn_turn           = 0x124e0,
						.techn_multiply       = 0x123a0,
						.techn_carry          = 0x41550,
						.techn_carry_calls    = { 0x36659, 0x37080, 0x15307b },
						.techn_vtable         = 0x1d91e8,
						.techn_fire_round     = 0x199a10,
						.techn_fire_burst     = 0x19bce0,
						.physic_weapons       = 0x20be38,
						.model_nodes          = 0x20bf08,
						.part_turret          = 0x6b1e0,
						.part_gun_mechanism   = 0x6ace0,
						.part_battery         = 0x6b4f0,
						.part_ammo            = 0x6b570,
						.part_engine          = 0x6c690,
						.part_engine2         = 0x6d830,
						.part_fuel            = 0x6b810,
						.part_radio           = 0x6cc80,
						.part_transmission    = 0x6caf0,
						.part_weapon          = 0x6d140,
						.part_sight           = 0x6d000,
						.part_autoloader      = 0x6d770,
						.techn_fire_end       = 0x17d950,
						.effects              = 0x20bf40,
						.techn_take_hits      = 0x77660,
						.techn_take_hits_call = { 0x1485e2 },
						.human_think_calls    = { 0x8e14b, 0x904be, 0x94f38 },
						.human_attack_call    = { 0x96d3e },
						.human_launch         = 0x107e80,
						.human_animations     = 0x20be68,
						.human_vtable         = 0x1d3a08,
						.human_set_busy       = 0x89190,
						.human_set_target     = 0x7e330,
						.human_reload         = 0x107430,
						.human_muzzle         = 0x10dca0,
						.human_busy           = 0x29b0,
						.human_fire_pose      = 0x2b5c,
						.human_suppression    = 0x2b10,
						.human_aim_hold       = 0x2c80,
						.human_target_pause   = 0x2c88,
						.human_on_foot        = 0x32e9,
						.human_leaving        = 0x3467,
						.human_secondary      = 0x346b,
						.human_aimed          = 0x346c,
						.human_target         = 0x3520,
						.human_vehicle        = 0x3598,
						.human_scripted       = 0x3f28,
						.human_weapons        = 0x4150,
						.human_shells         = 0x4168,
						.human_turning        = 0x42f8,
						.gamecam_clear_call   = 0x32f08,
				},
		},
		{
				// GRAVITECH3 6.02, "Dec 18 2026 16:03:54 final release"
				"Dec 18 2026",
				{
						{ "adv_game.codelib", 0x6b253e19, 0x26a000 },
						{ "adv_interf.codelib", 0x6b253dcb, 0xdd000 },
						{ "adv_opgame.codelib", 0x6b253df7, 0x1db000 },
						{ "adv_physic.codelib", 0x6b253dc8, 0x48c000 },
						{ "adv_qbattle.codelib", 0x6b253dc6, 0x6e000 },
						{ "adv_render.codelib", 0x6b253d48, 0xf1000 },
						{ "base_encycl.codelib", 0x6b253d30, 0x52000 },
						{ "base_main.codelib", 0x6b253d4b, 0x64000 },
						{ "base_shell.codelib", 0x6b253d6f, 0xe0000 },
						{ "base_updater.codelib", 0x6b253cf9, 0x43000 },
						{ "basic_game.codelib", 0x6b253e06, 0x1e8000 },
						{ "basic_input.codelib", 0x6b253d3f, 0x2f000 },
						{ "basic_physic.codelib", 0x6b253d9c, 0x8e000 },
						{ "basic_render.codelib", 0x6b253d30, 0x123000 },
						{ "basic_sound.codelib", 0x6b253d0d, 0x3b000 },
						{ "basic_steam.codelib", 0x6b253cfc, 0x18000 },
				},
				{
						.objman_global        = 0xd2458,
						.input_key            = 0xaf70,
						.input_button         = 0xb1c0,
						.techn_size           = 0x3ff0,
						.human_size           = 0x5070,
						.techn_drive_calls    = { 0x149247, 0x149275 },
						.techn_pillbox_call   = { 0x14912b },
						.plane_steer_call     = { 0x51752 },
						.helicopter_avoid     = { 0x1587f3 },
						.helicopter_call      = { 0x14b6ff },
						.map_edge             = 0x15f900,
						.techn_turn           = 0x11ed0,
						.techn_multiply       = 0x11d90,
						.techn_carry          = 0x40d30,
						.techn_carry_calls    = { 0x35e01, 0x36828, 0x13ff6b },
						.techn_vtable         = 0x1c2ab0,
						.techn_fire_round     = 0x186f30,
						.techn_fire_burst     = 0x189200,
						.physic_weapons       = 0x201430,
						.model_nodes          = 0x2014c0,
						.part_turret          = 0x6a790,
						.part_gun_mechanism   = 0x6a290,
						.part_battery         = 0x6aaa0,
						.part_ammo            = 0x6ab20,
						.part_engine          = 0x6bc40,
						.part_engine2         = 0x6cde0,
						.part_fuel            = 0x6adc0,
						.part_radio           = 0x6c230,
						.part_transmission    = 0x6c0a0,
						.part_weapon          = 0x6c6f0,
						.part_sight           = 0x6c5b0,
						.part_autoloader      = 0x6cd20,
						.techn_fire_end       = 0x16a920,
						.effects              = 0x2014e8,
						.techn_take_hits      = 0x76c10,
						.techn_take_hits_call = { 0x1354ad },
						.human_think_calls    = { 0x89d9b, 0x8c0ee, 0x90ad8 },
						.human_attack_call    = { 0x92bbb },
						.human_launch         = 0xfd710,
						.human_animations     = 0x201460,
						.human_vtable         = 0x1bd6b0,
						.human_set_busy       = 0x86f30,
						.human_set_target     = 0x7d860,
						.human_reload         = 0xfccc0,
						.human_muzzle         = 0x102eb0,
						.human_busy           = 0x2994,
						.human_fire_pose      = 0x2b44,
						.human_suppression    = 0x2af8,
						.human_aim_hold       = 0x2c68,
						.human_target_pause   = 0x2c70,
						.human_on_foot        = 0x32d9,
						.human_leaving        = 0x3457,
						.human_secondary      = 0x345b,
						.human_aimed          = 0x345c,
						.human_target         = 0x3510,
						.human_vehicle        = 0x3588,
						.human_scripted       = 0x3f18,
						.human_weapons        = 0x4140,
						.human_shells         = 0x4158,
						.human_turning        = 0x42e8,
						.gamecam_clear_call   = 0x32c98,
				},
		},
	};

	inline fields active = releases[0].values;

	// base_shell: the one object manager of the process
	inline uintptr_t& objman_global = active.objman_global;

	inline constexpr uintptr_t array_count = 0xc; // u32 after the pointer of every engine array

	// i_objman
	inline constexpr uintptr_t objman_vt_find      = 0x48;   // void* find( objman, const char* key[2] )
	inline constexpr uintptr_t objman_objects      = 0xf0;   // void** values
	inline constexpr uintptr_t objman_object_count = 0xfc;   // u32
	inline constexpr uintptr_t objman_pass_pairs   = 0x2568; // { void* obj; handler fn }[]
	inline constexpr uintptr_t objman_pass_count   = 0x2574; // u32

	// every engine object
	inline constexpr uintptr_t object_name          = 0x08; // char[0x40] "class:instance"
	inline constexpr uintptr_t object_handlers      = 0x80; // handler[]
	inline constexpr uintptr_t object_handler_count = 0x8c; // u32
	inline constexpr uintptr_t object_handler_names = 0x98; // char*[]
	inline constexpr uintptr_t object_links         = 0xe0; // link[]
	inline constexpr uintptr_t object_link_count    = 0xe8; // u32
	inline constexpr uintptr_t link_size            = 0x30; // { char* cls; char* inst; void** slot; ... }

	// engine messages
	inline constexpr uintptr_t message_name = 0x08; // const char*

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
	inline constexpr uint32_t  record_released  = 0x100000;
	inline constexpr uintptr_t setinput_records = 0x18;                // input_record* in a "setinput" message
	inline constexpr uintptr_t setinput_count   = 0x20;                // u32
	inline uintptr_t&          input_key        = active.input_key;    // basic_input: void key( i_input*, u32 vk, bool down, u32 lparam )
	inline uintptr_t&          input_button     = active.input_button; // basic_input: void button( i_input*, u32 code, bool down )
	inline constexpr uintptr_t user_vt_dispatch = 0x18;                // i_user: void dispatch( user, input_record*, const char* control )
	inline constexpr uintptr_t winmes_message   = 0x18;                // u32 window message in a "winmes" message
	inline constexpr uintptr_t winmes_lparam    = 0x28;

	// i_select
	inline constexpr uintptr_t select_vt_set  = 0x50;  // void set( select, unit*, bool whole_squad, 0 )
	inline constexpr uintptr_t select_current = 0x460; // unit*

	// i_gamespec
	inline constexpr uintptr_t gamespec_player_side = 0x260; // u32, compare with unit_side

	// units: i_techn (vehicles, guns) and i_human
	inline constexpr uintptr_t unit_vt_is_human = 0xd0;
	inline constexpr uintptr_t unit_vt_is_techn = 0xd8;
	inline constexpr uintptr_t unit_vt_vehicle  = 0x5c0;             // i_human: techn* vehicle( human, int* seat )
	inline constexpr uintptr_t unit_name        = 0x50;              // char*
	inline constexpr uintptr_t unit_position    = 0x1c0;             // float[3], y is up
	inline constexpr uintptr_t unit_velocity    = 0x1e0;             // float[3], m/s
	inline constexpr uintptr_t unit_forward     = 0x270;             // float[3]; +0x260 is up, +0x280 right
	inline constexpr uintptr_t unit_side        = 0x820;             // u32
	inline uintptr_t&          techn_size       = active.techn_size; // bytes the game allocates for an i_techn
	inline uintptr_t&          human_size       = active.human_size; // and for an i_human

	// i_techn: what the driver writes each simulation step and the physics reads after it
	inline uintptr_t ( &techn_drive_calls )[2]     = active.techn_drive_calls;  // adv_physic: each "call ai_drive( techn, dt )" in the techn step
	inline uintptr_t ( &techn_pillbox_call )[1]    = active.techn_pillbox_call; // adv_physic: "call move( techn, dt )", the whole step of a pillbox
	inline constexpr uintptr_t techn_steer         = 0x1920;                    // float -1..1, wheels
	inline constexpr uintptr_t techn_lever_left    = 0x1924;                    // float, 1 released, lower pulled
	inline constexpr uintptr_t techn_lever_right   = 0x1928;
	inline constexpr uintptr_t techn_track_count   = 0x18fc; // u32, 2 for a tracked vehicle
	inline constexpr uintptr_t techn_gas           = 0x194c; // float 0..1
	inline constexpr uintptr_t techn_clutch        = 0x1950; // float, 1 disengaged
	inline constexpr uintptr_t techn_brake         = 0x1954; // float 0..1
	inline constexpr uintptr_t techn_rpm           = 0x1a1c; // float
	inline constexpr uintptr_t techn_rpm_idle      = 0x1a48; // float; the maximum follows it
	inline constexpr uintptr_t techn_neutral       = 0x1a10; // u32 index of the neutral gear
	inline constexpr uintptr_t techn_gear          = 0x1a60; // u32 index of the current gear
	inline constexpr uintptr_t techn_top_gear      = 0x1a68; // u32 index of the highest gear, 0 without an engine
	inline constexpr uintptr_t techn_running       = 0x1b00; // u8 engine runs
	inline constexpr uintptr_t techn_starter       = 0x1b0a; // u8
	inline constexpr uintptr_t techn_direction     = 0x1b18; // i32: 1 forward, 0 neutral, -1 reverse
	inline constexpr uintptr_t techn_sleep_timer   = 0x39d8; // float
	inline constexpr uintptr_t techn_steered_wheel = 0x3d71; // u8: it has a wheel that steers, so it cannot turn on the spot

	// i_techn: aircraft. The game flies them without physics: a plane turns to a direction, a helicopter goes to a point
	inline constexpr uintptr_t techn_aircraft       = 0x3ba0;                  // u32: 0 a ground vehicle, 1 to 3 a plane, 4 and 5 a helicopter
	inline constexpr uintptr_t techn_flight         = 0x3d74;                  // u32: 0 it flies; above that it leaves, falls or lands
	inline constexpr uintptr_t techn_beyond         = 0x3e67;                  // u8: it waits beyond the edge of the map
	inline constexpr uintptr_t techn_cruise         = 0x1ce4;                  // float m/s
	inline constexpr uintptr_t techn_task           = 0x3874;                  // u32, set by ai_drive in each step: 0 attack, 1 no order (an aircraft stands still), 2 move
	inline constexpr uintptr_t techn_flight_point   = 0x900;                   // float[4]: where a helicopter goes
	inline constexpr uintptr_t techn_flight_height  = 0x3a0c;                  // float m over the ground
	inline constexpr uintptr_t techn_hover          = 0x3c50;                  // u8: a helicopter holds at the point
	inline constexpr uintptr_t techn_bombs_free     = 0x3eb5;                  // u8: bombs may fall in the first pass too
	inline uintptr_t ( &plane_steer_call )[1]       = active.plane_steer_call; // adv_physic: "call steer( techn, command*, dt )"
	inline uintptr_t ( &helicopter_avoid )[1]       = active.helicopter_avoid; // adv_physic: "call avoid( techn, point, height, float nose[4], u8* ground )" in fly; a nose longer than 0.1 is the direction it faces
	inline uintptr_t ( &helicopter_call )[1]        = active.helicopter_call;  // adv_physic: "call fly( techn, dt )"
	inline constexpr uintptr_t plane_direction      = 0x10;                    // command: float[4], used when plane_by_direction is 1
	inline constexpr uintptr_t plane_speed          = 0x24;                    // float m/s
	inline constexpr uintptr_t plane_roll           = 0x28;                    // float rad/s, 0: it banks into its turns; the dive angle follows
	inline constexpr uintptr_t plane_by_direction   = 0x30;                    // u8; the next byte switches the ground avoidance off
	inline uintptr_t&          map_edge             = active.map_edge;         // adv_physic: float( void*, const float position[4] ): metres to the edge of the map
	inline constexpr uintptr_t techn_engine_request = 0x3bec;                  // u8; +1 keeps it
	inline constexpr uintptr_t techn_driver_present = 0x3bee;                  // u8, set by the AI driver each step
	inline constexpr uintptr_t techn_asleep         = 0x3c32;                  // u8: physics skipped
	inline constexpr uintptr_t unit_flags           = 0x808;                   // u32; bit 3: it fights, that is a fit crew is aboard, and an aircraft flies
	inline constexpr uintptr_t techn_carried        = 0x3c56;                  // u8
	inline constexpr uintptr_t techn_stood          = 0x3838;                  // float seconds since a towed gun last rolled: its gunner needs 1

	// i_techn: a gun its crew turns and pushes. ai_drive writes the first four in each step
	inline constexpr uintptr_t techn_rolling     = 0x3c29;                // u8: the crew rolls it now
	inline constexpr uintptr_t techn_roll_speed  = 0x3840;                // float m/s along forward
	inline constexpr uintptr_t techn_roll_turn   = 0x383c;                // float, positive left; the AI writes 0.5 either way
	inline constexpr uintptr_t techn_small_turn  = 0x3c5c;                // u8: the men stay at their places
	inline constexpr uintptr_t techn_trails_time = 0x108c;                // float seconds the men stay at the trails after a roll
	inline constexpr uintptr_t techn_manual      = 0x3bf7;                // u8: this gun can be turned by its crew
	inline constexpr uintptr_t techn_immobile    = 0x3bf8;                // u8: a mortar or a tripod gun: it does not roll, its crew carries it
	inline constexpr uintptr_t techn_pillbox     = 0x3bf9;                // u8: it stays where it is
	inline constexpr uintptr_t techn_fixed       = 0x3c6d;                // u8: it does not turn
	inline uintptr_t&          techn_turn        = active.techn_turn;     // adv_physic: void( float matrix[16], float rad ): turns an identity matrix about up
	inline uintptr_t&          techn_multiply    = active.techn_multiply; // adv_physic: void( float matrix[16], float by[16] )
	inline constexpr uintptr_t unit_matrix       = 0x100;
	inline uintptr_t&          techn_carry       = active.techn_carry;       // adv_physic: void( techn, float point[4], float direction[4] ): at most 20 m
	inline uintptr_t ( &techn_carry_calls )[3]   = active.techn_carry_calls; // adv_physic: every call of it, for the orders of the squad
	inline constexpr uintptr_t techn_push_men    = 0x39cc;                   // u32 men it takes to push it
	inline constexpr uintptr_t techn_turn_men    = 0x39d0;                   // u32 men it takes to turn it
	inline constexpr uintptr_t techn_push_speed  = 0x3a78;                   // float m/s
	inline constexpr uintptr_t techn_men         = 0x3864;                   // u32 fit men who can do it

	// i_techn: turrets and weapons
	inline uintptr_t&          techn_vtable      = active.techn_vtable;     // adv_physic
	inline constexpr uintptr_t techn_vt_place    = 0x148;                   // u32 place( techn, const char* name ): "wp_gunner"
	inline constexpr uintptr_t techn_vt_aim      = 0x5e8;                   // void aim( techn, u32 place, float dir[4], float hold, float, float, u8 no_wait, u8 hold_elevation )
	inline constexpr uintptr_t techn_vt_fire     = 0x5f0;                   // bool fire( techn, u32 place, u32 weapon, u32 shots, unit* target )
	inline constexpr uintptr_t techn_vt_hatch    = 0x688;                   // u8 hatch( techn, u32 place, u8 out ): sends him into the open hatch or back
	inline constexpr uintptr_t techn_vt_loaded   = 0x600;                   // bool loaded( techn, u32 place, u32 weapon, u32* shell )
	inline constexpr uintptr_t techn_vt_muzzle   = 0x620;                   // bool muzzle( techn, u32 place, u32 weapon, float out[4] )
	inline constexpr uintptr_t techn_vt_range    = 0x828;                   // void range( techn, u32 place, float metres ): sets the sight for the shell's drop
	inline uintptr_t&          techn_fire_round  = active.techn_fire_round; // adv_physic: void fire_round( techn, weapon*, 0, 0 )
	inline uintptr_t&          techn_fire_burst  = active.techn_fire_burst; // adv_physic: void fire_burst( techn, weapon*, u32 shots, unit* target ); it reads the target when weapon is the main gun
	inline constexpr uintptr_t techn_main_weapon = 0x1cbc;                  // u32 index of the main gun in techn_weapons
	inline constexpr uintptr_t techn_weapons     = 0x1d58;                  // weapon[], one after the other
	inline constexpr uintptr_t techn_weapon_size = 0x1e0;
	inline constexpr uintptr_t techn_fire_timer  = 0x37f0; // float, the engine sets 30 on a fire request
	inline constexpr uintptr_t techn_vt_ammo     = 0x5f8;  // void ammo( techn, u32 place, u32 weapon, u32 shell, float fuse, u32 variant, u8 )
	inline constexpr uintptr_t techn_shells      = 0x1d40; // shell[]; the count follows at +0xc
	inline constexpr uintptr_t shell_size        = 0x120;
	inline constexpr uintptr_t shell_def         = 0x00;                  // def*: +0xc8 is the name of the weapon it fits
	inline constexpr uintptr_t shell_def_name    = 0xb8;                  // char* "M3_M61"
	inline constexpr uintptr_t shell_def_weapon  = 0xc8;                  // char*
	inline constexpr uintptr_t shell_reserve     = 0x10;                  // u32 rounds in the hull
	inline constexpr uintptr_t shell_places      = 0x18;                  // u32 count of ready racks; u32 rounds in each follow
	inline constexpr uintptr_t shell_def_range   = 0x70;                  // float m, times weapon_def_speed: the farthest it goes
	inline constexpr uintptr_t shell_def_flags   = 0xc0;                  // u32; bit 15: it flies in a high arc
	inline constexpr uintptr_t shell_def_speeds  = 0x20;                  // float[] m/s, one for each charge
	inline constexpr uintptr_t shell_def_charges = 0xdc;                  // u32
	inline constexpr uintptr_t shell_def_drop    = 0xf0;                  // float m/s2: a shell falls half of it times the flight time squared
	inline constexpr uintptr_t weapon_def_speed  = 0x124;                 // float factor on the shell's speed
	inline constexpr uintptr_t weapon_charge     = 0x124;                 // u32 index of the charge in use
	inline uintptr_t&          physic_weapons    = active.physic_weapons; // adv_physic: i_weapons*, the flight tables
	inline constexpr uintptr_t weapons_vt_flight = 0x68;                  // float seconds( weapons, weapon def*, shell def*, float speed, float flat, float up, u8 high_arc, u8 1 ); 0 or less: out of range
	inline constexpr uintptr_t weapon_def        = 0x58;                  // def*: +0x80 is its name
	inline constexpr uintptr_t weapon_node       = 0x68;                  // u32: the muzzle in the model, ~0 for none
	inline uintptr_t&          model_nodes       = active.model_nodes;    // adv_physic: i_gobjects*
	inline constexpr uintptr_t nodes_vt_matrix   = 0xf8;                  // float* ( nodes, u32 node ): right, up, forward and position, four floats each
	inline constexpr uintptr_t nodes_vt_parent   = 0x168;                 // void( nodes, u32* out, u32 node ): ~0 above the last one
	inline constexpr uintptr_t weapon_def_name   = 0x80;                  // char*
	inline constexpr uintptr_t weapon_def_flags  = 0x88;                  // u32; bit 0: automatic, it fires its pending shots by itself; bit 14: thrown
	inline constexpr uintptr_t techn_heads       = 0x2020;                // head[]; the count follows at +0xc
	inline constexpr uintptr_t head_size         = 0x160;
	inline constexpr uintptr_t head_weapons      = 0x70; // weapon*[]; the count follows at +0xc
	inline constexpr uintptr_t head_node         = 0xa8; // u32: the part of the model that turns
	inline constexpr uintptr_t head_azimuth      = 0xe8; // float rad from the hull's forward, negative left
	inline constexpr uintptr_t head_elevation    = 0xf0; // float rad, positive is gun down
	inline constexpr uintptr_t head_middle       = 0xe0; // float rad: middle of its traverse, then half of the traverse
	inline constexpr uintptr_t head_half         = 0xe4;
	inline constexpr uintptr_t head_lowest       = 0xf8; // float limits of head_elevation
	inline constexpr uintptr_t head_highest      = 0xfc;
	inline constexpr uintptr_t head_manned       = 0x14a;  // u8
	inline constexpr uintptr_t techn_places      = 0x2050; // place[]; the count follows at +0xc
	inline constexpr uintptr_t techn_given_up    = 0x3c59; // u8: damaged beyond use, its crew leaves it
	inline constexpr uintptr_t place_flags       = 0x28;   // u32: 0x400 for a rider on the hull
	inline constexpr uintptr_t place_kind        = 0x2c;   // u32: 5 for a passenger
	inline constexpr uintptr_t place_size        = 0x190;
	inline constexpr uintptr_t place_out         = 0x80;   // u8: he stands in the open hatch
	inline constexpr uintptr_t place_name        = 0xb0;   // char* "wp_gunner"
	inline constexpr uintptr_t place_head        = 0xcc;   // u32 index of its head; no head when it is not below the head count
	inline constexpr uintptr_t place_node        = 0x58;   // u32 its seat in the model, ~0 for none
	inline constexpr uintptr_t place_closed      = 0x89;   // u8: nobody may take it
	inline constexpr uintptr_t place_priority    = 0xe0;   // float: how much the crew needs it
	inline constexpr uintptr_t place_soldier     = 0xe8;   // human* who sits there
	inline constexpr uintptr_t place_weapons     = 0x110;  // weapon*[] he serves that are on no head, such as smoke launchers; the count follows at +0xc
	inline constexpr uintptr_t weapon_fetch      = 0xf0;   // float seconds until the loader has the round
	inline constexpr uintptr_t weapon_reload     = 0xf4;   // float seconds from then on
	inline constexpr uintptr_t weapon_motion     = 0x16c;  // u32 index of the loading animation in techn_motions
	inline constexpr uintptr_t weapon_hatch      = 0x1c3;  // u8: only a man in the open hatch can use it
	inline constexpr uintptr_t techn_motions     = 0x3b50; // motion[]; the count follows at +0xc
	inline constexpr uintptr_t motion_size       = 0x140;
	inline constexpr uintptr_t motion_steps      = 0x110; // step*; the count follows at +0xc
	inline constexpr uintptr_t motion_time       = 0x128; // float s since its start
	inline constexpr uintptr_t motion_shell      = 0x134; // u32 shell index, ~0 while it does not run
	inline constexpr uintptr_t motion_step_size  = 0x28;
	inline constexpr uintptr_t motion_step_start = 0x14;  // float s
	inline constexpr uintptr_t weapon_loaded     = 0xf8;  // u32 shell index; no shell when it is not below the shell count
	inline constexpr uintptr_t weapon_loading    = 0xfc;  // u32 shell index on its way into the weapon
	inline constexpr uintptr_t weapon_last       = 0x100; // u32 shell index of the last shot
	inline constexpr uintptr_t weapon_requested  = 0x104; // u32 shell index the crew loads now; ammo() sets it, one round uses it up
	inline constexpr uintptr_t weapon_shots      = 0x11c; // u32 total shots; +4 shots of this burst
	inline constexpr uintptr_t weapon_pending    = 0x130; // u32 shots still to fire
	inline constexpr uintptr_t weapon_target     = 0x148; // unit*, may be null

	// i_techn: damage. A part of the model that a hit can break has a level; other fields say what no longer works
	inline constexpr uintptr_t techn_parts_map     = 0x17b8; // tree of nodes: left, parent, right, then the fields below
	inline constexpr uintptr_t parts_node_nil      = 0x19;   // u8: no node
	inline constexpr uintptr_t parts_node_parts    = 0x28;   // part[]
	inline constexpr uintptr_t parts_node_count    = 0x34;   // u32
	inline constexpr uintptr_t part_size           = 0x78;
	inline constexpr uintptr_t part_handler        = 0x50; // the function that takes its hits; it tells the kind of part
	inline constexpr uintptr_t part_level          = 0x5c; // float 0 intact .. 1 broken
	inline constexpr uintptr_t part_hit            = 0x60; // float, the hit of this step
	inline constexpr uintptr_t part_index          = 0x64; // u32
	inline constexpr uintptr_t part_broken         = 0x70; // u8
	inline uintptr_t&          part_turret         = active.part_turret;
	inline uintptr_t&          part_gun_mechanism  = active.part_gun_mechanism;
	inline uintptr_t&          part_battery        = active.part_battery;
	inline uintptr_t&          part_ammo           = active.part_ammo;
	inline uintptr_t&          part_engine         = active.part_engine;
	inline uintptr_t&          part_engine2        = active.part_engine2;
	inline uintptr_t&          part_fuel           = active.part_fuel;
	inline uintptr_t&          part_radio          = active.part_radio;
	inline uintptr_t&          part_transmission   = active.part_transmission;
	inline uintptr_t&          part_weapon         = active.part_weapon;
	inline uintptr_t&          part_sight          = active.part_sight;
	inline uintptr_t&          part_autoloader     = active.part_autoloader;
	inline constexpr uintptr_t techn_engine_damage = 0x1adc;                // float, 2 is destroyed
	inline constexpr uintptr_t techn_engine_broken = 0x1b0c;                // u8, then the transmission and the gearbox
	inline constexpr uintptr_t techn_battery       = 0x1aa8;                // float, 0 when it is hit
	inline constexpr uintptr_t techn_fuel          = 0x19d8;                // double, then the size of the tanks
	inline constexpr uintptr_t techn_fuel_holes    = 0x1af8;                // u32; +4 u8: the fuel burns
	inline constexpr uintptr_t techn_fuel_out      = 0x1b09;                // u8
	inline constexpr uintptr_t techn_autoloader    = 0x129c;                // float, its damage
	inline constexpr uintptr_t techn_has_radio     = 0x3c6f;                // u8: a radio that works
	inline constexpr uintptr_t techn_fire_control  = 0x3c6b;                // u8: it is broken
	inline constexpr uintptr_t techn_lost_wheel    = 0x3c61;                // u8: it cannot move
	inline constexpr uintptr_t techn_why_given_up  = 0x3a68;                // const char*
	inline constexpr uintptr_t techn_burns         = 0x3c06;                // u8
	inline constexpr uintptr_t techn_fire_time     = 0x185c;                // float s
	inline constexpr uintptr_t techn_fire_groups   = 0x17cc;                // u32 mask of the parts that burn
	inline constexpr uintptr_t techn_flames        = 0x17d8;                // flame[]; the count follows at +0xc
	inline constexpr uintptr_t flame_size          = 0x14;                  // +4 u32 its effect, ~0 for none; +0x10 u8
	inline uintptr_t&          techn_fire_end      = active.techn_fire_end; // adv_physic: void( techn ): stops the smoke and the other flames
	inline uintptr_t&          effects             = active.effects;        // adv_physic: the effects object
	inline constexpr uintptr_t effects_vt_stop     = 0x20;                  // void( effects, u32 effect )
	inline constexpr uintptr_t techn_wheels        = 0x18d8;                // wheel[]; the count follows at +0xc
	inline constexpr uintptr_t wheel_size          = 0x2f0;
	inline constexpr uintptr_t wheel_side          = 0x10;   // float m from the middle of the hull, positive right
	inline constexpr uintptr_t wheel_track         = 0x130;  // the track it carries, or null
	inline constexpr uintptr_t wheel_radius        = 0x17c;  // float m
	inline constexpr uintptr_t wheel_spring        = 0x188;  // float, weaker with each hit
	inline constexpr uintptr_t wheel_damage        = 0x27c;  // float 0..1
	inline constexpr uintptr_t wheel_off           = 0x2de;  // u8
	inline constexpr uintptr_t techn_tracks        = 0x18f0; // track[]; the count follows at +0xc
	inline constexpr uintptr_t track_size          = 0x410;
	inline constexpr uintptr_t track_off           = 0x1cd;                       // u8
	inline constexpr uintptr_t track_repair        = 0x190;                       // float: the crew's work on it; it is on again at techn_track_work
	inline constexpr uintptr_t track_wheels        = 0x350;                       // { wheel*, u64 }[]
	inline constexpr uintptr_t techn_track_work    = 0x1d00;                      // float
	inline constexpr uintptr_t head_speeds         = 0xb4;                        // float[3] rad/s: now, with power, by hand
	inline constexpr uintptr_t head_recoil         = 0x140;                       // u32: 0 works, 1 damaged, 2 broken
	inline constexpr uintptr_t head_broken         = 0x14b;                       // u8: the turret does not turn
	inline constexpr uintptr_t weapon_broken       = 0x1c7;                       // u8
	inline constexpr uintptr_t techn_hits          = 0x14d4;                      // u32 count of the hits of this step, then at +0x20 of their effects
	inline uintptr_t&          techn_take_hits     = active.techn_take_hits;      // adv_physic: void( techn ): applies them
	inline uintptr_t ( &techn_take_hits_call )[1]  = active.techn_take_hits_call; // adv_physic: "call take_hits( techn )"
	inline constexpr uintptr_t unit_vt_blast       = 0x298;                       // void( unit, int kind, source*, i64, sphere* ): near explosions, flames
	inline constexpr uintptr_t techn_vt_wave       = 0x780;                       // void( techn, source*, u32, float* point, float )
	inline constexpr uintptr_t techn_vt_splinters  = 0xb30;                       // void( techn, source*, u64, float* point, float, int, u32 )
	inline constexpr uintptr_t human_vt_hit        = 0x290;                       // void( human, hit*, int kind, source*, int )
	inline constexpr uintptr_t human_vt_wave       = 0x8a0;                       // void( human, float*, float, u64 ): the wave of an explosion
	inline constexpr uintptr_t shell_stock         = 0x14;                        // u32 rounds of a full stock

	// sights. A sight handle is an index into the types of i_sightman
	inline constexpr uintptr_t techn_sights       = 0x1ff0; // sight[]; the count follows at +0xc
	inline constexpr uintptr_t sight_size         = 0x60;
	inline constexpr uintptr_t sight_camera       = 0x10;   // u32 node, ~0 for none: its matrix looks through the sight
	inline constexpr uintptr_t sight_type         = 0x28;   // u32 handle
	inline constexpr uintptr_t place_sight        = 0xd4;   // u32 index of the sight he uses now
	inline constexpr uintptr_t place_sight_group  = 0xdc;   // u32 index in techn_sight_groups
	inline constexpr uintptr_t techn_sight_groups = 0x2008; // group[]; the count follows at +0xc
	inline constexpr uintptr_t sight_group_size   = 0x48;
	inline constexpr uintptr_t sight_group_first  = 0x08;  // u32 index in techn_sights, then the count
	inline constexpr uintptr_t place_hatch_node   = 0x5c;  // u32
	inline constexpr uintptr_t sightman_vt_type   = 0x28;  // type* ( sightman, u32 handle )
	inline constexpr uintptr_t sight_type_name    = 0x58;  // char* "m38"
	inline constexpr uintptr_t sight_type_fov     = 0x60;  // float rad, then the lowest and the highest magnification
	inline constexpr uintptr_t weapon_fire_node   = 0x70;  // u32: the shell starts here when it is not ~0, else at weapon_node
	inline constexpr uintptr_t shell_def_drag     = 0xec;  // float 1/s
	inline constexpr uintptr_t shell_def_wind     = 0xfc;  // float: how much of the wind it takes
	inline constexpr uintptr_t shell_def_spread   = 0xf4;  // float, sideways and then up
	inline constexpr uintptr_t weapon_def_spread  = 0x110; // float factor on it
	inline constexpr uintptr_t weatherman_wind    = 0x1c0; // i_weatherman, float[4]: direction and speed

	// i_coldet: the engine's own ray test against the ground, the buildings and the models of the units
	inline constexpr uintptr_t coldet_vt_ray = 0x28; // bool ray( coldet, float from_to[8], ray_result*, u32 flags, unit* skip, unit* skip )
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
	inline constexpr uintptr_t body_unit = 0x98; // unit*, null for a building or a tree

	// i_shellphys: the shells in the air
	inline constexpr uintptr_t shellphys_shells = 0x450; // shell[]; the count follows at +0xc
	inline constexpr uintptr_t flying_size      = 0x230;
	inline constexpr uintptr_t flying_start     = 0x10;  // float[4], then the direction, the position and the velocity
	inline constexpr uintptr_t flying_shooter   = 0x1a8; // unit*
	inline constexpr uintptr_t flying_time      = 0x1d0; // float s

	// i_visman: what the player's side knows of each unit
	inline constexpr uintptr_t visman_records  = 0x168; // record[]; the count follows at +0xc
	inline constexpr uintptr_t record_size     = 0x140;
	inline constexpr uintptr_t record_marker   = 0x20; // float[4]: where the map shows a contact or the last known place
	inline constexpr uintptr_t record_unit     = 0xf0;
	inline constexpr uintptr_t record_enemy    = 0x11d; // u8
	inline constexpr uintptr_t record_gone     = 0x120; // u8
	inline constexpr uintptr_t record_level    = 0x123; // u8: 0 unknown, 1 a contact, 2 and 3 seen, 4 lost
	inline constexpr uintptr_t record_seen     = 0x124; // u8: seen at least once
	inline constexpr uintptr_t visman_show_all = 0x1cc; // u8: the option of the game that shows every enemy
	inline constexpr uintptr_t visman_replay   = 0x1cf; // u8 in the statistics, and u8 in a replay
	inline constexpr uintptr_t gamespec_area   = 0x130; // float[4] of the battle: least x and z, greatest x and z

	// texts of the game: textman = objman->vt[objman_vt_texts]( objman )
	inline constexpr uintptr_t objman_vt_texts = 0x110;
	inline constexpr uintptr_t texts_vt_get    = 0x08;  // const char* get( texts, const char* key, u32 index, 0 )
	inline constexpr uintptr_t shell_def_text  = 0x108; // char* key of its texts: 0 the full name, 1 the short name, 2 the kind

	// i_human: a soldier. His think runs in every step while he is on foot and free.
	inline uintptr_t ( &human_think_calls )[3]     = active.human_think_calls; // adv_physic: each "call think( human, dt )" in the soldier steps
	inline uintptr_t ( &human_attack_call )[1]     = active.human_attack_call; // adv_physic: "call attack( human, dt )", his weapons in one step, on the main thread
	inline uintptr_t&          human_launch        = active.human_launch;      // adv_physic: void( human, u32 weapon, 1, u32 first ): the shot itself, along human_aim
	inline uintptr_t&          human_animations    = active.human_animations;  // adv_physic: i_animch*
	inline constexpr uintptr_t animch_vt_time      = 0x90;                     // float( animch, u32 animation ): seconds into it, -1 while it blends in
	inline constexpr uintptr_t animch_vt_length    = 0x98;
	inline constexpr uintptr_t animch_vt_marker    = 0xf0;                      // float: the moment a grenade leaves the hand
	inline constexpr uintptr_t animch_vt_pose      = 0x128;                     // u32: the pose bits it plays
	inline constexpr uintptr_t human_animation     = 0x2628;                    // u32
	inline constexpr uintptr_t human_vt_fit        = 0x418;                     // bool fit( human )
	inline constexpr uintptr_t human_vt_ready      = 0x618;                     // bool ready( human ): he can work at his place
	inline constexpr uintptr_t human_vt_mount      = 0x628;                     // void( human, techn*, u32 place ): he walks to it and gets in
	inline uintptr_t&          human_vtable        = active.human_vtable;       // adv_physic
	inline constexpr uintptr_t human_vt_link       = 0x740;                     // i32 link( human, char* name ): the index of a point on his body, -1 without it
	inline constexpr uintptr_t human_vt_link_place = 0x648;                     // u8 ( human, u32 link, float matrix[16], u8 1, u8 1 ): in the space of human_matrix
	inline constexpr uintptr_t human_matrix        = 0x8e0;                     // float[16]
	inline constexpr uintptr_t human_vt_leave      = 0x5d8;                     // void( human, techn*, float delay, u8 at_exit, char force )
	inline uintptr_t&          human_set_busy      = active.human_set_busy;     // adv_physic: void( human, float seconds, object* cause, const char* reason )
	inline uintptr_t&          human_set_target    = active.human_set_target;   // adv_physic: void( human, unit* ); null clears the fire target
	inline uintptr_t&          human_reload        = active.human_reload;       // adv_physic: void( human, u32 weapon, u32 shell, u32 charge )
	inline uintptr_t&          human_muzzle        = active.human_muzzle;       // adv_physic: float* ( human, float out[4], 0 ); needs a first weapon
	inline constexpr uintptr_t human_health        = 0x7f8;                     // float, 1 is fit
	inline constexpr uintptr_t human_goal          = 0xa30;                     // float[4]: the point he goes to while human_busy is above zero
	inline constexpr uintptr_t human_aim           = 0xc10;                     // float[4]: the aim point minus the muzzle
	inline constexpr uintptr_t human_pose          = 0x2680;                    // u32 pose and gait bits; the think writes them in every step
	inline constexpr uintptr_t human_weapon        = 0x26f0;                    // u32 index of the weapon in use
	inline constexpr uintptr_t human_yaw           = 0x27ec;                    // float rad, 0 is +z, pi/2 is +x
	inline constexpr uintptr_t human_lying         = 0x2808;                    // float 0 upright .. 1 lying
	inline uintptr_t&          human_busy          = active.human_busy;         // float seconds left of the walk to human_goal; -1 ends it
	inline uintptr_t&          human_fire_pose     = active.human_fire_pose;    // float seconds he holds the firing pose
	inline uintptr_t&          human_suppression   = active.human_suppression;  // float: above 1 he lies in panic; fire near him raises it
	inline uintptr_t&          human_aim_hold      = active.human_aim_hold;     // float seconds he keeps turned along human_aim
	inline uintptr_t&          human_target_pause  = active.human_target_pause; // float seconds his AI chooses no target
	inline uintptr_t&          human_on_foot       = active.human_on_foot;      // u8
	inline uintptr_t&          human_leaving       = active.human_leaving;      // u8: he gets out of his vehicle after a delay
	inline uintptr_t&          human_secondary     = active.human_secondary;    // u8: the weapon in use is not the first
	inline uintptr_t&          human_aimed         = active.human_aimed;        // u8: he faces along human_aim
	inline uintptr_t&          human_target        = active.human_target;       // unit*
	inline uintptr_t&          human_vehicle       = active.human_vehicle;      // techn* he sits in
	inline uintptr_t&          human_scripted      = active.human_scripted;     // u8: a scripted move runs
	inline uintptr_t&          human_weapons       = active.human_weapons;      // weapon[], one after the other; the count follows at +0xc
	inline constexpr uintptr_t human_weapon_size   = 0x200;
	inline uintptr_t&          human_shells        = active.human_shells;  // shell[] as techn_shells
	inline uintptr_t&          human_turning       = active.human_turning; // u8: his body is far off the aim, shots wait

	// i_intereff: the interface of a battle
	inline constexpr uintptr_t intereff_mode         = 0x350;  // u32: 0 deployment, 1 and 2 battle, 3 statistics
	inline constexpr uintptr_t intereff_speed_up     = 0x3bc;  // u32 levels of time speed it adds each half second
	inline constexpr uintptr_t intereff_vt_pace      = 0xc0;   // u8 pace( intereff, int ), for the mission script: 0 pause, 1 normal, 2 fast
	inline constexpr uintptr_t gamespec_vt_set_speed = 0xa0;   // void( gamespec, int ): the level of time speed, -3..10
	inline constexpr uintptr_t gamespec_vt_speed     = 0xa8;   // int( gamespec )
	inline constexpr uintptr_t intereff_menu         = 0x1005; // u8 the menu of the Escape key is open
	inline constexpr uintptr_t intereff_deployment   = 0x1009; // u8, and at +1 its start
	inline constexpr uintptr_t intereff_ended        = 0x100c; // u8 the battle is over
	inline constexpr uintptr_t intereff_question     = 0xf18;  // u32 the message box, 7 for none
	inline constexpr uintptr_t intereff_leaving      = 0xeec;  // u32 stage of the save before it leaves the battle, 0 for none
	inline constexpr uintptr_t mapeff_shown          = 0x288;  // i_mapeff, u8: the map or the briefing covers the screen

	// i_gamecam: the free camera
	inline constexpr uintptr_t gamecam_vt_to_map = 0x98;  // u8 to_map( gamecam ): 1 when the camera is so high, or low, that the game shows the map, or hides it
	inline constexpr uintptr_t gamecam_vt_attach = 0x58;  // void attach( gamecam, unit* or null, 0 )
	inline constexpr uintptr_t gamecam_move      = 0x190; // float[6] move and turn rates from the camera keys
	inline constexpr size_t    gamecam_move_size = 6 * sizeof( float );
	inline constexpr uintptr_t gamecam_yaw       = 0x1f0; // float rad, 0 looks along +z, pi/2 along +x
	inline constexpr uintptr_t gamecam_pitch     = 0x1f4; // float rad, positive looks down
	inline constexpr uintptr_t gamecam_position  = 0x200; // float[3]
	inline constexpr uintptr_t gamecam_right     = 0x2b0; // float[3] of the matrix the renderer got; +0x10 is up
	inline constexpr uintptr_t gamecam_forward   = 0x2d0; // float[3]
	inline constexpr uintptr_t gamecam_eye       = 0x2e0; // float[3]
	inline constexpr uintptr_t gamecam_target    = 0x408; // unit* the camera is attached to
	inline constexpr uintptr_t gamecam_height    = 0x3dc; // float metres above the ground; the game sets the eye's y from it

	inline uintptr_t&          gamecam_clear_call = active.gamecam_clear_call; // basic_game, in the tick: "call clear( gamecam, float eye[4] )" moves the eye out of units and walls
	inline constexpr uintptr_t gamecam_fov        = 0x3d8;                     // float rad, the vertical field of view

	// i_simplefont and i_lines2d: 2D drawing in screen pixels, inside a "render" message
	inline constexpr uintptr_t font_vt_color   = 0x18;   // void color( font, u32 argb, 0 )
	inline constexpr uintptr_t font_vt_text    = 0x20;   // void text( font, int x, int y, const char*, float scale, u8, float, char )
	inline constexpr uintptr_t font_vt_measure = 0x28;   // void measure( font, int out[4], const char*, float scale, float, u32 length, u8 ): width at [2], height at [3]
	inline constexpr uintptr_t font_vt_face    = 0x40;   // u32 face( font, const char* name )
	inline constexpr uintptr_t font_vt_select  = 0x48;   // void select( font, u32 face )
	inline constexpr uintptr_t font_vt_flush   = 0x60;   // void flush( font )
	inline constexpr uintptr_t font_vt_matrix  = 0x78;   // float* matrix( font ): pixels to view, [0] = 2 / width, [5] = -2 / height
	inline constexpr uintptr_t font_vt_align   = 0x98;   // void align( font, u32 )
	inline constexpr char      font_face[]     = "head"; // the face of the battle clock
	struct face
	{
		const char* name;
		float       height, below; // pixels; the face serves text sizes below this one
	};
	inline constexpr face      font_faces[]    = { { "micro", 15, 17 }, { "regular", 25, 1e9f } };
	inline constexpr uintptr_t lines_vt_fill   = 0x40; // void fill( lines, u32 argb ): the colour of polygons
	inline constexpr uintptr_t lines_vt_shape  = 0x68; // void shape( lines, float points[][4], u32 count ): a filled convex polygon
	inline constexpr uintptr_t lines_vt_begin  = 0x18; // void begin( lines, u32 kind, u32 argb, float width )
	inline constexpr uintptr_t lines_vt_matrix = 0x78; // void matrix( lines, float* )
	inline constexpr uintptr_t lines_vt_end    = 0x98; // void end( lines, 0 )
	inline constexpr uintptr_t lines_vt_line   = 0xb0; // void line( lines, float a[4], float b[4] )

	// i_landbase
	inline constexpr uintptr_t landbase_vt_range  = 0x40; // float range( landbase )
	inline constexpr uintptr_t landbase_vt_height = 0xb0; // float height( landbase, float point[4] )
	inline constexpr uintptr_t landbase_vt_ray    = 0xb8; // bool ray( landbase, float point[4] in and out, float dir[4], float range, 0 )
} // namespace build

#endif

namespace build
{
	// The field at an offset of an engine object.
	template <typename T>
	T& at( void* base, uintptr_t offset )
	{
#ifndef _WIN64
		if ( offset >= none )
		{
			thread_local char nothing[64];
			return *( T* )memset( nothing, 0, sizeof nothing );
		}
#endif
		return *( T* )( ( char* )base + offset );
	}

	// A virtual function of an engine object.
	template <typename F>
	F slot( void* object, uintptr_t offset )
	{
		return ( F )at<void*>( at<void*>( object, 0 ), offset );
	}
} // namespace build
