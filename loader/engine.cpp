// Engine access: build check, object lookup, message hooks.
#include "build.h"
#include "modkit.h"

#include <cstdio>
#include <cstring>
#include <iterator>

using build::at;

namespace
{
	using handler = void ( * )( void* object, void* message );

	struct pass_pair
	{
		void*   object;
		handler fn;
	};

	struct hook
	{
		char*   cls;
		char*   inst;
		char*   message;
		void*   object; // where the hook sits now
		handler original;
		struct call
		{
			gtm_message_fn fn;
			void*          user;
			int            when;
			int            mod;
		} calls[24];
		int count;
	};

	hook  hooks[96];
	int   hook_count;
	void* manager;
	int   state; // 0 not checked, 1 the build fits, -1 refused

	void run( hook& h, int when, void* object, void* message )
	{
		struct arguments
		{
			const hook::call& call;
			void *            object, *message;
		};
		for ( int c = 0; state > 0 && c < h.count; ++c )
		{
			if ( h.calls[c].when == when )
			{
				arguments a{ h.calls[c], object, message };
				mk::guarded( h.calls[c].mod, []( void* p ) {
					auto& a = *( arguments* )p;
					a.call.fn( a.object, a.message, a.call.user ); }, &a );
			}
		}
	}

	void thunk( void* object, void* message )
	{
		const char* name = at<const char*>( message, build::message_name );
		for ( int i = 0; i < hook_count; ++i )
		{
			hook& h = hooks[i];
			if ( h.object != object || strcmp( h.message, name ) )
			{
				continue;
			}
			run( h, GTM_BEFORE, object, message );
			h.original( object, message );
			run( h, GTM_AFTER, object, message );
			return;
		}
	}

	void install( hook& h )
	{
		void* object = mk::find( h.cls, h.inst );
		if ( !object )
		{
			return;
		}
		auto handlers = at<handler*>( object, build::object_handlers );
		auto names    = at<const char**>( object, build::object_handler_names );
		for ( uint32_t i = 0; i < at<uint32_t>( object, build::object_handler_count ); ++i )
		{
			if ( !names[i] || strcmp( names[i], h.message ) )
			{
				continue;
			}
			if ( handlers[i] == thunk )
			{
				return;
			}
			h.object    = object;
			h.original  = handlers[i];
			handlers[i] = thunk;
			// the pass tables of the object manager hold copies of the handler
#ifdef _WIN64
			auto pair = at<pass_pair*>( manager, build::objman_pass_pairs ), end = pair + at<uint32_t>( manager, build::objman_pass_count );
#else
			auto list = ( ( void*( ENGINE* )( void*, const char* ))at<void*>( at<void*>( manager, 0 ), build::objman_vt_listeners ) )( manager, h.message );
			auto pair = at<pass_pair*>( list, 4 ), end = at<pass_pair*>( list, 8 );
#endif
			for ( ; pair != end; ++pair )
			{
				if ( pair->object == object && pair->fn == h.original )
				{
					pair->fn = thunk;
				}
			}
			mk::log( "hooked %s of %s:%s", h.message, h.cls, h.inst );
			return;
		}
	}

	bool build_fits()
	{
#ifdef _WIN64
		static int picked = -1;
		auto       fits   = []( const build::release& r, const build::library** bad, uint32_t* seen ) {
			for ( const build::library& lib : r.libraries )
			{
				auto base = ( uint8_t* )GetModuleHandleA( lib.name );
				if ( !base )
				{
					continue;
				}
				auto nt = ( IMAGE_NT_HEADERS* )( base + ( ( IMAGE_DOS_HEADER* )base )->e_lfanew );
				if ( nt->FileHeader.TimeDateStamp != lib.timestamp || nt->OptionalHeader.SizeOfImage != lib.image_size )
				{
					*bad  = &lib;
					*seen = nt->FileHeader.TimeDateStamp;
					return false;
				}
			}
			return true;
		};
		const build::library* bad  = nullptr;
		uint32_t              seen = 0;
		if ( picked >= 0 )
		{
			if ( fits( build::releases[picked], &bad, &seen ) )
			{
				return true;
			}
			mk::log( "%s is from another game build (time stamp %08x, expected %08x): the modkit stays off until it is updated", bad->name, seen, bad->timestamp );
			return false;
		}
		for ( int i = 0; i < ( int )std::size( build::releases ); ++i )
		{
			const build::library* err = nullptr;
			uint32_t              ts  = 0;
			if ( fits( build::releases[i], &err, &ts ) )
			{
				picked        = i;
				build::active = build::releases[i].values;
				mk::log( "engine build %s", build::releases[i].name );
				return true;
			}
			if ( !bad )
			{
				bad  = err;
				seen = ts;
			}
		}
		mk::log( "%s is from another game build (time stamp %08x, expected %08x): the modkit stays off until it is updated", bad->name, seen, bad->timestamp );
		return false;
#else
		for ( const build::library& lib : build::libraries )
		{
			auto base = ( uint8_t* )GetModuleHandleA( lib.name );
			if ( !base )
			{
				continue;
			}
			auto nt = ( IMAGE_NT_HEADERS* )( base + ( ( IMAGE_DOS_HEADER* )base )->e_lfanew );
			if ( nt->FileHeader.TimeDateStamp != lib.timestamp || nt->OptionalHeader.SizeOfImage != lib.image_size )
			{
				mk::log( "%s is from another game build (time stamp %08lx, expected %08x): the modkit stays off until it is updated", lib.name, nt->FileHeader.TimeDateStamp, lib.timestamp );
				return false;
			}
		}
		return true;
#endif
	}
} // namespace

