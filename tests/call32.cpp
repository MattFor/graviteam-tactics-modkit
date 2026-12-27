// Self-check of loader/call32.cpp: i686-w64-mingw32-g++ -std=c++20 -static -msse2 -mstackrealign -I loader tests/call32.cpp loader/call32.cpp
#include "call32.h"

#include <cstdio>

// eax + 10 esi + 100 xmm1 + the two stack arguments, which it removes itself
extern "C" int odd();
asm( R"(
	.text
	.globl _odd
_odd:
	imul $10, %esi, %edx
	add  %edx, %eax
	cvttss2si %xmm1, %edx
	imul $100, %edx, %edx
	add  %edx, %eax
	add  4(%esp), %eax
	add  8(%esp), %eax
	ret  $8
)" );
extern "C" float half(); // xmm0 / 2 in st0
asm( ".text\n.globl _half\n_half:\n sub $4,%esp\n movss %xmm0,(%esp)\n flds (%esp)\n fmuls _point5\n add $4,%esp\n ret" );
extern "C" const float point5 = 0.5f;

static uint32_t seen;
static void     handler( mk::registers* r )
{
	seen = r->stack[0] * 1000 + r->stack[1];
	r->esi += 1; // the original gets the change
	r->eax = mk::call( ( void* )odd, *r, r->stack, 2 );
}

int main()
{
	mk::registers r = {};
	r.eax = 1, r.esi = 2, r.xmm[1][0] = 3;
	uint32_t stack[2] = { 4000, 50000 };
	int      failed   = 0;
	auto     check    = [&]( const char* what, long got, long want ) { failed += got != want, printf( "%s %s: %ld\n", got == want ? "ok  " : "FAIL", what, got ); };
	check( "a call with registers", mk::call( ( void* )odd, r, stack, 2 ), 54321 );
	void* hook = mk::register_hook( handler, 8 );
	for ( int i = 0; i < 1000; ++i ) // a wrong stack would crash
	{
		mk::call( hook, r, stack, 2 );
	}
	check( "a hook changes a register", mk::call( hook, r, stack, 2 ), 54331 );
	check( "a hook reads the stack", seen, 4050000 );
	r.xmm[0][0] = 7;
	check( "a float result", ( long )( mk::call_float( ( void* )half, r ) * 10 ), 35 );
	check( "a float result in xmm0", ( long )( mk::call_xmm( ( void* )half, r ) * 10 ), 70 ); // half() leaves its argument there
	return failed;
}
