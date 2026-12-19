#pragma once

#include "gtmod.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>

namespace mk
{
	// main.cpp
	void        log( const char* fmt, ... ) __attribute__( ( format( gnu_printf, 1, 2 ) ) );
	const char* dir(); // <game>\modkit
	void*       iat_patch( HMODULE mod, const char* dll, const char* fn, void* repl );

	// engine.cpp
	bool        engine_ready(); // the object manager exists and the build fits
	void*       objman();
	void*       module( const char* name );
	void*       find( const char* cls, const char* inst );
	int         on_message( const char* cls, const char* inst, const char* message, int when, gtm_message_fn fn, void* user );
	void        hooks_refresh();
	bool        readable( const void* p, size_t n );
	bool        writable( const void* p, size_t n );
	const char* sym( const void* addr, char* buf, size_t n );
	int         control( const char* name, int down );
	void*       hook_call( void* site, void* target );
	void*       hook_vtable( void* vtable, size_t offset, void* target );

	// console.cpp
	void console_init();
	void console_poll();
	int  add_command( const char* name, const char* help, gtm_command_fn fn, void* user );

	// input.cpp
	void input_init();
	int  key_down( int vk );
	int  key_pressed( int vk );
	void capture_key( int vk, int on );
	void send_key( int vk, int down );
	void mouse_delta( int* dx, int* dy );
	void mouse_move( int dx, int dy );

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
	int         vehicle_shell( void* vehicle, int index, gtm_shell* out );
	void        camera_set( const float position[3], float yaw, float pitch );
	int         camera_get( float position[3], float forward[3] );
	int         ground_hit( const float origin[3], const float direction[3], float out[3] );
	void*       ray_hit( const float origin[3], const float direction[3], void* skip, float out[3] );
	float       camera_fov( float radians );
	int         screen_point( const float world[3], float* x, float* y );
	int         soldier_take( void* soldier );
	void        soldier_release();
	void*       soldier_taken();
	void        soldier_input( const gtm_soldier_input* input );
	int         soldier_state( void* soldier, gtm_soldier_state* out );

	// draw.cpp
	void draw_size( int* width, int* height );
	void draw_text( int x, int y, uint32_t argb, const char* text );
	void draw_line( float x0, float y0, float x1, float y1, float width, uint32_t argb );
} // namespace mk
