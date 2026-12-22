// Keys and mouse buttons: what a mod reads and what the game is allowed to see.
// The filter sits on i_proxy, where every key and button arrives as a record before the game maps it to a control.
#include "build.h"
#include "modkit.h"

#include <cstring>

namespace
{
	bool held[256];     // as the engine reports them
	bool captured[256]; // hidden from the game
	bool dropped[256];  // the press was hidden, so the release must be too
	bool pressed[256];  // went down since key_pressed asked last
	int  mouse_x, mouse_y;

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
				bool down = !( record.flags & build::record_released );
				pressed[record.code] |= down && !held[record.code]; // the keyboard repeats a key that is held
				held[record.code]    = down;
				drop                 = down ? captured[record.code] : dropped[record.code];
				dropped[record.code] = down && drop;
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
	*dx     = mouse_x;
	*dy     = mouse_y;
	mouse_x = mouse_y = 0;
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
	bool was = vk >= 0 && vk < 256 && pressed[vk];
	if ( was )
	{
		pressed[vk] = false;
	}
	return was;
}

void mk::capture_key( int vk, int on )
{
	if ( vk >= 0 && vk < 256 )
	{
		captured[vk] = on != 0;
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
	if ( vk == VK_LBUTTON || vk == VK_RBUTTON || vk == VK_MBUTTON || vk == VK_XBUTTON1 || vk == VK_XBUTTON2 )
	{
		( ( void ( * )( void*, uint32_t, bool ) )( lib + build::input_button ) )( input, ( uint32_t )vk, down != 0 );
	}
	else
	{
		// bit 24 (extended key) skips the scan code lookup for the numeric keypad
		( ( void ( * )( void*, uint32_t, bool, uint32_t ) )( lib + build::input_key ) )( input, ( uint32_t )vk, down != 0, 1u << 24 );
	}
}
