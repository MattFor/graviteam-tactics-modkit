// Keys and mouse buttons: what a mod reads and what the game is allowed to see.
// The filter sits on i_proxy, where every key and button arrives as a record before the game maps it to a control.
#include "build.h"
#include "modkit.h"

#include <cstdio>
#include <cstring>

namespace
{
	// a mod is one bit in a mask, so two mods can read and hide the same key
	static_assert( mk::max_mods <= 32 );
	bool     held[256];     // as the engine reports them
	uint32_t captured[256]; // the mods that hide it from the game
	bool     dropped[256];  // the press was hidden, so the release must be too
	uint32_t pressed[256];  // the mods that have not asked since it went down
	int      mouse_x, mouse_y;
	int      seen_x[mk::max_mods], seen_y[mk::max_mods]; // where the mouse was when a mod asked last

	// Raw mouse movement, from the window messages i_input gets. It does not stop at the screen edge.
	void raw_mouse( void*, void* message, void* )
	{
		if ( *( uint32_t* )( ( char* )message + build::winmes_message ) != WM_INPUT )
		{
			return;
		}
		RAWINPUT raw;
		UINT     size = sizeof raw;
		auto     data = ( HRAWINPUT ) * ( LPARAM* )( ( char* )message + build::winmes_lparam );
		if ( GetRawInputData( data, RID_INPUT, &raw, &size, sizeof( RAWINPUTHEADER ) ) != ( UINT )-1 && raw.header.dwType == RIM_TYPEMOUSE && !( raw.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE ) )
		{
			mouse_x += raw.data.mouse.lLastX;
			mouse_y += raw.data.mouse.lLastY;
		}
	}

	void filter( void*, void* message, void* )
	{
		auto      records = *( build::input_record** )( ( char* )message + build::setinput_records );
		uint32_t& count   = *( uint32_t* )( ( char* )message + build::setinput_count );
		uint32_t  kept    = 0;
		for ( uint32_t i = 0; records && i < count; ++i )
		{
			build::input_record& record = records[i];
			bool                 drop   = false;
			if ( record.code < 256 && record.device && ( !strcmp( record.device, "keyboard" ) || !strcmp( record.device, "mouse" ) ) )
			{
				bool down         = !( record.flags & build::record_released );
				bool first        = down && !held[record.code]; // the keyboard repeats a key that is held
				held[record.code] = down;
				bool menu         = mk::menu_key( ( int )record.code, down, first );
				if ( first )
				{
					// the repeats and the release go where the press went, or the key would stick in the game
					dropped[record.code] = menu || captured[record.code];
					pressed[record.code] |= menu ? 0 : ~0u;
				}
				drop = dropped[record.code];
				dropped[record.code] &= down;
			}
			if ( !drop )
			{
				records[kept++] = record;
			}
		}
		count = kept;
	}
} // namespace

void mk::input_init()
{
	on_message( "i_proxy", "proxy", "setinput", GTM_BEFORE, filter, nullptr );
	on_message( "i_input", "input", "winmes", GTM_BEFORE, raw_mouse, nullptr );
}

void mk::mouse_delta( int* dx, int* dy )
{
	int mod     = mod_calling( __builtin_return_address( 0 ) );
	*dx         = mouse_x - seen_x[mod];
	*dy         = mouse_y - seen_y[mod];
	seen_x[mod] = mouse_x;
	seen_y[mod] = mouse_y;
}

void mk::mouse_move( int dx, int dy )
{
	mouse_x += dx;
	mouse_y += dy;
}

int mk::key_down( int vk )
{
	return vk >= 0 && vk < 256 && held[vk];
}

int mk::key_pressed( int vk )
{
	uint32_t bit = 1u << mod_calling( __builtin_return_address( 0 ) );
	if ( vk < 0 || vk >= 256 || !( pressed[vk] & bit ) )
	{
		return 0;
	}
	pressed[vk] &= ~bit;
	return 1;
}

void mk::capture_key( int vk, int on )
{
	uint32_t bit = 1u << mod_calling( __builtin_return_address( 0 ) );
	if ( vk >= 0 && vk < 256 )
	{
		captured[vk] = on ? captured[vk] | bit : captured[vk] & ~bit;
	}
}

// Gives back every key a mod hides.
void mk::input_forget( int mod )
{
	for ( uint32_t& mask : captured )
	{
		mask &= ~( 1u << mod );
	}
}

