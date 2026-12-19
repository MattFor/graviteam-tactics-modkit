// Example mod: logs the speed of the selected vehicle once a second and adds the console command "speed".
// Copy this folder to start a mod of your own (docs/writing-a-mod.md).
#include "gtmod.h"

#include <cstdio>

namespace
{
	const gtm_api* gt;
	float          since_log;

	// 0 and the state of the vehicle the player has selected, or -1 without one.
	int selected_vehicle( gtm_vehicle_state* state )
	{
		return gt->vehicle_state( gt->vehicle_of( gt->selected() ), state );
	}

	// Runs after each "tick" of the game camera: once a frame while a battle is on screen.
	void tick( void*, void* message, void* )
	{
		since_log += *( float* )( ( char* )message + 0x10 ); // the seconds this frame took
		gtm_vehicle_state state;
		if ( since_log < 1 || selected_vehicle( &state ) )
		{
			return;
		}
		since_log = 0;
		gt->log( "example: %.1f m/s in gear %d", state.speed, state.gear );
	}

	void speed( const char*, char* reply, size_t size, void* )
	{
		gtm_vehicle_state state;
		if ( selected_vehicle( &state ) )
		{
			snprintf( reply, size, "error: select a vehicle first" );
			return;
		}
		snprintf( reply, size, "%.1f", state.speed );
	}
} // namespace

int gtm_mod_init( const gtm_api* api )
{
	if ( api->version != GTM_API_VERSION )
	{
		return 1;
	}
	gt = api;
	gt->on_message( "i_gamecam", "gamecam", "tick", GTM_AFTER, tick, nullptr );
	gt->add_command( "speed", "speed of the selected vehicle in m/s", speed, nullptr );
	return 0;
}
