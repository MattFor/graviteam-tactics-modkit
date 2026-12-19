// Direct Control: drive the selected tank or move the selected soldier yourself. W A S D move, the mouse aims, the buttons fire.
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
		int   toggle, forward, back, left, right, brake, fire, fire_secondary, sight, shell, run, prone;
		float sensitivity, distance, height, zoom, soldier_distance, soldier_height;
	} keys;

	void* vehicle; // the player has a vehicle or a soldier, never both
	void* soldier;
	bool  prone;
	float yaw, pitch;
	float fov;       // the game's own field of view, to put back
	bool  sight;     // the view along the gun, zoomed in
	int   shell;     // 1 + the shell type the player chose, 0: the crew's choice
	float target[3]; // the point the player aims at

	void capture( int on )
	{
		for ( int vk : { keys.forward, keys.back, keys.left, keys.right, keys.brake, keys.fire, keys.fire_secondary, keys.sight, keys.shell, keys.run, keys.prone } )
		{
			gt->capture_key( vk, on );
		}
	}

	void release()
	{
		if ( vehicle || soldier )
		{
			gt->log( "direct-control: released" ); // the unit may be gone: no use of the pointer here
			gt->camera_fov( fov );
		}
		gt->vehicle_release();
		gt->soldier_release();
		capture( 0 );
		vehicle = soldier = nullptr;
	}

	bool take( void* unit )
	{
		void*             v = gt->vehicle_of( unit );
		gtm_vehicle_state state;
		gtm_soldier_state man;
		if ( v && gt->unit_is_players( v ) && !gt->vehicle_state( v, &state ) && !gt->vehicle_take( v ) )
		{
			vehicle = v;
			yaw     = atan2f( state.forward[0], state.forward[2] );
		}
		else if ( !v && unit && gt->unit_is_players( unit ) && !gt->soldier_state( unit, &man ) && !gt->soldier_take( unit ) )
		{
			soldier = unit;
			yaw     = man.yaw;
			prone   = man.prone;
		}
		else
		{
			return false;
		}
		pitch = -0.1f;
		fov   = gt->camera_fov( 0 );
		sight = false;
		shell = 0;
		int dx, dy;
		gt->mouse_delta( &dx, &dy ); // drop what the mouse did before
		capture( 1 );
		gt->log( "direct-control: took %s", gt->unit_name( soldier ? soldier : vehicle ) );
		return true;
	}

	// Runs once a frame, before the game moves its camera.
	void frame( void*, void*, void* )
	{
		if ( gt->key_pressed( keys.toggle ) )
		{
			vehicle || soldier ? release() : ( void )take( gt->selected() );
		}
		gtm_vehicle_state state;
		gtm_soldier_state man;
		if ( !vehicle && !soldier )
		{
			return;
		}
		// a soldier who dies or mounts a vehicle goes back to the game
		if ( vehicle ? gt->vehicle_taken() != vehicle || gt->vehicle_state( vehicle, &state ) || !state.alive : gt->soldier_taken() != soldier || gt->soldier_state( soldier, &man ) || !man.alive || !man.on_foot )
		{
			release();
			return;
		}

		if ( gt->key_pressed( keys.sight ) )
		{
			sight = !sight;
		}
		if ( gt->key_pressed( keys.prone ) )
		{
			prone = !prone;
		}
		if ( vehicle && gt->key_pressed( keys.shell ) )
		{
			// the next type that fits the main gun and has rounds
			gtm_shell type;
			int       count = 0;
			while ( !gt->vehicle_shell( vehicle, count, &type ) )
			{
				++count;
			}
			for ( int step = 1; step <= count; ++step )
			{
				int index = ( ( shell ? shell - 1 : state.shell ) + step ) % count;
				if ( !gt->vehicle_shell( vehicle, index, &type ) && type.main && type.rounds > 0 )
				{
					shell = index + 1;
					break;
				}
			}
		}

		float angle = sight ? fov / keys.zoom : fov;
		gt->camera_fov( angle );
		int dx, dy;
		gt->mouse_delta( &dx, &dy );
		yaw += ( float )dx * keys.sensitivity * angle / fov;
		pitch -= ( float )dy * keys.sensitivity * angle / fov;
		pitch = pitch < -0.6f ? -0.6f : pitch > 0.5f ? 0.5f
		                                             : pitch;

		// the camera looks along the aim line: from behind a point above the turret or the soldier's head,
		// or from that point in the sight view
		float* position = vehicle ? state.position : man.position;
		float  height   = vehicle ? keys.height : man.prone ? 0.5f
		                                                    : keys.soldier_height;
		float  look[3]  = { sinf( yaw ) * cosf( pitch ), sinf( pitch ), cosf( yaw ) * cosf( pitch ) };
		float  pivot[3] = { position[0], position[1] + height, position[2] };
		float  back     = sight ? 0 : vehicle ? keys.distance
		                                      : keys.soldier_distance;
		float  eye[3]   = { pivot[0] - look[0] * back, pivot[1] - look[1] * back, pivot[2] - look[2] * back };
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

		gt->ray_hit( pivot, look, vehicle ? vehicle : soldier, target );
		float ahead = ( float )( gt->key_down( keys.forward ) - gt->key_down( keys.back ) );
		float side  = ( float )( gt->key_down( keys.right ) - gt->key_down( keys.left ) );
		if ( soldier )
		{
			// he goes where the camera looks
			gtm_soldier_input in = {};
			in.move[0]           = sinf( yaw ) * ahead + cosf( yaw ) * side;
			in.move[2]           = cosf( yaw ) * ahead - sinf( yaw ) * side;
			in.run               = gt->key_down( keys.run );
			in.prone             = prone;
			in.aim               = 1;
			in.fire              = gt->key_down( keys.fire );
			memcpy( in.target, target, sizeof target );
			gt->soldier_input( &in );
			return;
		}
		gtm_vehicle_input in = {};
		in.throttle          = ahead;
		in.steer             = side;
		in.brake             = ( float )gt->key_down( keys.brake );
		in.aim               = 1;
		in.fire              = gt->key_down( keys.fire );
		in.fire_secondary    = gt->key_down( keys.fire_secondary );
		in.shell             = shell;
		memcpy( in.target, target, sizeof target );
		gt->vehicle_input( &in );
	}

	void ticks( float x, float y, uint32_t colour )
	{
		for ( int i = 0; i < 4; ++i )
		{
			float dx = i == 0 ? -1.0f : i == 1 ? 1.0f
			                                   : 0.0f,
				  dy = i == 2 ? -1.0f : i == 3 ? 1.0f
				                               : 0.0f;
			gt->draw_line( x + dx * 6, y + dy * 6, x + dx * 18, y + dy * 18, 1.5f, colour );
		}
	}

	// Runs while the engine draws the frame, after the game's own interface.
	void hud( void*, void*, void* )
	{
		gtm_vehicle_state s;
		gtm_soldier_state man;
		int               w, h;
		gt->draw_size( &w, &h );
		const uint32_t colour = 0xffffe0a0;
		char           text[160];
		// the aim mark: four ticks around the middle of the screen
		float x = ( float )w / 2, y = ( float )h / 2;
		if ( soldier && w && !gt->soldier_state( soldier, &man ) )
		{
			ticks( x, y, colour );
			snprintf( text, sizeof text, "%s: %d   %s%s%s", man.weapon, man.rounds, man.loaded ? "loaded" : "loading", prone ? "   prone" : "", man.able ? "" : "   does not obey" );
			gt->draw_text( 24, h * 4 / 5, colour, text );
		}
		if ( !vehicle || !w || gt->vehicle_state( vehicle, &s ) )
		{
			return;
		}
		ticks( x, y, colour );
		// the gun mark: a square where a shell goes now, at the range of the aim point
		float range = 0, point[3];
		for ( int i = 0; i < 3; ++i )
		{
			range += ( target[i] - s.muzzle[i] ) * ( target[i] - s.muzzle[i] );
		}
		range = sqrtf( range );
		for ( int i = 0; i < 3; ++i )
		{
			point[i] = s.muzzle[i] + s.gun_forward[i] * range;
		}
		point[1] -= s.drop;
		if ( s.shell >= 0 && gt->screen_point( point, &x, &y ) )
		{
			const float r = 9;
			gt->draw_line( x - r, y - r, x + r, y - r, 1.5f, colour );
			gt->draw_line( x + r, y - r, x + r, y + r, 1.5f, colour );
			gt->draw_line( x + r, y + r, x - r, y + r, 1.5f, colour );
			gt->draw_line( x - r, y + r, x - r, y - r, 1.5f, colour );
		}
		char      gun[96] = "";
		gtm_shell type, next;
		if ( !gt->vehicle_shell( vehicle, s.shell, &type ) )
		{
			int  length = snprintf( gun, sizeof gun, "   %s: %d   %s", type.name, type.rounds, s.loaded ? "loaded" : "loading" );
			bool other  = shell && shell - 1 != s.shell && !gt->vehicle_shell( vehicle, shell - 1, &next );
			snprintf( gun + length, sizeof gun - ( size_t )length, other ? "   next %s" : "", next.name );
		}
		snprintf( text, sizeof text, "%.0f km/h   gear %d   %.0f m%s%s%s", fabsf( s.speed ) * 3.6f, s.gear, range, gun, s.driver ? "" : "   no driver", s.gunner ? "" : "   no gunner" );
		gt->draw_text( 24, h * 4 / 5, colour, text );
	}

	// direct-control take [UNIT] | release | look YAW PITCH | state [UNIT]
	void command( const char* args, char* reply, size_t size, void* )
	{
		char verb[16] = "", name[64] = "";
		sscanf( args, "%15s %63s", verb, name );
		if ( !strcmp( verb, "take" ) )
		{
			release();
			void* unit = !*name ? gt->selected() : gt->find( "i_techn", name ) ? gt->find( "i_techn", name )
			                                                                   : gt->find( "i_human", name );
			snprintf( reply, size, take( unit ) ? "ok" : "error: not a vehicle or a fit soldier on foot of the player's side" );
		}
		else if ( !strcmp( verb, "release" ) )
		{
			release();
			snprintf( reply, size, "ok" );
		}
		else if ( !strcmp( verb, "look" ) )
		{
			// for scripts: the mouse gives no exact angle
			sscanf( args, "%*s %f %f", &yaw, &pitch );
			snprintf( reply, size, "ok" );
		}
		else
		{
			gtm_vehicle_state s;
			void*             v = *name ? gt->find( "i_techn", name ) : soldier ? nullptr
			                                                  : vehicle         ? gt->vehicle_taken()
			                                                                    : gt->vehicle_of( gt->selected() );
			gtm_soldier_state man;
			void*             one = *name ? gt->find( "i_human", name ) : soldier ? gt->soldier_taken()
			                                                                      : gt->selected();
			if ( !v && !gt->soldier_state( one, &man ) )
			{
				snprintf( reply, size, "%s taken %d pos %.1f %.1f %.1f yaw %.3f health %.2f alive %d on_foot %d able %d prone %d aimed %d loaded %d rounds %d shots %d weapon %s aim %.1f %.1f %.1f", gt->unit_name( one ), one == soldier, man.position[0], man.position[1], man.position[2], man.yaw, man.health, man.alive, man.on_foot, man.able, man.prone, man.aimed, man.loaded, man.rounds, man.shots, man.weapon, target[0], target[1], target[2] );
				return;
			}
			if ( gt->vehicle_state( v, &s ) )
			{
				snprintf( reply, size, "error: no vehicle or soldier" );
				return;
			}
			snprintf( reply, size, "%s taken %d pos %.1f %.1f %.1f heading %.3f speed %.2f gear %d rpm %.0f turret %.3f gun %.3f loaded %d reload %.1f rounds %d shots %d shell %d driver %d gunner %d aim %.1f %.1f %.1f", gt->unit_name( v ), v == vehicle, s.position[0], s.position[1], s.position[2], atan2f( s.forward[0], s.forward[2] ), s.speed, s.gear, s.rpm, s.turret, s.gun, s.loaded, s.reload, s.rounds, s.shots, s.shell, s.driver, s.gunner, target[0], target[1], target[2] );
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
			key( path, "sight", 'V' ),
			key( path, "shell", 'R' ),
			key( path, "run", VK_SHIFT ),
			key( path, "prone", 'C' ),
			number( path, "sensitivity", "0.0025" ),
			number( path, "distance", "11" ),
			number( path, "height", "3.6" ),
			number( path, "zoom", "4" ),
			number( path, "soldier_distance", "4" ),
			number( path, "soldier_height", "1.7" ),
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
	gt->on_message( "i_cursor", "cursor", "render", GTM_AFTER, hud, nullptr );
	gt->add_command( "direct-control", "take [UNIT] | release | look YAW PITCH | state [UNIT]: drive a vehicle or move a soldier of the player's side", command, nullptr );
	return 0;
}
