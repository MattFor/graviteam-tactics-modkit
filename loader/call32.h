// The inner functions of the 32-bit engine: link-time optimisation gave each one its own way to pass arguments, in any
// registers and on the stack. A call names them all, and a hook gets them all.
#pragma once
#ifndef _WIN64
	#include <bit>
	#include <cstdint>

namespace mk
{
	struct registers // as the hook's stub saves them
	{
		float    xmm[8][4];
		uint32_t edi, esi, ebp, esp, ebx, edx, ecx, eax;
		uint32_t back;     // return address, in a hook only
		uint32_t stack[1]; // first stack argument, in a hook only
	};

	// Calls the function with these registers and stack arguments, removes the arguments, returns eax.
	uint32_t call( void* function, const registers& in, const uint32_t* stack = nullptr, uint32_t count = 0 );
	// The same for a function that returns a float (in st0).
	float call_float( void* function, const registers& in, const uint32_t* stack = nullptr, uint32_t count = 0 );
	// The same for one that returns it in xmm0.
	float call_xmm( void* function, const registers& in, const uint32_t* stack = nullptr, uint32_t count = 0 );

	// Makes a function for hook_call and hook_vtable that hands the registers to the handler, takes them back with its
	// changes, and removes "pop" bytes of stack arguments, as the function that it replaces does.
	void* register_hook( void ( *handler )( registers* ), uint32_t pop );

	template <typename T>
	uint32_t word( T value )
	{
		return std::bit_cast<uint32_t>( value );
	}
} // namespace mk
#endif