bool mk::engine_ready()
{
	if ( state < 0 )
	{
		return false;
	}
	HMODULE shell = GetModuleHandleA( "base_shell.codelib" );
	if ( !shell )
	{
		return false;
	}
	if ( !state )
	{
		state = build_fits() ? 1 : -1;
		if ( state < 0 )
		{
			return false;
		}
	}
#ifdef _WIN64
	manager = at<void*>( shell, build::objman_global );
#else
	// the frame of ShellStart is below this one on the main thread
	auto       base = ( void** )( ( NT_TIB* )NtCurrentTeb() )->StackBase;
	const auto type = ( char* )shell + build::objman_vtable;
	for ( auto at = ( void** )__builtin_frame_address( 0 ); !manager && at < base; ++at )
	{
		manager = *at == type ? at : nullptr;
	}
#endif
	return manager != nullptr;
}

void* mk::objman()
{
	return manager;
}

void* mk::module( const char* name )
{
	char full[96];
	snprintf( full, sizeof full, "%s.codelib", name );
	HMODULE mod = GetModuleHandleA( full );
	return mod ? mod : GetModuleHandleA( name );
}

char* mk::units_library()
{
#ifdef _WIN64
	return ( char* )module( "adv_physic" );
#else
	return ( char* )module( "basic_physic" );
#endif
}

void* mk::find( const char* cls, const char* inst )
{
	if ( !manager || state < 0 )
	{
		return nullptr;
	}
	const char* key[2] = { cls, inst };
	auto        fn     = ( void*( ENGINE* )( void*, const char* const* ))at<void*>( at<void*>( manager, 0 ), build::objman_vt_find );
	return fn( manager, key );
}

int mk::on_message( const char* cls, const char* inst, const char* message, int when, gtm_message_fn fn, void* user )
{
	const int mod = mod_calling( __builtin_return_address( 0 ) );
	hook*     h   = nullptr;
	if ( !cls || !inst || !message || !fn )
	{
		return -1;
	}
	for ( int i = 0; i < hook_count; ++i )
	{
		if ( !strcmp( hooks[i].cls, cls ) && !strcmp( hooks[i].inst, inst ) && !strcmp( hooks[i].message, message ) )
		{
			h = &hooks[i];
		}
	}
	if ( !h )
	{
		if ( hook_count == ( int )std::size( hooks ) )
		{
			log( "no room for a hook of %s of %s:%s", message, cls, inst );
			return -1;
		}
		h          = &hooks[hook_count];
		h->cls     = _strdup( cls );
		h->inst    = _strdup( inst );
		h->message = _strdup( message );
		++hook_count;
	}
	if ( h->count == ( int )std::size( h->calls ) )
	{
		log( "no room for one more handler of %s of %s:%s", message, cls, inst );
		return -1;
	}
	h->calls[h->count++] = { fn, user, when, mod };
	return 0;
}

// A library can load late and an object can be built again, so this runs ten times a second.
void mk::hooks_refresh()
{
	if ( !build_fits() )
	{
		state = -1;
		return;
	}
	for ( int i = 0; i < hook_count; ++i )
	{
		install( hooks[i] );
	}
}

static bool allowed( const void* p, size_t n, DWORD protections )
{
	const auto start = ( uintptr_t )p;
	if ( !p || n > UINTPTR_MAX - start )
	{
		return false;
	}
	for ( uintptr_t cur = start; cur < start + n; )
	{
		MEMORY_BASIC_INFORMATION info;
		if ( !VirtualQuery( ( void* )cur, &info, sizeof info ) || info.State != MEM_COMMIT || ( info.Protect & PAGE_GUARD ) || !( info.Protect & protections ) )
		{
			return false;
		}
		cur = ( uintptr_t )info.BaseAddress + info.RegionSize;
	}
	return true;
}

