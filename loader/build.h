// Every address and offset of the engine lives in this file. It fits one build of the game.
#pragma once

#include <cstdint>

namespace build
{
	struct library
	{
		const char* name;
		uint32_t    timestamp; // PE TimeDateStamp
		uint32_t    image_size;
	};

	// GRAVITECH3 6.02, "Dec 18 2026 16:03:54 final release"
	inline constexpr library libraries[] = {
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
	};

	// base_shell: the one object manager of the process
	inline constexpr uintptr_t objman_global = 0xd2458;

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
		uint64_t    zero;
	};
	inline constexpr uint32_t  record_released  = 0x100000;
	inline constexpr uintptr_t setinput_records = 0x18;   // input_record* in a "setinput" message
	inline constexpr uintptr_t setinput_count   = 0x20;   // u32
	inline constexpr uintptr_t input_key        = 0xaf70; // basic_input: void key( i_input*, u32 vk, bool down, u32 lparam )
	inline constexpr uintptr_t input_button     = 0xb1c0; // basic_input: void button( i_input*, u32 code, bool down )
	inline constexpr uintptr_t user_vt_dispatch = 0x18;   // i_user: void dispatch( user, input_record*, const char* control )
	inline constexpr uintptr_t winmes_message   = 0x18;   // u32 window message in a "winmes" message
	inline constexpr uintptr_t winmes_lparam    = 0x28;

	// i_select
	inline constexpr uintptr_t select_vt_set  = 0x50;  // void set( select, unit*, bool whole_squad, 0 )
	inline constexpr uintptr_t select_current = 0x460; // unit*

	// i_gamespec
	inline constexpr uintptr_t gamespec_player_side = 0x260; // u32, compare with unit_side

	// units: i_techn (vehicles, guns) and i_human
	inline constexpr uintptr_t unit_vt_is_human = 0xd0;
	inline constexpr uintptr_t unit_vt_is_techn = 0xd8;
	inline constexpr uintptr_t unit_vt_vehicle  = 0x5c0;  // i_human: techn* vehicle( human, int* seat )
	inline constexpr uintptr_t unit_name        = 0x50;   // char*
	inline constexpr uintptr_t unit_position    = 0x1c0;  // float[3], y is up
	inline constexpr uintptr_t unit_velocity    = 0x1e0;  // float[3], m/s
	inline constexpr uintptr_t unit_forward     = 0x270;  // float[3]; +0x260 is up, +0x280 right
	inline constexpr uintptr_t unit_side        = 0x820;  // u32
	inline constexpr uintptr_t techn_size       = 0x3ff0; // bytes the game allocates for an i_techn
	inline constexpr uintptr_t human_size       = 0x5070; // and for an i_human

	// i_techn: what the driver writes each simulation step and the physics reads after it
	inline constexpr uintptr_t techn_drive_calls[]  = { 0x149247, 0x149275 }; // adv_physic: each "call ai_drive( techn, dt )" in the techn step
	inline constexpr uintptr_t techn_steer          = 0x1920;                 // float -1..1, wheels
	inline constexpr uintptr_t techn_lever_left     = 0x1924;                 // float, 1 released, lower pulled
	inline constexpr uintptr_t techn_lever_right    = 0x1928;
	inline constexpr uintptr_t techn_track_count    = 0x18fc; // u32, 2 for a tracked vehicle
	inline constexpr uintptr_t techn_gas            = 0x194c; // float 0..1
	inline constexpr uintptr_t techn_clutch         = 0x1950; // float, 1 disengaged
	inline constexpr uintptr_t techn_brake          = 0x1954; // float 0..1
	inline constexpr uintptr_t techn_rpm            = 0x1a1c; // float
	inline constexpr uintptr_t techn_rpm_idle       = 0x1a48; // float; the maximum follows it
	inline constexpr uintptr_t techn_neutral        = 0x1a10; // u32 index of the neutral gear
	inline constexpr uintptr_t techn_gear           = 0x1a60; // u32 index of the current gear
	inline constexpr uintptr_t techn_running        = 0x1b00; // u8 engine runs
	inline constexpr uintptr_t techn_starter        = 0x1b0a; // u8
	inline constexpr uintptr_t techn_direction      = 0x1b18; // i32: 1 forward, 0 neutral, -1 reverse
	inline constexpr uintptr_t techn_sleep_timer    = 0x39d8; // float
	inline constexpr uintptr_t techn_aircraft       = 0x3ba0; // u32, 0 for a ground vehicle
	inline constexpr uintptr_t techn_engine_request = 0x3bec; // u8; +1 keeps it
	inline constexpr uintptr_t techn_driver_present = 0x3bee; // u8, set by the AI driver each step
	inline constexpr uintptr_t techn_asleep         = 0x3c32; // u8: physics skipped
	inline constexpr uintptr_t techn_destroyed      = 0x3c56; // u8

	// i_techn: turrets and weapons
	inline constexpr uintptr_t techn_vtable      = 0x1c2ab0; // adv_physic
	inline constexpr uintptr_t techn_vt_place    = 0x148;    // u32 place( techn, const char* name ): "wp_gunner"
	inline constexpr uintptr_t techn_vt_aim      = 0x5e8;    // void aim( techn, u32 place, float dir[4], float hold, float, float, u8 no_wait, u8 hold_elevation )
	inline constexpr uintptr_t techn_vt_fire     = 0x5f0;    // bool fire( techn, u32 place, u32 weapon, u32 shots, unit* target )
	inline constexpr uintptr_t techn_vt_loaded   = 0x600;    // bool loaded( techn, u32 place, u32 weapon, u32* shell )
	inline constexpr uintptr_t techn_vt_muzzle   = 0x620;    // bool muzzle( techn, u32 place, u32 weapon, float out[4] )
	inline constexpr uintptr_t techn_vt_range    = 0x828;    // void range( techn, u32 place, float metres ): sets the sight for the shell's drop
	inline constexpr uintptr_t techn_fire_round  = 0x186f30; // adv_physic: void fire_round( techn, weapon*, 0, 0 )
	inline constexpr uintptr_t techn_fire_timer  = 0x37f0;   // float, the engine sets 30 on a fire request
	inline constexpr uintptr_t techn_vt_ammo     = 0x5f8;    // void ammo( techn, u32 place, u32 weapon, u32 shell, float fuse, u32 variant, u8 )
	inline constexpr uintptr_t techn_shells      = 0x1d40;   // shell[]; the count follows at +0xc
	inline constexpr uintptr_t shell_size        = 0x120;
	inline constexpr uintptr_t shell_def         = 0x00;     // def*: +0xc8 is the name of the weapon it fits
	inline constexpr uintptr_t shell_def_name    = 0xb8;     // char* "M3_M61"
	inline constexpr uintptr_t shell_def_weapon  = 0xc8;     // char*
	inline constexpr uintptr_t shell_reserve     = 0x10;     // u32 rounds in the hull
	inline constexpr uintptr_t shell_places      = 0x18;     // u32 count of ready racks; u32 rounds in each follow
	inline constexpr uintptr_t shell_def_speeds  = 0x20;     // float[] m/s, one for each charge
	inline constexpr uintptr_t shell_def_charges = 0xdc;     // u32
	inline constexpr uintptr_t shell_def_drop    = 0xf0;     // float m/s2: a shell falls half of it times the flight time squared
	inline constexpr uintptr_t weapon_def_speed  = 0x124;    // float factor on the shell's speed
	inline constexpr uintptr_t weapon_charge     = 0x124;    // u32 index of the charge in use
	inline constexpr uintptr_t physic_weapons    = 0x201430; // adv_physic: i_weapons*, the flight tables
	inline constexpr uintptr_t weapons_vt_flight = 0x68;     // float seconds( weapons, weapon def*, shell def*, float speed, float flat, float up, u8 0, u8 1 )
	inline constexpr uintptr_t weapon_def        = 0x58;     // def*: +0x80 is its name
	inline constexpr uintptr_t weapon_def_name   = 0x80;     // char*
	inline constexpr uintptr_t techn_heads       = 0x2020;   // head[]; the count follows at +0xc
	inline constexpr uintptr_t head_size         = 0x160;
	inline constexpr uintptr_t head_weapons      = 0x70;   // weapon*[]; the count follows at +0xc
	inline constexpr uintptr_t head_azimuth      = 0xe8;   // float rad from the hull's forward, negative left
	inline constexpr uintptr_t head_elevation    = 0xf0;   // float rad, positive is gun down
	inline constexpr uintptr_t head_manned       = 0x14a;  // u8
	inline constexpr uintptr_t techn_places      = 0x2050; // place[]; the count follows at +0xc
	inline constexpr uintptr_t place_size        = 0x190;
	inline constexpr uintptr_t place_head        = 0xcc;  // u32 index of its head
	inline constexpr uintptr_t weapon_reload     = 0xf4;  // float seconds left
	inline constexpr uintptr_t weapon_loaded     = 0xf8;  // u32 shell index; no shell when it is not below the shell count
	inline constexpr uintptr_t weapon_loading    = 0xfc;  // u32 shell index on its way into the weapon
	inline constexpr uintptr_t weapon_last       = 0x100; // u32 shell index of the last shot
	inline constexpr uintptr_t weapon_requested  = 0x104; // u32 shell index the crew loads now; ammo() sets it, one round uses it up
	inline constexpr uintptr_t weapon_shots      = 0x11c; // u32 total shots; +4 shots of this burst
	inline constexpr uintptr_t weapon_pending    = 0x130; // u32 shots still to fire
	inline constexpr uintptr_t weapon_target     = 0x148; // unit*, may be null

	// i_human: a soldier. His think runs in every step while he is on foot and free.
	inline constexpr uintptr_t human_think_calls[] = { 0x89d9b, 0x8c0ee, 0x90ad8 }; // adv_physic: each "call think( human, dt )" in the soldier steps
	inline constexpr uintptr_t human_set_busy      = 0x86f30;                       // adv_physic: void( human, float seconds, object* cause, const char* reason )
	inline constexpr uintptr_t human_set_target    = 0x7d860;                       // adv_physic: void( human, unit* ); null clears the fire target
	inline constexpr uintptr_t human_reload        = 0xfccc0;                       // adv_physic: void( human, u32 weapon, u32 shell, u32 charge )
	inline constexpr uintptr_t human_muzzle        = 0x102eb0;                      // adv_physic: float* ( human, float out[4], 0 ); needs a first weapon
	inline constexpr uintptr_t human_health        = 0x7f8;                         // float, 1 is fit
	inline constexpr uintptr_t human_goal          = 0xa30;                         // float[4]: the point he goes to while human_busy is above zero
	inline constexpr uintptr_t human_aim           = 0xc10;                         // float[4]: the aim point minus the muzzle
	inline constexpr uintptr_t human_pose          = 0x2680;                        // u32 pose and gait bits; the think writes them in every step
	inline constexpr uintptr_t human_weapon        = 0x26f0;                        // u32 index of the weapon in use
	inline constexpr uintptr_t human_yaw           = 0x27ec;                        // float rad, 0 is +z, pi/2 is +x
	inline constexpr uintptr_t human_lying         = 0x2808;                        // float 0 upright .. 1 lying
	inline constexpr uintptr_t human_busy          = 0x2994;                        // float seconds left of the walk to human_goal; -1 ends it
	inline constexpr uintptr_t human_fire_pose     = 0x2b44;                        // float seconds he holds the firing pose
	inline constexpr uintptr_t human_suppression   = 0x2af8;                        // float: above 1 he lies in panic; fire near him raises it
	inline constexpr uintptr_t human_aim_hold      = 0x2c68;                        // float seconds he keeps turned along human_aim
	inline constexpr uintptr_t human_target_pause  = 0x2c70;                        // float seconds his AI chooses no target
	inline constexpr uintptr_t human_on_foot       = 0x32d9;                        // u8
	inline constexpr uintptr_t human_secondary     = 0x345b;                        // u8: the weapon in use is not the first
	inline constexpr uintptr_t human_aimed         = 0x345c;                        // u8: he faces along human_aim
	inline constexpr uintptr_t human_target        = 0x3510;                        // unit*
	inline constexpr uintptr_t human_vehicle       = 0x3588;                        // techn* he sits in
	inline constexpr uintptr_t human_scripted      = 0x3f18;                        // u8: a scripted move runs
	inline constexpr uintptr_t human_weapons       = 0x4140;                        // weapon[], one after the other; the count follows at +0xc
	inline constexpr uintptr_t human_shells        = 0x4158;                        // shell[] as techn_shells
	inline constexpr uintptr_t human_turning       = 0x42e8;                        // u8: his body is far off the aim, shots wait

	// i_gamecam: the free camera
	inline constexpr uintptr_t gamecam_vt_attach = 0x58;  // void attach( gamecam, unit* or null, 0 )
	inline constexpr uintptr_t gamecam_move      = 0x190; // float[6] move and turn rates from the camera keys
	inline constexpr uintptr_t gamecam_yaw       = 0x1f0; // float rad, 0 looks along +z, pi/2 along +x
	inline constexpr uintptr_t gamecam_pitch     = 0x1f4; // float rad, positive looks down
	inline constexpr uintptr_t gamecam_position  = 0x200; // float[3]
	inline constexpr uintptr_t gamecam_right     = 0x2b0; // float[3] of the matrix the renderer got; +0x10 is up
	inline constexpr uintptr_t gamecam_forward   = 0x2d0; // float[3]
	inline constexpr uintptr_t gamecam_eye       = 0x2e0; // float[3]
	inline constexpr uintptr_t gamecam_target    = 0x408; // unit* the camera is attached to
	inline constexpr uintptr_t gamecam_height    = 0x3dc; // float metres above the ground; the game sets the eye's y from it

	inline constexpr uintptr_t gamecam_fov = 0x3d8; // float rad, the vertical field of view

	// i_simplefont and i_lines2d: 2D drawing in screen pixels, inside a "render" message
	inline constexpr uintptr_t font_vt_color   = 0x18;   // void color( font, u32 argb, 0 )
	inline constexpr uintptr_t font_vt_text    = 0x20;   // void text( font, int x, int y, const char*, float scale, u8, float, char )
	inline constexpr uintptr_t font_vt_face    = 0x40;   // u32 face( font, const char* name )
	inline constexpr uintptr_t font_vt_select  = 0x48;   // void select( font, u32 face )
	inline constexpr uintptr_t font_vt_flush   = 0x60;   // void flush( font )
	inline constexpr uintptr_t font_vt_matrix  = 0x78;   // float* matrix( font ): pixels to view, [0] = 2 / width, [5] = -2 / height
	inline constexpr uintptr_t font_vt_align   = 0x98;   // void align( font, u32 )
	inline constexpr char      font_face[]     = "head"; // the face of the battle clock
	inline constexpr uintptr_t lines_vt_begin  = 0x18;   // void begin( lines, u32 kind, u32 argb, float width )
	inline constexpr uintptr_t lines_vt_matrix = 0x78;   // void matrix( lines, float* )
	inline constexpr uintptr_t lines_vt_end    = 0x98;   // void end( lines, 0 )
	inline constexpr uintptr_t lines_vt_line   = 0xb0;   // void line( lines, float a[4], float b[4] )

	// i_landbase
	inline constexpr uintptr_t landbase_vt_range  = 0x40; // float range( landbase )
	inline constexpr uintptr_t landbase_vt_height = 0xb0; // float height( landbase, float point[4] )
	inline constexpr uintptr_t landbase_vt_ray    = 0xb8; // bool ray( landbase, float point[4] in and out, float dir[4], float range, 0 )
} // namespace build
