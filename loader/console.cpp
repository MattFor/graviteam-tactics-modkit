// The console: commands arrive in modkit/command.txt, answers go to modkit/modkit.log (docs/console.md).
#include "build.h"
#include "modkit.h"

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// Calls fn with up to eight arguments. The first four go in both register sets, so a float fits any of them.
extern "C" uint64_t mk_call( void* fn, const uint64_t* ints, const float* floats );
#ifndef _WIN64
// The first argument goes in ecx, as the object, and the seven others on the stack. The callee may remove them or not.
__asm__(
		".intel_syntax noprefix\n"
		".globl _mk_call\n"
		"_mk_call:\n"
		"	push ebp\n"
		"	mov ebp, esp\n"
		"	mov edx, [ebp+12]\n"
		"	push [edx+56]\n"
		"	push [edx+48]\n"
		"	push [edx+40]\n"
		"	push [edx+32]\n"
		"	push [edx+24]\n"
		"	push [edx+16]\n"
		"	push [edx+8]\n"
		"	mov ecx, [edx]\n"
		"	call [ebp+8]\n"
		"	mov esp, ebp\n"
		"	pop ebp\n"
		"	ret\n"
		".att_syntax\n"
);
#else
__asm__(
		".intel_syntax noprefix\n"
		".globl mk_call\n"
		"mk_call:\n"
		"	push rbp\n"
		"	mov rbp, rsp\n"
		"	sub rsp, 0x40\n"
		"	mov rax, rcx\n"
		"	mov r10, rdx\n"
		"	movss xmm0, [r8]\n"
		"	movss xmm1, [r8+4]\n"
		"	movss xmm2, [r8+8]\n"
		"	movss xmm3, [r8+12]\n"
		"	mov rcx, [r10+32]\n"
		"	mov [rsp+0x20], rcx\n"
		"	mov rcx, [r10+40]\n"
		"	mov [rsp+0x28], rcx\n"
		"	mov rcx, [r10+48]\n"
		"	mov [rsp+0x30], rcx\n"
		"	mov rcx, [r10+56]\n"
		"	mov [rsp+0x38], rcx\n"
		"	mov rcx, [r10]\n"
		"	mov rdx, [r10+8]\n"
		"	mov r8, [r10+16]\n"
		"	mov r9, [r10+24]\n"
		"	call rax\n"
		"	mov rsp, rbp\n"
		"	pop rbp\n"
		"	ret\n"
		".att_syntax\n"
);
#endif

using build::at;

namespace
{
	struct command
	{
		const char*    name;
		const char*    help;
		gtm_command_fn fn;
		void*          user;
		int            mod;
	};

	command   commands[96];
	int       command_count;
	char      answer[1 << 16];
	char      scratch[8][256]; // $0..$7: buffers for out parameters
	uintptr_t last_result;     // %: what the last call returned

	struct writer
	{
		char*  buf;
		size_t size;
		size_t len = 0;

		void operator()( const char* fmt, ... ) __attribute__( ( format( gnu_printf, 2, 3 ) ) )
		{
			if ( len >= size )
			{
				return;
			}
			va_list args;
			va_start( args, fmt );
			int n = vsnprintf( buf + len, size - len, fmt, args );
			va_end( args );
			len = n < 0 ? len : len + ( size_t )n < size ? len + ( size_t )n
			                                             : size;
		}
	};

	// Splits off the next word of s. Returns an empty string at the end.
	const char* word( char*& s )
	{
		while ( *s == ' ' || *s == '\t' )
		{
			++s;
		}
		char* start = s;
		while ( *s && *s != ' ' && *s != '\t' )
		{
			++s;
		}
		if ( *s )
		{
			*s++ = 0;
		}
		return start;
	}

	// Address expressions: hex numbers, library names, names of build.h, @class:instance, $N, %, [x] reads a pointer, joined
	// by + and -.
	struct parser
	{
		const char* p;
		const char* error = nullptr;

