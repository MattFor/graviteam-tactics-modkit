// A mod for tests/loader. It takes all free memory below a library of the game, as it is on Windows, then hooks a call in it.
#include "gtmod.h"

#include <cstdint>
#include <cstring>
#include <windows.h>

int gtm_mod_init( const gtm_api* api )
{
	auto library = ( uint8_t* )GetModuleHandleA( "adv_physic.codelib" );
	if ( !library )
	{
		return 1;
	}
	auto end = ( uintptr_t )library;
	for ( uintptr_t at = end > 0x80000000 ? end - 0x80000000 : 0x10000; at < end; at += 0x10000 )
	{
		VirtualAlloc( ( void* )at, 0x10000, MEM_RESERVE, PAGE_NOACCESS ); // fails where the memory is taken already
	}
	for ( uint8_t* site = library + 0x1000;; ++site )
	{
		int32_t rel;
		memcpy( &rel, site + 1, 4 );
		uint8_t* target = site + 5 + rel;
		// a call to the start of a function: the linker pads with int3 before it
		if ( site[0] == 0xe8 && target > library + 0x1000 && target < library + 0x100000 && target[-1] == 0xcc && target[-2] == 0xcc )
		{
			api->log( "full-memory: %s", api->hook_call( site, target ) == target ? "hooked" : "no room for the hook" );
			return 0;
		}
	}
}
