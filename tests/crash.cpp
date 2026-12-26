// A mod that crashes in its first frame, for tests/loader: the loader must switch it off and go on.
#include "gtmod.h"

static void tick( void*, void*, void* )
{
	*( volatile int* )8 = 1;
}

int gtm_mod_init( const gtm_api* api )
{
	return api->on_message( "i_gamecam", "gamecam", "tick", GTM_AFTER, tick, nullptr );
}