		uintptr_t fail( const char* why )
		{
			error = error ? error : why;
			return 0;
		}

		uintptr_t term()
		{
			if ( *p == '[' )
			{
				++p;
				uintptr_t address = sum();
				if ( *p != ']' )
				{
					return fail( "missing ]" );
				}
				++p;
				if ( error || !mk::readable( ( void* )address, sizeof( void* ) ) )
				{
					return fail( "cannot read the pointer in [ ]" );
				}
				return *( uintptr_t* )address;
			}
			char   name[128];
			size_t n = 0;
			while ( *p && !strchr( "+-[]", *p ) && n < sizeof name - 1 )
			{
				name[n++] = *p++;
			}
			name[n] = 0;
			if ( !n )
			{
				return fail( "empty address" );
			}
			if ( !strcmp( name, "%" ) )
			{
				return last_result;
			}
			if ( name[0] == '$' && name[1] >= '0' && name[1] < '8' && !name[2] )
			{
				return ( uintptr_t )scratch[name[1] - '0'];
			}
			if ( name[0] == '@' )
			{
				char* colon = strchr( name, ':' );
				if ( !colon )
				{
					return fail( "write an object as @class:instance" );
				}
				*colon       = 0;
				void* object = mk::find( name + 1, colon + 1 );
				return object ? ( uintptr_t )object : fail( "no such object" );
			}
			char*     end;
			uintptr_t value = strtoull( name, &end, 16 );
			if ( !*end )
			{
				return value;
			}
#ifdef _WIN64
			for ( const auto* place = build::engine::place::first; place; place = place->next )
			{
				if ( !strcmp( place->name, name ) )
				{
					return place->value == build::none ? fail( "this build of the game does not have it" ) : place->value;
				}
			}
#endif
			void* mod = mk::module( name );
			return mod ? ( uintptr_t )mod : fail( "not a number, a name, a loaded library or an object" );
		}

		uintptr_t sum()
		{
			uintptr_t value = term();
			while ( !error && ( *p == '+' || *p == '-' ) )
			{
				char op = *p++;
				value   = op == '+' ? value + term() : value - term();
			}
			return value;
		}
	};

	bool address( const char* text, uintptr_t& out, writer& w )
	{
		parser s{ text };
		out = s.sum();
		if ( !s.error && *s.p )
		{
			s.fail( "unexpected character" );
		}
		if ( s.error )
		{
			w( "error: %s: %s", text, s.error );
		}
		return !s.error;
	}

	size_t type_size( const char* type )
	{
		static const struct
		{
			const char* name;
			size_t      size;
		} types[] = { { "u8", 1 }, { "u16", 2 }, { "u32", 4 }, { "i32", 4 }, { "u64", 8 }, { "f32", 4 }, { "f64", 8 }, { "ptr", 8 }, { "str", 1 } };
		for ( auto& t : types )
		{
			if ( !strcmp( t.name, type ) )
			{
				return t.size;
			}
		}
		return 0;
	}

