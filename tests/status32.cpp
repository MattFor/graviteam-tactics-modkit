// Self-check of loader/status32.cpp: i686-w64-mingw32-g++ -std=c++20 -static -msse2 -mfpmath=sse -mstackrealign -Iinclude -Iloader tests/status32.cpp loader/status32.cpp loader/call32.cpp
#include "build.h"
#include "call32.h"
#include "inner.h"
#include "modkit.h"

#include <cstdio>
#include <functional>

using build::at;

static bool safe; // the vehicle is protected

namespace status
{
	bool is_safe( void* )
	{
		return safe;
	}
	bool man_is_safe( void* )
	{
		return false;
	}
	bool  guards();
	float wheel_level( char* wheel );
	void  hurt_wheel( void* v, char* wheel, float damage );
	float track_level( char* track );
	void  repair_wheels( void* v );
	void  repair_heads( void* v );
} // namespace status

static char* library;
static void* guard; // the one of techn_vt_hit

char* mk::units_library()
{
	return library;
}
void* mk::find( const char*, const char* )
{
	return nullptr;
}
const char* mk::unit_name( void* )
{
	return "techn_1";
}
char* inner::sights( void*, uint32_t, uint32_t* count )
{
	return *count = 0, nullptr;
}

static void ENGINE hit( void* v, void*, int, void*, uint32_t ) // as the engine hurts a turret and a wheel
{
	char* head  = at<char*>( v, build::techn_heads );
	char* wheel = at<char*>( v, build::techn_wheels );
	at<float>( head, build::head_speeds + 4 ) *= 0.1f;
	at<float>( wheel, build::wheel_springs + 8 ) *= 0.5f;
	at<uint8_t>( head, build::head_broken )     = 1;
	at<uint8_t>( head, build::head_stabilised ) = 0;
	at<uint8_t>( wheel, build::wheel_off )      = 1;
	at<float>( wheel, build::wheel_hits )       = 9;
}

void* mk::hook_vtable( void*, size_t offset, void* target )
{
	guard = !guard && offset == build::techn_vt_hit ? target : guard; // a soldier's is at the same offset, and set later
	return ( void* )hit;
}

static void*    part_guard; // the one of techn_hurt_part_call
static int      parts_hurt;
static uint32_t hurt_part()
{
	return ++parts_hurt;
}

void* mk::hook_call( void*, void* target )
{
	part_guard = target;
	return ( void* )hurt_part;
}

int main()
{
	library                      = ( char* )VirtualAlloc( nullptr, 0x100000, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE );
	library[build::wheel_update] = ( char )0xc3; // ret
	alignas( 16 ) static char v[0x1600], heads[2 * build::head_size], wheels[2 * build::wheel_size], tracks[build::track_size];
	auto                      array = [&]( uintptr_t offset, char* first, uint32_t count ) { at<char*>( v, offset ) = first, at<uint32_t>( v, offset + build::array_count ) = count; };
	array( build::techn_heads, heads, 2 );
	array( build::techn_wheels, wheels, 2 );
	array( build::techn_tracks, tracks, 1 );
	at<float>( heads, build::head_speeds + 4 )    = 20;
	at<uint8_t>( heads, build::head_stabilised )  = 1;
	at<float>( wheels, build::wheel_springs + 8 ) = 80;
	at<float>( wheels, build::wheel_hits + 4 )    = 5;
	char* second                                  = wheels + build::wheel_size;
	at<float>( second, build::wheel_springs )     = 60;
	at<float>( second, build::wheel_hits + 4 )    = 4;
	at<float>( tracks, build::track_limit )       = 10;
	at<float>( tracks, build::track_hits )        = 5;
	at<float>( v, build::techn_track_work )       = 100;

	int  failed = 0;
	auto check  = [&]( const char* what, float got, float want ) { failed += got != want, printf( "%s %s: %g\n", got == want ? "ok  " : "FAIL", what, ( double )got ); };
	check( "the guards are set", status::guards() && guard, 1 );
	for ( int i = 0; i < 2; ++i ) // the second hit must not replace what the first one kept
	{
		( ( void( ENGINE* )( void*, void*, int, void*, uint32_t ) )guard )( v, nullptr, 0, nullptr, 0 );
	}
	mk::registers r       = {};
	uint32_t      args[9] = {};
	r.edi                 = ( uint32_t )v;
	check( "a hit from the queue", ( float )mk::call( part_guard, r, args, 9 ), 1 );
	safe = true;
	check( "a hit from the queue on a protected vehicle", ( float )mk::call( part_guard, r, args, 9 ), 0 );
	safe = false;
	check( "a broken wheel", status::wheel_level( wheels ), 1 );
	check( "a hurt track", status::track_level( tracks ), 0.45f );
	status::hurt_wheel( v, second, 0.5f );
	check( "half a wheel", status::wheel_level( second ), 0.5f );
	check( "its spring", at<float>( second, build::wheel_springs ), 60 );
	status::hurt_wheel( v, second, 1 );
	check( "the spring of a lost wheel", at<float>( second, build::wheel_springs ), 30 );
	at<uint8_t>( tracks, build::track_off ) = 1;
	check( "a lost track", status::track_level( tracks ), 1 );

	status::repair_wheels( v );
	check( "a repaired wheel", status::wheel_level( wheels ) + at<uint8_t>( wheels, build::wheel_off ), 0 );
	check( "its spring", at<float>( wheels, build::wheel_springs + 8 ), 80 );
	check( "the other spring", at<float>( second, build::wheel_springs ), 60 );
	check( "the work on the track", at<float>( tracks, build::track_repair ), 101 );
	check( "the heads wait", at<float>( heads, build::head_speeds + 4 ) < 1, 1 );
	status::repair_heads( v );
	check( "the turret speed", at<float>( heads, build::head_speeds + 4 ), 20 );
	check( "the stabiliser", at<uint8_t>( heads, build::head_stabilised ), 1 );
	check( "the turret drive", at<uint8_t>( heads, build::head_broken ), 0 );
	return failed;
}
