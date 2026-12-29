// The loader is a stand-in dinput8.dll: the game imports it, so Windows loads it with the game.
#include "locate.h"
#include "modkit.h"

#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <initializer_list>

namespace
{
	HMODULE self;
	FILE*   log_file;
	char    base_dir[MAX_PATH];

	const gtm_api api = {
		GTM_API_VERSION,
		mk::log,
		mk::module,
		mk::find,
		mk::on_message,
		mk::add_command,
		mk::key_down,
		mk::capture_key,
		mk::control,
		mk::hook_call,
		mk::hook_vtable,
		mk::mouse_delta,
		mk::key_pressed,
		mk::selected,
		mk::select,
		mk::vehicle_of,
		mk::unit_name,
		mk::unit_is_players,
		mk::vehicle_take,
		mk::vehicle_release,
		mk::vehicle_taken,
		mk::vehicle_input,
		mk::vehicle_state,
		mk::vehicle_shell,
		mk::camera_set,
		mk::camera_get,
		mk::ground_hit,
		mk::ray_hit,
		mk::camera_fov,
		mk::screen_point,
		mk::draw_size,
		mk::draw_text,
		mk::draw_line,
		mk::soldier_take,
		mk::soldier_release,
		mk::soldier_taken,
		mk::soldier_input,
		mk::soldier_state,
		mk::vehicle_place,
		mk::vehicle_weapon,
		mk::vehicle_use,
		mk::vehicle_fire,
		mk::vehicle_seat,
		mk::in_battle,
		mk::soldier_weapon,
		mk::soldier_throw,
		mk::soldier_mount,
		mk::soldier_dismount,
		mk::vehicle_kind,
		mk::unit_at,
		mk::units,
		mk::menu_add,
		mk::menu_show,
		mk::key_name,
		mk::draw_rect,
		mk::draw_string,
		mk::text_width,
		mk::vehicle_shell_info,
		mk::vehicle_damage,
		mk::vehicle_fuel,
		mk::vehicle_sight,
		mk::shell_path,
		mk::shell_hit,
		mk::unit_spotted,
		mk::battle_area,
		mk::ground_height,
		mk::soldier_eye,
		mk::unit_protect,
		mk::unit_refill,
		mk::unit_repair,
		mk::vehicle_reload,
		mk::draw_rects,
		mk::hand_get,
		mk::hand_set,
		mk::session,
		mk::unit_damage_get,
		mk::unit_damage_set,
		mk::engine_find,
		mk::hook_calls,
		mk::mouse_hold,
	};

	void load_mods()
	{
		char pattern[MAX_PATH];
		snprintf( pattern, sizeof pattern, "%s\\mods\\*.dll", base_dir );
		WIN32_FIND_DATAA entry;
		HANDLE           search = FindFirstFileA( pattern, &entry );
		if ( search == INVALID_HANDLE_VALUE )
		{
			mk::log( "no mods in %s\\mods", base_dir );
			return;
		}
		do
		{
			char path[MAX_PATH];
			snprintf( path, sizeof path, "%s\\mods\\%s", base_dir, entry.cFileName );
			HMODULE mod  = LoadLibraryA( path );
			auto    init = mod ? ( int ( * )( const gtm_api* ) )( void* )GetProcAddress( mod, "gtm_mod_init" ) : nullptr;
			if ( !init )
			{
				mk::log( "mod %s: %s", entry.cFileName, mod ? "no gtm_mod_init export" : "cannot load" );
				continue;
			}
#ifdef _WIN64
			if ( !_stricmp( entry.cFileName, "multiplayer.dll" ) && !GetProcAddress( mod, "gtm_mod_finds_engine" ) )
			{
				mk::log( "mod %s: this old version writes to wrong places in a new build of the game: it needs an update to 1.6.0 or later", entry.cFileName );
				continue;
			}
#endif
			int index = mk::mod_add( mod, entry.cFileName );
			if ( index < 0 )
			{
				mk::log( "mod %s: too many mods", entry.cFileName );
				continue;
			}
			struct arguments
			{
				decltype( init ) init;
				int              result;
			} a{ init, 1 };
			bool ran = mk::guarded( index, []( void* p ) {
				auto a    = ( arguments* )p;
				a->result = a->init( &api ); }, &a );
			mk::log( "mod %s: %s", entry.cFileName, !ran ? "crashed at its start" : a.result ? "refused to start"
			                                                                                 : "loaded" );
		} while ( FindNextFileA( search, &entry ) );
		FindClose( search );
	}