	void cmd_read( const char* args, char* reply, size_t size, void* )
	{
		writer w{ reply, size };
		char   line[512];
		char*  s              = strncpy( line, args, sizeof line - 1 );
		line[sizeof line - 1] = 0;
		const char* type      = word( s );
		const char* where     = word( s );
		const char* count_arg = word( s );
		size_t      each      = type_size( type );
		uintptr_t   a;
		if ( !each )
		{
			w( "error: usage: read u8|u16|u32|i32|u64|f32|f64|ptr|str ADDRESS [COUNT]" );
			return;
		}
		if ( !address( where, a, w ) )
		{
			return;
		}
		size_t count = *count_arg ? strtoull( count_arg, nullptr, 0 ) : 1;
		if ( !strcmp( type, "str" ) )
		{
			for ( size_t i = 0; i < 255 && mk::readable( ( char* )a + i, 1 ) && ( ( char* )a )[i]; ++i )
			{
				w( "%c", ( ( char* )a )[i] );
			}
			return;
		}
		if ( count > SIZE_MAX / each || !mk::readable( ( void* )a, each * count ) )
		{
			w( "error: cannot read %zu x %zu bytes at 0x%zx", count, each, ( size_t )a );
			return;
		}
		for ( size_t i = 0; i < count; ++i )
		{
			void* p = ( char* )a + i * each;
			char  name[MAX_PATH];
			switch ( type[0] == 'p' ? 'p' : type[0] == 'f' ? ( each == 4 ? 'f' : 'd' )
			                        : type[0] == 'i'       ? 'i'
			                                               : ( char )( '0' + each ) )
			{
				case 'p':
					w( "+0x%zx %s\n", i * each, mk::sym( *( void** )p, name, sizeof name ) );
					break;
				case 'f':
					w( "%g ", ( double )*( float* )p );
					break;
				case 'd':
					w( "%g ", *( double* )p );
					break;
				case 'i':
					w( "%d ", *( int32_t* )p );
					break;
				case '1':
					w( "%u ", *( uint8_t* )p );
					break;
				case '2':
					w( "%u ", *( uint16_t* )p );
					break;
				case '4':
					w( "%u ", *( uint32_t* )p );
					break;
				default:
					w( "0x%llx ", ( unsigned long long )*( uint64_t* )p );
					break;
			}
		}
	}

	void cmd_write( const char* args, char* reply, size_t size, void* )
	{
		writer w{ reply, size };
		char   line[512];
		char*  s              = strncpy( line, args, sizeof line - 1 );
		line[sizeof line - 1] = 0;
		const char* type      = word( s );
		const char* where     = word( s );
		size_t      each      = type_size( type );
		uintptr_t   a;
		if ( !each )
		{
			w( "error: usage: write u8|u16|u32|i32|u64|f32|f64|ptr|str ADDRESS VALUE..." );
			return;
		}
		if ( !address( where, a, w ) )
		{
			return;
		}
		if ( !strcmp( type, "str" ) )
		{
			const char* text = word( s );
			if ( !mk::writable( ( void* )a, strlen( text ) + 1 ) )
			{
				w( "error: cannot write at 0x%zx", ( size_t )a );
				return;
			}
			strcpy( ( char* )a, text );
			w( "wrote 1" );
			return;
		}
		size_t count = 0;
		for ( const char* value = word( s ); *value; value = word( s ), ++count )
		{
			void* p = ( char* )a + count * each;
			if ( !mk::writable( p, each ) )
			{
				w( "error: cannot write at 0x%zx", ( size_t )p );
				return;
			}
			uintptr_t pointer;
			if ( type[0] == 'p' )
			{
				if ( !address( value, pointer, w ) )
				{
					return;
				}
				*( uintptr_t* )p = pointer;
			}
			else if ( type[0] == 'f' && each == 4 )
			{
				*( float* )p = strtof( value, nullptr );
			}
			else if ( type[0] == 'f' )
			{
				*( double* )p = strtod( value, nullptr );
			}
			else
			{
				uint64_t v = ( uint64_t )strtoll( value, nullptr, 0 );
				memcpy( p, &v, each );
			}
		}
		w( "wrote %zu", count );
	}

