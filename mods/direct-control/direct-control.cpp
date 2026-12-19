// Direct Control: drive the selected tank yourself. W A S D drive, the mouse aims, the buttons fire.
#include "gtmod.h"

#include <windows.h>

#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>

namespace
{
	const gtm_api* gt;

	struct
	{
		int   toggle, forward, back, left, right, brake, fire, fire_secondary;
		float sensitivity, distance, height;
	} keys;

	void* vehicle;
	float yaw, pitch;

	void capture( int on )
	{
		for ( int vk : { keys.forward, keys.back, keys.left, keys.right, keys.brake, keys.fire, keys.fire_secondary } )
		{
			gt->capture_key( vk, on );
		}
	}

	void release()
	{
		if ( vehicle )
		{
			gt->log( "direct-control: released" ); // the vehicle may be gone: no use of the pointer here
		}
		gt->vehicle_release();
		capture( 0 );
		vehicle = nullptr;
	}

	bool take( void* unit )
	{
		void*             v = gt->vehicle_of( unit );
		gtm_vehicle_state state;
		if ( !v || !gt->unit_is_players( v ) || gt->vehicle_state( v, &state ) || gt->vehicle_take( v ) )
		{
			return false;
		}
		vehicle = v;
		yaw     = atan2f( state.forward[0], state.forward[2] );
		pitch   = -0.1f;
		int dx, dy;
		gt->mouse_delta( &dx, &dy ); // drop what the mouse did before
		capture( 1 );
		gt->log( "direct-control: took %s", gt->unit_name( v ) );
		return true;
	}

	// Runs once a frame, before the game moves its camera.
	void frame( void*, void*, void* )
	{
		if ( gt->key_pressed( keys.toggle ) )
		{
			vehicle ? release() : ( void )take( gt->selected() );
		}
		gtm_vehicle_state state;
		if ( !vehicle )
		{
			return;
		}
		if ( gt->vehicle_taken() != vehicle || gt->vehicle_state( vehicle, &state ) || !state.alive )
		{
			release();
			return;
		}

		int dx, dy;
		gt->mouse_delta( &dx, &dy );
		yaw += ( float )dx * keys.sensitivity;
		pitch -= ( float )dy * keys.sensitivity;
		pitch = pitch < -0.6f ? -0.6f : pitch > 0.5f ? 0.5f
		                                             : pitch;

		// the camera looks along the aim line from behind a point above the turret
		float look[3]  = { sinf( yaw ) * cosf( pitch ), sinf( pitch ), cosf( yaw ) * cosf( pitch ) };
		float pivot[3] = { state.position[0], state.position[1] + keys.height, state.position[2] };
		float eye[3]   = { pivot[0] - look[0] * keys.distance, pivot[1] - look[1] * keys.distance, pivot[2] - look[2] * keys.distance };
		gt->camera_set( eye, yaw, pitch );

		// the game's own cursor stays in the middle of the screen and marks the aim point
		if ( HWND window = GetActiveWindow() )
		{
			RECT area;
			GetClientRect( window, &area );
			POINT middle = { area.right / 2, area.bottom / 2 };
			ClientToScreen( window, &middle );
			SetCursorPos( middle.x, middle.y );
		}

		gtm_vehicle_input in = {};
		in.throttle          = ( float )( gt->key_down( keys.forward ) - gt->key_down( keys.back ) );
		in.steer             = ( float )( gt->key_down( keys.right ) - gt->key_down( keys.left ) );
		in.brake             = ( float )gt->key_down( keys.brake );
		in.aim               = 1;
		in.fire              = gt->key_down( keys.fire );
		in.fire_secondary    = gt->key_down( keys.fire_secondary );
		gt->ground_hit( pivot, look, in.target );
		gt->vehicle_input( &in );
	}

	// direct-control take [UNIT] | release | state [UNIT]
	void command( const char* args, char* reply, size_t size, void* )
	{
		char verb[16] = "", name[64] = "";
		sscanf( args, "%15s %63s", verb, name );
		if ( !strcmp( verb, "take" ) )
		{
			release();
			void* unit = *name ? gt->find( "i_techn", name ) : gt->selected();
			snprintf( reply, size, take( unit ) ? "ok" : "error: not a vehicle of the player's side" );
		}
		else if ( !strcmp( verb, "release" ) )
		{
			release();
			snprintf( reply, size, "ok" );
		}
		else
		{
			gtm_vehicle_state s;
			void*             v = *name ? gt->find( "i_techn", name ) : vehicle ? gt->vehicle_taken()
			                                                                    : gt->vehicle_of( gt->selected() );
			if ( gt->vehicle_state( v, &s ) )
			{
				snprintf( reply, size, "error: no vehicle" );
				return;
			}
			snprintf( reply, size, "%s taken %d pos %.1f %.1f %.1f heading %.3f speed %.2f gear %d rpm %.0f turret %.3f gun %.3f loaded %d reload %.1f rounds %d shots %d driver %d gunner %d", gt->unit_name( v ), v == vehicle, s.position[0], s.position[1], s.position[2], atan2f( s.forward[0], s.forward[2] ), s.speed, s.gear, s.rpm, s.turret, s.gun, s.loaded, s.reload, s.rounds, s.shots, s.driver, s.gunner );
		}
	}

	int key( const char* path, const char* name, int fallback )
	{
		return ( int )GetPrivateProfileIntA( "keys", name, fallback, path );
	}

	float number( const char* path, const char* name, const char* fallback )
	{
		char text[32];
		GetPrivateProfileStringA( "camera", name, fallback, text, sizeof text, path );
		return strtof( text, nullptr );
	}
} // namespace

BOOL WINAPI DllMain( HINSTANCE instance, DWORD reason, void* )
{
	if ( reason == DLL_PROCESS_ATTACH )
	{
		// the settings file sits beside the DLL: direct-control.ini
		char path[MAX_PATH];
		GetModuleFileNameA( instance, path, sizeof path );
		strcpy( strrchr( path, '.' ), ".ini" );
		keys = {
			key( path, "toggle", VK_OEM_5 ), // the backslash key
			key( path, "forward", 'W' ),
			key( path, "back", 'S' ),
			key( path, "left", 'A' ),
			key( path, "right", 'D' ),
			key( path, "brake", VK_SPACE ),
			key( path, "fire", VK_LBUTTON ),
			key( path, "fire_secondary", VK_RBUTTON ),
			number( path, "sensitivity", "0.0025" ),
			number( path, "distance", "11" ),
			number( path, "height", "3.6" ),
		};
	}
	return TRUE;
}

int gtm_mod_init( const gtm_api* api )
{
	if ( api->version != GTM_API_VERSION )
	{
		return 1;
	}
	gt = api;
	gt->on_message( "i_gamecam", "gamecam", "tick", GTM_BEFORE, frame, nullptr );
	gt->add_command( "direct-control", "take [UNIT] | release | state [UNIT]: drive a vehicle of the player's side", command, nullptr );
	return 0;
}
