#ifndef _WIN64
	#include "call32.h"

	#include <windows.h>

	#include <cstddef>
	#include <cstring>
	#include <initializer_list>

static_assert( offsetof( mk::registers, edi ) == 128 && offsetof( mk::registers, stack ) == 164 );

// uint32_t raw_call( function, registers, stack, count ); the frame pointer finds the way back, whoever removes the arguments
extern "C" uint32_t raw_call( void*, const mk::registers*, const uint32_t*, uint32_t );
extern "C" float    raw_call_float( void*, const mk::registers*, const uint32_t*, uint32_t ); // the same code
asm( R"(
	.text
	.globl _raw_call, _raw_call_float
_raw_call:
_raw_call_float:
	push %ebp
	mov  %esp, %ebp
	push %ebx
	push %esi
	push %edi
	mov  20(%ebp), %ecx
	mov  16(%ebp), %edx
1:	test %ecx, %ecx
	jz   2f
	push -4(%edx,%ecx,4)
	dec  %ecx
	jmp  1b
2:	mov  12(%ebp), %eax
	movups (%eax), %xmm0
	movups 16(%eax), %xmm1
	movups 32(%eax), %xmm2
	movups 48(%eax), %xmm3
	movups 64(%eax), %xmm4
	movups 80(%eax), %xmm5
	movups 96(%eax), %xmm6
	movups 112(%eax), %xmm7
	mov  128(%eax), %edi
	mov  132(%eax), %esi
	mov  144(%eax), %ebx
	mov  148(%eax), %edx
	mov  152(%eax), %ecx
	mov  156(%eax), %eax
	call *8(%ebp)
	lea  -12(%ebp), %esp
	pop  %edi
	pop  %esi
	pop  %ebx
	pop  %ebp
	ret
)" );

uint32_t mk::call( void* function, const registers& in, const uint32_t* stack, uint32_t count )
{
	return raw_call( function, &in, stack, count );
}

float mk::call_float( void* function, const registers& in, const uint32_t* stack, uint32_t count )
{
	return raw_call_float( function, &in, stack, count );
}

float mk::call_xmm( void* function, const registers& in, const uint32_t* stack, uint32_t count )
{
	float result;
	raw_call( function, &in, stack, count );
	asm volatile( "movss %%xmm0, %0" : "=m"( result ) );
	return result;
}

void* mk::register_hook( void ( *handler )( registers* ), uint32_t pop )
{
	static uint8_t *page, *next;
	if ( !page )
	{
		page = next = ( uint8_t* )VirtualAlloc( nullptr, 0x2000, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE );
	}
	if ( !page || next + 128 > page + 0x2000 )
	{
		return nullptr;
	}
	uint8_t* code = next;
	auto     put  = [&]( std::initializer_list<int> bytes ) {
		for ( int byte : bytes )
		{
			*code++ = ( uint8_t )byte;
		}
	};
	auto put32 = [&]( uint32_t value ) {
		memcpy( code, &value, 4 );
		code += 4;
	};
	put( { 0x60, 0x81, 0xec } ); // pushad; sub esp, 128
	put32( 128 );
	for ( int i = 0; i < 8; ++i )
	{
		put( { 0x0f, 0x11, 0x44 | i << 3, 0x24, i * 16 } ); // movups [esp + 16 i], xmm i
	}
	put( { 0x54, 0xb8 } ); // push esp; mov eax, handler
	put32( ( uint32_t )handler );
	put( { 0xff, 0xd0, 0x83, 0xc4, 0x04 } ); // call eax; add esp, 4
	for ( int i = 0; i < 8; ++i )
	{
		put( { 0x0f, 0x10, 0x44 | i << 3, 0x24, i * 16 } );
	}
	put( { 0x81, 0xc4 } ); // add esp, 128; popad; ret pop
	put32( 128 );
	put( { 0x61, 0xc2, ( int )( pop & 0xff ), ( int )( pop >> 8 ) } );
	void* made = next;
	next       = page + ( ( code - page + 15 ) & ~15 );
	FlushInstructionCache( GetCurrentProcess(), made, 128 );
	return made;
}
#endif