	void cmd_dump( const char* args, char* reply, size_t size, void* )
	{
		writer w{ reply, size };
		char   line[512];
		char*  s              = strncpy( line, args, sizeof line - 1 );
		line[sizeof line - 1] = 0;
		const char* where     = word( s );
		const char* len_arg   = word( s );
		uintptr_t   a;
		if ( !address( where, a, w ) )
		{
			return;
		}
		size_t len = *len_arg ? strtoull( len_arg, nullptr, 0 ) : 64;
		if ( !mk::readable( ( void* )a, len ) )
		{
			w( "error: cannot read %zu bytes at 0x%zx", len, ( size_t )a );
			return;
		}
		for ( size_t row = 0; row < len; row += 16 )
		{
			w( "+0x%03zx ", row );
			for ( size_t i = row; i < row + 16; ++i )
			{
				i < len ? w( " %02x", ( ( uint8_t* )a )[i] ) : w( "   " );
			}
			w( "  " );
			for ( size_t i = row; i < row + 16 && i < len; ++i )
			{
				char c = ( ( char* )a )[i];
				w( "%c", c >= 32 && c < 127 ? c : '.' );
			}
			w( "\n" );
		}
	}

	// call ADDRESS [ARG...]: an argument is an address expression, f:1.5 (float) or s:text (C string).
	void cmd_call( const char* args, char* reply, size_t size, void* user )
	{
		writer      w{ reply, size };
		static char line[1024];
		char*       s         = strncpy( line, args, sizeof line - 1 );
		line[sizeof line - 1] = 0;
		const char* where     = word( s );
		uintptr_t   fn;
		uint64_t    ints[8]   = {};
		float       floats[4] = {};
		if ( !address( where, fn, w ) )
		{
			return;
		}
		if ( !mk::readable( ( void* )fn, 1 ) )
		{
			w( "error: 0x%zx is not code", ( size_t )fn );
			return;
		}
		int n = 0;
		for ( const char* arg = word( s ); *arg && n < 8; arg = word( s ), ++n )
		{
			if ( !strncmp( arg, "f:", 2 ) )
			{
				float f = strtof( arg + 2, nullptr );
				memcpy( &ints[n], &f, sizeof f );
				if ( n < 4 )
				{
					floats[n] = f;
				}
			}
			else if ( !strncmp( arg, "s:", 2 ) )
			{
				ints[n] = ( uintptr_t )( arg + 2 );
			}
			else
			{
				uintptr_t v;
				if ( !address( arg, v, w ) )
				{
					return;
				}
				ints[n] = v;
			}
		}
		if ( user )
		{
			float f = ( ( float ( * )( void*, const uint64_t*, const float* ) )( void* )mk_call )( ( void* )fn, ints, floats );
			w( "%g", ( double )f );
			return;
		}
		last_result = mk_call( ( void* )fn, ints, floats );
		char name[MAX_PATH];
		w( "%s", mk::sym( ( void* )last_result, name, sizeof name ) );
	}

	void cmd_objects( const char* args, char* reply, size_t size, void* )
	{
		writer w{ reply, size };
		void*  manager = mk::objman();
		auto   objects = at<void**>( manager, build::objman_objects );
		for ( uint32_t i = 0; i < at<uint32_t>( manager, build::objman_object_count ); ++i )
		{
			if ( !objects[i] || !mk::readable( objects[i], 0x100 ) )
			{
				continue;
			}
			const char* name = &at<char>( objects[i], build::object_name );
			char        vt[MAX_PATH];
			if ( !*args || strstr( name, args ) )
			{
				w( "%s 0x%zx %s\n", name, ( size_t )objects[i], mk::sym( at<void*>( objects[i], 0 ), vt, sizeof vt ) );
			}
		}
	}

	// One line for each place of a vehicle's crew: its index, name, whether it is manned, and its weapons.
	void cmd_crew( const char* args, char* reply, size_t size, void* )
	{
		writer    w{ reply, size };
		void*     vehicle = mk::find( "i_techn", args );
		gtm_place place;
		if ( !vehicle )
		{
			w( "error: no vehicle %s", args );
		}
		for ( int i = 0; vehicle && !mk::vehicle_place( vehicle, i, &place ); ++i )
		{
			w( "%d %s %s%s", i, place.name, place.manned ? "manned" : place.soldier ? "unfit"
			                                                                        : "empty",
			   place.mounted ? " aims" : "" );
			gtm_weapon weapon;
			for ( int n = 0; !mk::vehicle_weapon( vehicle, i, n, &weapon ); ++n )
			{
				w( " | %s%s%s rounds %d shots %d %s", weapon.name, n < place.mounted ? "" : " loose", weapon.automatic ? " auto" : "", weapon.rounds, weapon.shots, weapon.loaded ? "loaded" : "empty" );
			}
			w( "\n" );
		}
	}