bool mk::readable( const void* p, size_t n )
{
	return allowed( p, n, PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY );
}

bool mk::writable( const void* p, size_t n )
{
	return allowed( p, n, PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY );
}

// Triggers a control of the game by its name in the key binding table ("do_pause"), as a key press or release.
int mk::control( const char* name, int down )
{
	void* user = find( "i_user", "user" );
	if ( !user )
	{
		return -1;
	}
	build::input_record record = { 0, down ? 0 : build::record_released, down ? -1.0f : 1.0f, 0, "keyboard" };
	auto                fn     = ( void( ENGINE* )( void*, build::input_record*, const char* ) )at<void*>( at<void*>( user, 0 ), build::user_vt_dispatch );
	fn( user, &record, name );
	return 0;
}

static void patch( void* where, const void* bytes, size_t n )
{
	DWORD old;
	VirtualProtect( where, n, PAGE_EXECUTE_READWRITE, &old );
	memcpy( where, bytes, n );
	VirtualProtect( where, n, old, &old );
	FlushInstructionCache( GetCurrentProcess(), where, n );
}

// A 14-byte "jmp target" within reach of a rel32 at site: in the first page of the site's own library, behind its header.
// On Windows the game takes all memory around its libraries, so a page of our own does not fit there.
static void* near_jump( [[maybe_unused]] const uint8_t* site, void* target )
{
#ifndef _WIN64
	return target; // a rel32 reaches everything
#else
	HMODULE library;
	if ( !GetModuleHandleExA( GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, ( const char* )site, &library ) )
	{
		return nullptr;
	}
	auto                 base      = ( uint8_t* )library;
	auto                 header    = ( const IMAGE_NT_HEADERS* )( base + ( ( const IMAGE_DOS_HEADER* )base )->e_lfanew );
	static const uint8_t empty[16] = {};
	for ( size_t at = ( header->OptionalHeader.SizeOfHeaders + 15 ) & ~size_t( 15 ); at + 16 <= 0x1000; at += 16 )
	{
		uint8_t* stub = base + at;
		if ( mk::readable( stub, 16 ) && !memcmp( stub, empty, 16 ) )
		{
			uint8_t jump[14] = { 0xff, 0x25 }; // jmp [rip+0]
			memcpy( jump + 6, &target, 8 );
			patch( stub, jump, sizeof jump );
			DWORD old;
			return VirtualProtect( stub, sizeof jump, PAGE_EXECUTE_READ, &old ) ? stub : nullptr;
		}
	}
	return nullptr;
#endif
}

// Points the "call rel32" at site to target. Returns the function it called before, or null when site is no such call.
void* mk::hook_call( void* site, void* target )
{
	auto code = ( uint8_t* )site;
	if ( !readable( code, 5 ) || code[0] != 0xe8 )
	{
		return nullptr;
	}
	int32_t old;
	memcpy( &old, code + 1, 4 );
	void* stub = near_jump( code, target );
	if ( !stub )
	{
		return nullptr;
	}
	int32_t rel = ( int32_t )( ( uint8_t* )stub - ( code + 5 ) );
	patch( code + 1, &rel, 4 );
	return code + 5 + old;
}

// Replaces one slot of a vtable. Returns the old function.
void* mk::hook_vtable( void* vtable, size_t offset, void* target )
{
#ifndef _WIN64
	if ( offset >= build::none )
	{
		return nullptr;
	}
#endif
	void** slot = ( void** )( ( char* )vtable + offset );
	if ( !readable( slot, sizeof *slot ) )
	{
		return nullptr;
	}
	void* old = *slot;
	patch( slot, &target, sizeof target );
	return old;
}

// "adv_physic+0x189f58" for an address inside a library, the plain number otherwise.
const char* mk::sym( const void* addr, char* buf, size_t n )
{
	HMODULE mod;
	char    path[MAX_PATH];
	if ( addr && GetModuleHandleExA( GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, ( const char* )addr, &mod ) && GetModuleFileNameA( mod, path, sizeof path ) )
	{
		char* name = strrchr( path, '\\' );
		name       = name ? name + 1 : path;
		if ( char* dot = strrchr( name, '.' ) )
		{
			*dot = 0;
		}
		snprintf( buf, n, "%s+0x%zx", name, ( size_t )( ( const char* )addr - ( const char* )mod ) );
	}
	else
	{
		snprintf( buf, n, "0x%zx", ( size_t )addr );
	}
	return buf;
}