	// Runs on the game's main thread, at least once per frame.
	void pump()
	{
		static bool      started;
		static ULONGLONG next;
		if ( !mk::engine_ready() )
		{
			return;
		}
		if ( !started )
		{
			started = true;
			mk::console_init();
			mk::input_init();
			load_mods();
#ifdef _WIN64
			locate::forget();
#endif
			mk::menu_init(); // last: the menu lies over what the mods draw
		}
		mk::input_poll();
		ULONGLONG now = GetTickCount64();
		if ( now < next )
		{
			return;
		}
		next = now + 100;
		mk::hooks_refresh();
		mk::camera_poll();
		mk::console_poll();
	}

	BOOL WINAPI hook_peek( MSG* msg, HWND wnd, UINT first, UINT last, UINT remove )
	{
		pump();
		return PeekMessageA( msg, wnd, first, last, remove );
	}

	DWORD WINAPI init_thread( void* )
	{
		char exe[MAX_PATH];
		GetModuleFileNameA( self, base_dir, sizeof base_dir );
		GetModuleFileNameA( nullptr, exe, sizeof exe );
		strcpy( strrchr( base_dir, '\\' ) + 1, "modkit" );
		CreateDirectoryA( base_dir, nullptr );

		char path[MAX_PATH];
		snprintf( path, sizeof path, "%s\\mods", base_dir );
		CreateDirectoryA( path, nullptr ); // shows the player where a mod goes
		snprintf( path, sizeof path, "%s\\modkit.log", base_dir );
		WIN32_FILE_ATTRIBUTE_DATA info;
		bool                      big = GetFileAttributesExA( path, GetFileExInfoStandard, &info ) && info.nFileSizeLow > ( 4u << 20 );
		log_file                      = fopen( path, big ? "w" : "a" );
		mk::log( "modkit %s in process %lu: %s", GTM_VERSION, GetCurrentProcessId(), GetCommandLineA() );

		// Wine prefers its own DLLs: this makes every later start of the game take the modkit's, without a launch option
		if ( GetProcAddress( GetModuleHandleA( "ntdll.dll" ), "wine_get_version" ) )
		{
#ifdef _WIN64
			for ( const char* dll : { "dinput8", "dbghelp" } )
			{
				RegSetKeyValueA( HKEY_CURRENT_USER, "Software\\Wine\\AppDefaults\\starter_x64.exe\\DllOverrides", dll, REG_SZ, "native,builtin", 15 );
			}
#else
			RegSetKeyValueA( HKEY_CURRENT_USER, "Software\\Wine\\AppDefaults\\starter.exe\\DllOverrides", "x3daudio1_7", REG_SZ, "native,builtin", 15 );
#endif
		}

		// base_main holds the message pump and can load after this DLL
		for ( int i = 0; i < 1200; ++i, Sleep( 50 ) )
		{
			HMODULE main = GetModuleHandleA( "base_main.codelib" );
			if ( !main )
			{
				continue;
			}
			if ( !mk::iat_patch( main, "USER32.dll", "PeekMessageA", ( void* )hook_peek ) )
			{
				mk::log( "base_main.codelib does not import PeekMessageA: the modkit stays off" );
			}
#ifdef _WIN64
			mk::engine_locate();
#endif
			return 0;
		}
		mk::log( "base_main.codelib did not load: the modkit stays off" );
		return 0;
	}
} // namespace

void mk::log( const char* fmt, ... )
{
	if ( !log_file )
	{
		return;
	}
	SYSTEMTIME now;
	GetLocalTime( &now );
	fprintf( log_file, "%02u:%02u:%02u.%03u ", now.wHour, now.wMinute, now.wSecond, now.wMilliseconds );
	va_list args;
	va_start( args, fmt );
	vfprintf( log_file, fmt, args );
	va_end( args );
	fputc( '\n', log_file );
	fflush( log_file );
}

