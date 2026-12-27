// Self-check of loader/guard.cpp in 32-bit: i686-w64-mingw32-g++ -O2 -std=c++20 -static -msse2 -mstackrealign -Iloader -Iinclude tests/guard.cpp loader/guard.cpp
#include "modkit.h"
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <windows.h>
void mk::log( const char* f, ... )
{
	va_list a;
	va_start( a, f );
	vprintf( f, a );
	va_end( a );
	puts( "" );
}
const char* mk::sym( const void*, char* o, size_t n )
{
	snprintf( o, n, "x" );
	return o;
}
void        mk::input_forget( int ) {}
void        mk::units_forget( int ) {}
void        mk::protect_forget( int ) {}
static void bad( void* p )
{
	*( volatile int* )p = 1;
}
static void good( void* p )
{
	++*( int* )p;
}
int main()
{
	setvbuf( stdout, 0, _IONBF, 0 );
	mk::guard_init( GetModuleHandle( nullptr ) );
	int  n = 0, wrong = 0;
	char r[400];
	for ( int i = 0; i < 1000; ++i )
	{
		r[0] = 0;
		wrong += mk::guarded( 0, bad, ( void* )16, r, sizeof r ) || !strstr( r, "address 0x10" );
		wrong += !mk::guarded( 0, good, &n, r, sizeof r );
	}
	printf( "n %d wrong %d: %s\n", n, wrong, r );
	return wrong != 0 || n != 1000;
}