	// damage VEHICLE: its parts that a hit can break, its fuel and its ammunition
	void cmd_damage( const char* args, char* reply, size_t size, void* )
	{
		static const char* const names[GTM_PARTS] = { "engine", "transmission", "left track", "right track", "wheels", "barrel", "gun drive", "turret drive", "optics", "radio", "fuel tanks", "ammunition", "battery", "autoloader", "fire" };
		writer                   w{ reply, size };
		void*                    vehicle = mk::find( "i_techn", args );
		float                    level[GTM_PARTS];
		if ( mk::vehicle_damage( vehicle, level, GTM_PARTS ) )
		{
			w( "error: no vehicle %s", args );
			return;
		}
		for ( int i = 0; i < GTM_PARTS; ++i )
		{
			if ( level[i] >= 0 )
			{
				w( "%s %.2f\n", names[i], ( double )level[i] );
			}
		}
		w( "fuel %.2f\n", ( double )mk::vehicle_fuel( vehicle ) );
		gtm_shell      shell;
		gtm_shell_info info;
		for ( int i = 0; !mk::vehicle_shell( vehicle, i, &shell ) && !mk::vehicle_shell_info( vehicle, i, &info ); ++i )
		{
			w( "shell %d %s: %s | %s | %s, %d rounds\n", i, shell.name, info.name, info.short_name, info.kind, shell.rounds );
		}
	}

	// sight VEHICLE: what each place sees through, where its gun points and where its shell goes
	void cmd_sight( const char* args, char* reply, size_t size, void* )
	{
		writer    w{ reply, size };
		void*     vehicle = mk::find( "i_techn", args );
		gtm_place place;
		gtm_sight sight;
		if ( !vehicle )
		{
			w( "error: no vehicle %s", args );
			return;
		}
		for ( int i = 0; !mk::vehicle_place( vehicle, i, &place ); ++i )
		{
			if ( !mk::vehicle_sight( vehicle, i, &sight ) )
			{
				w( "%d %s sight %s optical %d fov %.3f zoom %.2f eye %.2f %.2f %.2f forward %.4f %.4f %.4f hatch %.2f %.2f %.2f\n", i, place.name, sight.name, sight.optical, ( double )sight.fov, ( double )sight.zoom, ( double )sight.eye[0], ( double )sight.eye[1], ( double )sight.eye[2], ( double )sight.forward[0], ( double )sight.forward[1], ( double )sight.forward[2], ( double )sight.hatch[0], ( double )sight.hatch[1], ( double )sight.hatch[2] );
			}
		}
		float point[3], spread;
		void* unit;
		float time = mk::shell_path( vehicle, 1000, point );
		w( "after 1000 m: %.2f %.2f %.2f, %.3f s\n", ( double )point[0], ( double )point[1], ( double )point[2], ( double )time );
		if ( mk::shell_hit( vehicle, point, &unit, &spread ) )
		{
			w( "hits %.2f %.2f %.2f, %s, spread %.2f m\n", ( double )point[0], ( double )point[1], ( double )point[2], unit ? mk::unit_name( unit ) : "no unit", ( double )spread );
		}
	}

