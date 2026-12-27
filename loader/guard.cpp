// Mods and their crashes. The loader calls a mod only through guarded(): when the mod reads a bad address, the loader
// comes back from the call, writes the place to the log and calls that mod no more. The game goes on.
#include "modkit.h"

#include <cstddef>
#include <cstdio>
#include <cstring>
#include <iterator>

namespace
{
	struct entry
	{
		char      name[MAX_PATH]; // "direct-control.dll"
		uintptr_t begin, end;
		bool      off;
	};

	entry mods[mk::max_mods] = { { "the loader", 0, 0, false } }; // index 0 is the loader itself
	int   mod_count          = 1;

#ifdef _WIN64
	void restore( CONTEXT* now, const CONTEXT& resume )
	{
		*now = resume;
	}
#else
	// The 32-bit RtlCaptureContext stores where the caller's caller goes on. This one stores the place of its own call.
	extern "C" __attribute__( ( returns_twice ) ) void capture( CONTEXT* );
	static_assert( offsetof( CONTEXT, Edi ) == 156 && offsetof( CONTEXT, Ebp ) == 180 && offsetof( CONTEXT, Esp ) == 196 );
	asm( R"(
	.text
	.globl _capture
_capture:
	mov  4(%esp), %eax
	mov  %edi, 156(%eax)
	mov  %esi, 160(%eax)
	mov  %ebx, 164(%eax)
	mov  %ebp, 180(%eax)
	mov  (%esp), %ecx
	mov  %ecx, 184(%eax)
	lea  4(%esp), %ecx
	mov  %ecx, 196(%eax)
	ret
)" );
	#define RtlCaptureContext capture

	void restore( CONTEXT* now, const CONTEXT& resume )
	{
		now->Edi = resume.Edi;
		now->Esi = resume.Esi;
		now->Ebx = resume.Ebx;
		now->Ebp = resume.Ebp;
		now->Eip = resume.Eip;
		now->Esp = resume.Esp;
	}
#endif

	struct frame
	{
		CONTEXT resume;
#ifndef _WIN64
		DWORD handlers; // the exception handlers of this thread: those of the functions that a crash leaves are gone
#endif
		frame*        outer;
		int           mod;
		volatile bool crashed;
		const void*   where;
		uintptr_t     address;
		DWORD         code;
	};
	DWORD top = TLS_OUT_OF_INDEXES; // the innermost frame of this thread

	int mod_at( const void* address )
	{
		for ( int i = 0; i < mod_count; ++i )
		{
			if ( ( uintptr_t )address >= mods[i].begin && ( uintptr_t )address < mods[i].end )
			{
				return i;
			}
		}
		return -1;
	}

	bool fatal( DWORD code )
	{
		return code == EXCEPTION_ACCESS_VIOLATION || code == EXCEPTION_ILLEGAL_INSTRUCTION || code == EXCEPTION_PRIV_INSTRUCTION || code == EXCEPTION_INT_DIVIDE_BY_ZERO;
	}

	LONG CALLBACK fault( EXCEPTION_POINTERS* info )
	{
		const EXCEPTION_RECORD& record = *info->ExceptionRecord;
		if ( !fatal( record.ExceptionCode ) )
		{
			return EXCEPTION_CONTINUE_SEARCH;
		}
		auto      f       = ( frame* )TlsGetValue( top );
		uintptr_t address = record.ExceptionCode == EXCEPTION_ACCESS_VIOLATION ? record.ExceptionInformation[1] : 0;
		if ( !f )
		{
			// a function that a mod put into the engine with hook_call or hook_vtable
			static int reports;
			int        mod = mod_at( record.ExceptionAddress );
			if ( mod >= 0 && reports++ < 8 )
			{
				char name[MAX_PATH];
				mk::log( "crash %08lx in %s at %s, address 0x%zx", record.ExceptionCode, mods[mod].name, mk::sym( record.ExceptionAddress, name, sizeof name ), ( size_t )address );
			}
			return EXCEPTION_CONTINUE_SEARCH;
		}
		f->crashed = true;
		f->where   = record.ExceptionAddress;
		f->address = address;
		f->code    = record.ExceptionCode;
		restore( info->ContextRecord, f->resume );
		return EXCEPTION_CONTINUE_EXECUTION;
	}
} // namespace

void mk::guard_init( HMODULE self )
{
	auto nt       = ( IMAGE_NT_HEADERS* )( ( char* )self + ( ( IMAGE_DOS_HEADER* )self )->e_lfanew );
	mods[0].begin = ( uintptr_t )self;
	mods[0].end   = mods[0].begin + nt->OptionalHeader.SizeOfImage;
	top           = TlsAlloc();
	AddVectoredExceptionHandler( 1, fault );
}

int mk::mod_add( HMODULE dll, const char* name )
{
	if ( mod_count == max_mods )
	{
		return -1;
	}
	auto   nt = ( IMAGE_NT_HEADERS* )( ( char* )dll + ( ( IMAGE_DOS_HEADER* )dll )->e_lfanew );
	entry& m  = mods[mod_count];
	snprintf( m.name, sizeof m.name, "%s", name );
	m.begin = ( uintptr_t )dll;
	m.end   = m.begin + nt->OptionalHeader.SizeOfImage;
	return mod_count++;
}

const char* mk::mod_name( int mod )
{
	return mods[mod].name;
}

bool mk::mod_off( int mod )
{
	return mods[mod].off;
}

// The mod that called a function of the API. A tail call leaves an address of the loader: then it is the mod that runs.
int mk::mod_calling( const void* return_address )
{
	int   mod = mod_at( return_address );
	auto* f   = ( frame* )TlsGetValue( top );
	return mod > 0 ? mod : f ? f->mod
	                         : 0;
}

// Calls fn( arg ) for a mod. False when it crashed, or when the mod is off after an earlier crash.
__attribute__( ( noinline ) ) bool mk::guarded( int mod, void ( *fn )( void* ), void* arg, char* report, size_t report_size )
{
	if ( mods[mod].off )
	{
		return false;
	}
	frame f;
	f.outer   = ( frame* )TlsGetValue( top );
	f.mod     = mod;
	f.crashed = false;
#ifndef _WIN64
	f.handlers = __readfsdword( 0 );
#endif
	RtlCaptureContext( &f.resume ); // a crash comes back to here
	if ( !f.crashed )
	{
		TlsSetValue( top, &f );
		fn( arg );
		TlsSetValue( top, f.outer );
		return true;
	}
#ifndef _WIN64
	__writefsdword( 0, f.handlers );
#endif
	TlsSetValue( top, f.outer );
	char place[MAX_PATH], text[MAX_PATH + 96];
	snprintf( text, sizeof text, "crash %08lx at %s, address 0x%zx", f.code, sym( f.where, place, sizeof place ), ( size_t )f.address );
	if ( report )
	{
		snprintf( report, report_size, "error: %s", text );
		return false;
	}
	log( "%s: %s", mods[mod].name, text );
	if ( mod )
	{
		mods[mod].off = true;
		log( "%s is switched off until the next start of the game", mods[mod].name );
		// nothing it held may stay with the player
		input_forget( mod );
		units_forget( mod );
		protect_forget( mod );
	}
	return false;
}