const char* mk::dir()
{
	return base_dir;
}

// Points one import of mod at repl. Returns the old target, or null when mod does not import fn from dll.
void* mk::iat_patch( HMODULE mod, const char* dll, const char* fn, void* repl )
{
	auto  base = ( uint8_t* )mod;
	auto  nt   = ( IMAGE_NT_HEADERS* )( base + ( ( IMAGE_DOS_HEADER* )base )->e_lfanew );
	auto& dir  = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
	if ( !dir.VirtualAddress )
	{
		return nullptr;
	}
	for ( auto imp = ( IMAGE_IMPORT_DESCRIPTOR* )( base + dir.VirtualAddress ); imp->Name; ++imp )
	{
		if ( _stricmp( ( char* )base + imp->Name, dll ) || !imp->OriginalFirstThunk )
		{
			continue;
		}
		auto names = ( IMAGE_THUNK_DATA* )( base + imp->OriginalFirstThunk );
		auto slots = ( IMAGE_THUNK_DATA* )( base + imp->FirstThunk );
		for ( ; names->u1.AddressOfData; ++names, ++slots )
		{
			if ( IMAGE_SNAP_BY_ORDINAL( names->u1.Ordinal ) || strcmp( ( ( IMAGE_IMPORT_BY_NAME* )( base + names->u1.AddressOfData ) )->Name, fn ) )
			{
				continue;
			}
			DWORD old;
			VirtualProtect( &slots->u1.Function, sizeof( void* ), PAGE_READWRITE, &old );
			void* original     = ( void* )slots->u1.Function;
			slots->u1.Function = ( uintptr_t )repl;
			VirtualProtect( &slots->u1.Function, sizeof( void* ), old, &old );
			return original;
		}
	}
	return nullptr;
}

#ifndef _WIN64
// The 32-bit game has no dinput8.dll: there the stand-in is X3DAudio1_7.dll, which its sound library imports.
static void* x3daudio( const char* name )
{
	static HMODULE system;
	if ( !system )
	{
		char path[MAX_PATH];
		GetSystemDirectoryA( path, sizeof path - 20 );
		strcat( path, "\\X3DAudio1_7.dll" );
		system = LoadLibraryA( path );
	}
	return system ? ( void* )GetProcAddress( system, name ) : nullptr;
}

extern "C" void X3DAudioInitialize( UINT32 speakers, float speed, BYTE* instance )
{
	if ( auto real = ( decltype( &X3DAudioInitialize ) )x3daudio( "X3DAudioInitialize" ) )
	{
		real( speakers, speed, instance );
	}
}

extern "C" void X3DAudioCalculate( const BYTE* instance, const void* listener, const void* emitter, UINT32 flags, void* settings )
{
	if ( auto real = ( decltype( &X3DAudioCalculate ) )x3daudio( "X3DAudioCalculate" ) )
	{
		real( instance, listener, emitter, flags, settings );
	}
}
#else
extern "C" HRESULT WINAPI DirectInput8Create( HINSTANCE instance, DWORD version, const GUID& iid, void** out, void* outer )
{
	static HRESULT( WINAPI * real )( HINSTANCE, DWORD, const GUID&, void**, void* );
	if ( !real )
	{
		char path[MAX_PATH];
		GetSystemDirectoryA( path, sizeof path - 16 );
		strcat( path, "\\dinput8.dll" );
		HMODULE system = LoadLibraryA( path );
		real           = system ? ( decltype( real ) )( void* )GetProcAddress( system, "DirectInput8Create" ) : nullptr;
	}
	return real ? real( instance, version, iid, out, outer ) : E_FAIL;
}
#endif

BOOL WINAPI DllMain( HINSTANCE instance, DWORD reason, void* )
{
	if ( reason == DLL_PROCESS_ATTACH )
	{
		self = instance;
		mk::guard_init( instance );
		DisableThreadLibraryCalls( instance );
		// no work under the loader lock: the thread starts after it is released
		CloseHandle( CreateThread( nullptr, 0, init_thread, nullptr, 0, nullptr ) );
	}
	return TRUE;
}