	void cmd_messages( const char* args, char* reply, size_t size, void* )
	{
		writer    w{ reply, size };
		uintptr_t a;
		if ( !address( args, a, w ) )
		{
			return;
		}
		if ( !mk::readable( ( void* )a, 0x100 ) )
		{
			w( "error: not an object" );
			return;
		}
		auto handlers = at<void**>( ( void* )a, build::object_handlers );
		auto names    = at<const char**>( ( void* )a, build::object_handler_names );
		for ( uint32_t i = 0; i < at<uint32_t>( ( void* )a, build::object_handler_count ); ++i )
		{
			char name[MAX_PATH];
			if ( names[i] )
			{
				w( "%s %s\n", names[i], mk::sym( handlers[i], name, sizeof name ) );
			}
		}
	}

	void cmd_links( const char* args, char* reply, size_t size, void* )
	{
		writer    w{ reply, size };
		uintptr_t a;
		if ( !address( args, a, w ) )
		{
			return;
		}
		if ( !mk::readable( ( void* )a, 0x100 ) )
		{
			w( "error: not an object" );
			return;
		}
		char* links = at<char*>( ( void* )a, build::object_links );
		for ( uint32_t i = 0; i < at<uint32_t>( ( void* )a, build::object_link_count ); ++i )
		{
			char*  link = links + i * build::link_size;
			void** slot = at<void**>( link, 2 * sizeof( void* ) );
			w( "+0x%zx %s:%s 0x%zx\n", ( size_t )( ( char* )slot - ( char* )a ), at<const char*>( link, 0 ), at<const char*>( link, sizeof( void* ) ), mk::readable( slot, sizeof *slot ) ? ( size_t )*slot : 0 );
		}
	}

	// control NAME [down|up]: without a state, a press and a release
	void cmd_control( const char* args, char* reply, size_t size, void* )
	{
		writer w{ reply, size };
		char   line[128];
		char*  s              = strncpy( line, args, sizeof line - 1 );
		line[sizeof line - 1] = 0;
		const char* name      = word( s );
		const char* state     = word( s );
		int         rc        = 0;
		if ( strcmp( state, "up" ) )
		{
			rc = mk::control( name, 1 );
		}
		if ( strcmp( state, "down" ) )
		{
			rc = mk::control( name, 0 );
		}
		w( rc ? "error: the game has no controls yet" : "ok" );
	}

	// key VK [down|up]: a key or mouse button as the engine's own input code reports it
	void cmd_key( const char* args, char* reply, size_t size, void* )
	{
		writer w{ reply, size };
		char   line[128];
		char*  s              = strncpy( line, args, sizeof line - 1 );
		line[sizeof line - 1] = 0;
		int         vk        = ( int )strtol( word( s ), nullptr, 0 );
		const char* state     = word( s );
		if ( strcmp( state, "up" ) )
		{
			mk::send_key( vk, 1 );
		}
		if ( strcmp( state, "down" ) )
		{
			mk::send_key( vk, 0 );
		}
		w( "ok" );
	}

	// mouse DX DY: mouse movement for the mods, in counts. Without them: how far it moved, and the cursor
	void cmd_mouse( const char* args, char* reply, size_t size, void* )
	{
		writer w{ reply, size };
		int    dx = 0, dy = 0;
		if ( sscanf( args, "%d %d", &dx, &dy ) == 2 )
		{
			mk::mouse_move( dx, dy );
			w( "ok" );
			return;
		}
		CURSORINFO cursor = { sizeof cursor, 0, nullptr, {} };
		GetCursorInfo( &cursor );
		mk::mouse_delta( &dx, &dy );
		w( "moved %d %d cursor %s at %ld %ld", dx, dy, cursor.flags & CURSOR_SHOWING ? "shown" : "hidden", cursor.ptScreenPos.x, cursor.ptScreenPos.y );
	}

	void cmd_help( const char*, char* reply, size_t size, void* )
	{
		writer w{ reply, size };
		for ( int i = 0; i < command_count; ++i )
		{
			w( "%s %s\n", commands[i].name, commands[i].help );
		}
	}