// The name on the player's own keyboard layout.
void mk::key_name( int vk, char* out, size_t size )
{
	static constexpr struct
	{
		int         vk;
		const char* name;
	} names[] = {
		{ 0, "none" },
		{ VK_LBUTTON, "Left mouse button" },
		{ VK_RBUTTON, "Right mouse button" },
		{ VK_MBUTTON, "Middle mouse button" },
		{ VK_XBUTTON1, "Mouse button 4" },
		{ VK_XBUTTON2, "Mouse button 5" },
		{ VK_SPACE, "Space" },
		{ VK_SHIFT, "Shift" },
		{ VK_CONTROL, "Ctrl" },
		{ VK_MENU, "Alt" },
		{ VK_RETURN, "Enter" },
		{ VK_ESCAPE, "Esc" },
		{ VK_TAB, "Tab" },
		{ VK_BACK, "Backspace" },
		{ VK_CAPITAL, "Caps Lock" },
		{ VK_PAUSE, "Pause" },
		{ VK_UP, "Up" },
		{ VK_DOWN, "Down" },
		{ VK_LEFT, "Left" },
		{ VK_RIGHT, "Right" },
		{ VK_INSERT, "Insert" },
		{ VK_DELETE, "Delete" },
		{ VK_HOME, "Home" },
		{ VK_END, "End" },
		{ VK_PRIOR, "Page Up" },
		{ VK_NEXT, "Page Down" },
	};
	for ( auto& key : names )
	{
		if ( key.vk == vk )
		{
			snprintf( out, size, "%s", key.name );
			return;
		}
	}
	UINT character = MapVirtualKeyA( ( UINT )vk, MAPVK_VK_TO_CHAR ) & 0x7fff;
	if ( vk >= VK_F1 && vk <= VK_F24 )
	{
		snprintf( out, size, "F%d", vk - VK_F1 + 1 );
	}
	else if ( vk >= VK_NUMPAD0 && vk <= VK_DIVIDE )
	{
		snprintf( out, size, "Num %c", "0123456789*+ -./"[vk - VK_NUMPAD0] );
	}
	else if ( character > ' ' && character < 127 )
	{
		snprintf( out, size, "%c", ( char )character );
	}
	else
	{
		snprintf( out, size, "key %d", vk );
	}
}

// Feeds a key or mouse button to the engine's own input code, as if the window had received it.
void mk::send_key( int vk, int down )
{
	void* input = find( "i_input", "input" );
	char* lib   = ( char* )module( "basic_input" );
	if ( !input || !lib )
	{
		return;
	}
#ifndef _WIN64
	// its functions take registers of their own, so the record goes to i_proxy as i_input would send it
	const bool           button    = vk == VK_LBUTTON || vk == VK_RBUTTON || vk == VK_MBUTTON || vk == VK_XBUTTON1 || vk == VK_XBUTTON2;
	const uint32_t       held_with = ( held[VK_SHIFT] ? 0x10000u : 0 ) | ( held[VK_CONTROL] ? 0x20000u : 0 ) | ( held[VK_MENU] ? 0x40000u : 0 );
	build::input_record  record    = { ( uint32_t )vk, held_with | ( down ? 0 : build::record_released ), down ? -1.0f : 1.0f, 0, button ? "mouse" : "keyboard" };
	build::input_message message   = { lib + build::input_message_vtable, "setinput", 0, &record, 1 };
	if ( void* proxy = find( "i_proxy", "proxy" ) )
	{
		( *( void( ENGINE*** )( void*, void* ) )proxy )[build::object_vt_send / sizeof( void* )]( proxy, &message );
	}
#else
	if ( vk == VK_LBUTTON || vk == VK_RBUTTON || vk == VK_MBUTTON || vk == VK_XBUTTON1 || vk == VK_XBUTTON2 )
	{
		( ( void ( * )( void*, uint32_t, bool ) )( lib + build::input_button ) )( input, ( uint32_t )vk, down != 0 );
	}
	else
	{
		// bit 24 (extended key) skips the scan code lookup for the numeric keypad
		( ( void ( * )( void*, uint32_t, bool, uint32_t ) )( lib + build::input_key ) )( input, ( uint32_t )vk, down != 0, 1u << 24 );
	}
#endif
}
