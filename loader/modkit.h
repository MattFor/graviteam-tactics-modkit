#pragma once

#include "gtmod.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>

// how the engine calls its own functions: 32-bit code keeps the object in ecx
#ifdef _WIN64
	#define ENGINE
#else
	#define ENGINE __thiscall
#endif

namespace mk
{
	// main.cpp
	void        log( const char* fmt, ... ) __attribute__( ( format( gnu_printf, 1, 2 ) ) );
	const char* dir(); // <game>\modkit
	void*       iat_patch( HMODULE mod, const char* dll, const char* fn, void* repl );

	// guard.cpp: a mod is an index, 0 is the loader itself
	inline constexpr int max_mods    = 32;
	inline constexpr int max_players = 8;
	void                 guard_init( HMODULE self );
	int                  mod_add( HMODULE dll, const char* name );
	const char*          mod_name( int mod );
	bool                 mod_off( int mod );
	int                  mod_calling( const void* return_address );
	bool                 guarded( int mod, void ( *fn )( void* ), void* arg, char* report = nullptr, size_t report_size = 0 );

	// engine.cpp
	void        engine_locate(); // 64-bit: finds the places of build.h, on the loader's own thread
	bool        engine_ready();  // the object manager exists and the build fits
	int         engine_find( const void* map, size_t size, gtm_found* out, int count );
	void*       objman();
	void*       module( const char* name );
	char*       units_library(); // the library with the vehicles and the soldiers
	void*       find( const char* cls, const char* inst );
	int         on_message( const char* cls, const char* inst, const char* message, int when, gtm_message_fn fn, void* user );
	void        hooks_refresh();
	bool        readable( const void* p, size_t n );
	bool        writable( const void* p, size_t n );
	const char* sym( const void* addr, char* buf, size_t n );
	int         control( const char* name, int down );
	void*       hook_call( void* site, void* target );
	void*       hook_calls( void* function, void* target );
	void*       hook_vtable( void* vtable, size_t offset, void* target );

	// console.cpp
	void console_init();
	void console_poll();
	int  add_command( const char* name, const char* help, gtm_command_fn fn, void* user );

	// input.cpp
	void input_init();
	void input_poll();
	void mouse_hold( int on );
	int  key_down( int vk );
	int  key_pressed( int vk );
	void capture_key( int vk, int on );
	void send_key( int vk, int down );
	void mouse_delta( int* dx, int* dy );
	void mouse_move( int dx, int dy );
	void input_forget( int mod );
	void key_name( int vk, char* out, size_t size );

	// menu.cpp
	void menu_init();
	bool menu_open();
	bool menu_key( int vk, bool down, bool first );
	int  menu_add( const char* title, gtm_option* options, int count, gtm_option_fn changed, void* user );
	void menu_show( const char* title );

	// sight.cpp
	int   vehicle_sight( void* vehicle, int place, gtm_sight* out );
	float shell_path( void* vehicle, float metres, float out[3] );
	int   shell_hit( void* vehicle, float out[3], void** unit, float* spread );
	int   unit_spotted( void* unit, float position[3] );
	int   battle_area( float out[4] );
	float ground_height( float x, float z );
	bool  ray( const float from[3], const float to[3], void* skip, float out[3], void** unit );

	// status.cpp
	int        vehicle_shell_info( void* vehicle, int index, gtm_shell_info* out );
	int        vehicle_damage( void* vehicle, float* out, int count );
	float      vehicle_fuel( void* vehicle );
	void       unit_protect( void* unit, int on );
	int        unit_refill( void* unit );
	int        unit_repair( void* unit );
	int        vehicle_reload( void* vehicle );
	void       hand_get( gtm_hand* out );
	int        hand_set( int player, const gtm_hand* state );
	int        session( int flags );
	extern int session_mod; // the mod that called session
	int        unit_damage_get( void* unit, uint8_t* out, int size );
	int        unit_damage_set( void* unit, const uint8_t* from, int size );

	// game.cpp
	void*       selected();
	void        select( void* unit );
	void*       vehicle_of( void* unit );
	const char* unit_name( void* unit );
	int         unit_is_players( void* unit );
	int         vehicle_take( void* vehicle );
	void        vehicle_release();
	void*       vehicle_taken();
	void        vehicle_input( const gtm_vehicle_input* input );
	int         vehicle_state( void* vehicle, gtm_vehicle_state* out );
	bool        weapon_now( void* vehicle, void** weapon, void** shell_def ); // the weapon in use and its shell, null for none
	int         vehicle_shell( void* vehicle, int index, gtm_shell* out );
	int         vehicle_place( void* vehicle, int index, gtm_place* out );
	int         vehicle_weapon( void* vehicle, int place, int index, gtm_weapon* out );
	int         vehicle_use( int place, int weapon );
	int         vehicle_fire( int place, int weapon );
	int         vehicle_seat( void* soldier );
	int         in_battle();
	void*       unit_at( const char* cls, int index );
	int         units( const char* cls, void** out, int max );
	int         vehicle_kind( void* vehicle );
	int         soldier_weapon( void* soldier, int index, gtm_weapon* out );
	int         soldier_throw( const float target[3] );
	int         soldier_mount( void* soldier, void* vehicle, int place );
	int         soldier_dismount( void* soldier );
	void        camera_poll();
	void        camera_set( const float position[3], float yaw, float pitch );
	int         camera_get( float position[3], float forward[3] );
	int         ground_hit( const float origin[3], const float direction[3], float out[3] );
	void*       ray_hit( const float origin[3], const float direction[3], void* skip, float out[3] );
	float       camera_fov( float radians );
	int         screen_point( const float world[3], float* x, float* y );
	int         soldier_take( void* soldier );
	void        soldier_release();
	void        protect_forget( int mod );
	void        units_forget( int mod ); // releases the unit that the mod took
	void*       soldier_taken();
	int         soldier_eye( void* unit, float eye[3] );
	void        soldier_input( const gtm_soldier_input* input );
	int         soldier_state( void* soldier, gtm_soldier_state* out );

	// draw.cpp
	void  draw_size( int* width, int* height );
	void  draw_size_last( int* width, int* height );
	void  draw_text( int x, int y, uint32_t argb, const char* text );
	void  draw_line( float x0, float y0, float x1, float y1, float width, uint32_t argb );
	void  draw_rect( float x, float y, float width, float height, uint32_t argb );
	void  draw_rects( const float ( *rects )[4], int count, uint32_t argb );
	void  draw_string( float x, float y, float size, uint32_t argb, const char* text );
	float text_width( float size, const char* text );
} // namespace mk