	void run( char* line )
	{
		const char* id   = word( line );
		const char* name = word( line );
		if ( !*name )
		{
			return;
		}
		answer[0] = 0;
		int i     = 0;
		while ( i < command_count && strcmp( commands[i].name, name ) )
		{
			++i;
		}
		if ( i == command_count )
		{
			snprintf( answer, sizeof answer, "error: no command %s (try help)", name );
		}
		else
		{
			mk::log( "[%s] > %s %s", id, name, line );
			struct arguments
			{
				const command& c;
				const char*    line;
			} a{ commands[i], line };
			// a wrong address in a command of the console is an answer, not the end of the game
			mk::guarded( a.c.mod, []( void* p ) {
				auto a = ( arguments* )p;
				a->c.fn( a->line, answer, sizeof answer, a->c.user ); }, &a, a.c.mod ? nullptr : answer, sizeof answer );
		}
		for ( char* row = strtok( answer, "\n" ); row; row = strtok( nullptr, "\n" ) )
		{
			mk::log( "[%s] %s", id, row );
		}
		mk::log( "[%s] done", id );
	}
} // namespace

int mk::add_command( const char* name, const char* help, gtm_command_fn fn, void* user )
{
	if ( command_count == ( int )( sizeof commands / sizeof *commands ) || !name || !help || !fn )
	{
		return -1;
	}
	commands[command_count++] = { name, help, fn, user, mod_calling( __builtin_return_address( 0 ) ) };
	return 0;
}

void mk::console_init()
{
	add_command( "help", "", cmd_help, nullptr );
	add_command( "read", "TYPE ADDRESS [COUNT]: u8 u16 u32 i32 u64 f32 f64 ptr str", cmd_read, nullptr );
	add_command( "write", "TYPE ADDRESS VALUE...", cmd_write, nullptr );
	add_command( "dump", "ADDRESS [LENGTH]: hex dump", cmd_dump, nullptr );
	add_command( "call", "ADDRESS [ARG...]: call a function, print rax; ARG is an address, f:FLOAT or s:TEXT", cmd_call, nullptr );
	add_command( "callf", "ADDRESS [ARG...]: the same, print the float result", cmd_call, ( void* )1 );
	add_command( "objects", "[TEXT]: engine objects whose name holds TEXT", cmd_objects, nullptr );
	add_command( "crew", "VEHICLE: the places of its crew and their weapons", cmd_crew, nullptr );
	add_command( "damage", "VEHICLE: how damaged its parts are, its fuel and its ammunition", cmd_damage, nullptr );
	add_command( "sight", "VEHICLE: the sights of its crew and where its shell goes", cmd_sight, nullptr );
	add_command( "messages", "OBJECT: message handlers of an object", cmd_messages, nullptr );
	add_command( "links", "OBJECT: objects it links to, with the offset of each pointer", cmd_links, nullptr );
	add_command( "control", "NAME [down|up]: trigger a control of the key binding table, such as do_pause", cmd_control, nullptr );
	add_command( "key", "VK [down|up]: press a key or mouse button (virtual-key code, 0x for hex)", cmd_key, nullptr );
	add_command( "mouse", "[DX DY]: move the mouse for the mods, or print how far it moved since the last time and if the cursor shows", cmd_mouse, nullptr );
}

// Each line of command.txt is "ID COMMAND ARGS". The answer lines carry [ID] and end with "[ID] done".
void mk::console_poll()
{
	char path[MAX_PATH];
	snprintf( path, sizeof path, "%s\\command.txt", dir() );
	FILE* file = fopen( path, "rb" );
	if ( !file )
	{
		return;
	}
	static char text[1 << 14];
	size_t      n = fread( text, 1, sizeof text - 1, file );
	text[n]       = 0;
	fclose( file );
	DeleteFileA( path );
	char* next = text;
	while ( next && *next )
	{
		char* line = next;
		next       = strpbrk( line, "\r\n" );
		if ( next )
		{
			*next++ = 0;
		}
		run( line );
	}
}
