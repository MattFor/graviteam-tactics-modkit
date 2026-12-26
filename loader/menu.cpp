// The options menu that every mod shares: one page for each mod, with toggles, numbers, choices, keys and actions.
// The values live in the mod; the loader reads them from <mod>.ini, shows them, changes them and writes them back.
#include "modkit.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace
{
	struct page
	{
		char          title[48];
		char          file[MAX_PATH];
		gtm_option*   options;
		int           count;
		gtm_option_fn changed;
		void*         user;
		int           mod;
		int           row, first; // the selected row, and the first one on the screen
	};

	const int  most_rows = 128;
	page       pages[mk::max_mods];
	int        page_count;
	int        current;
	bool       open;
	bool       binding; // the next key goes to the selected row
	bool       typing;  // the keys write into the selected row
	float      opener = VK_INSERT;
	gtm_option own[]  = {
		{ GTM_KEY, "keys", "menu", "Open this menu", &opener, 0, 0, 0, nullptr },
	};

	// where render() put the page, for the mouse
	struct
	{
		float x, y, width, row, tabs, tab[mk::max_mods + 1];
		int   shown;
	} box;

	bool selectable( const gtm_option& o )
	{
		return o.kind != GTM_HEADING && *o.label;
	}

	char* typed( const gtm_option& o )
	{
		return ( char* )o.choices;
	}

	void save( const page& p, const gtm_option& o )
	{
		if ( o.key && ( o.value || o.kind == GTM_TEXT ) )
		{
			char number[32];
			snprintf( number, sizeof number, "%g", o.kind == GTM_TEXT ? 0.0 : ( double )*o.value );
			const char* text = o.kind == GTM_TEXT ? typed( o ) : number;
			if ( !WritePrivateProfileStringA( o.section, o.key, text, p.file ) )
			{
				mk::log( "cannot write %s: error %lu", p.file, GetLastError() );
			}
		}
	}

	void changed( page& p, int row )
	{
		save( p, p.options[row] );
		if ( p.changed )
		{
			struct arguments
			{
				page* p;
				int   row;
			} a{ &p, row };
			mk::guarded( p.mod, []( void* q ) {
				auto a = ( arguments* )q;
				a->p->changed( a->row, a->p->user ); }, &a );
		}
	}

	int choices( const gtm_option& o )
	{
		int n = 0;
		while ( o.choices && o.choices[n] )
		{
			++n;
		}
		return n;
	}

	// Left, right or Enter on the selected row. step 0 is Enter.
	void change( page& p, int step )
	{
		gtm_option& o = p.options[p.row];
		switch ( o.kind )
		{
			case GTM_TOGGLE:
				*o.value = *o.value == 0;
				break;
			case GTM_NUMBER:
				if ( !step )
				{
					return;
				}
				// on the grid of the steps, so that no rounding adds up
				*o.value = std::clamp( roundf( *o.value / o.step + ( float )step ) * o.step, o.low, o.high );
				break;
			case GTM_CHOICE:
				if ( int n = choices( o ) )
				{
					*o.value = ( float )( ( ( int )*o.value + ( step ? step : 1 ) + n ) % n );
				}
				break;
			case GTM_KEY:
				binding = !step;
				return;
			case GTM_TEXT:
				typing = !step;
				return;
			case GTM_ACTION:
				if ( step )
				{
					return;
				}
				break;
			default:
				return;
		}
		changed( p, p.row );
	}

	void move( page& p, int step )
	{
		for ( int i = 0; i < p.count; ++i )
		{
			int next = p.row + step;
			p.row    = next < 0 ? p.count - 1 : next >= p.count ? 0
			                                                    : next;
			if ( selectable( p.options[p.row] ) )
			{
				return;
			}
		}
	}

	// The rows with a label, in their order on the screen. Returns how many.
	int filled( const page& p, int* rows )
	{
		int n = 0;
		for ( int i = 0; i < p.count && n < most_rows; ++i )
		{
			if ( *p.options[i].label )
			{
				rows[n++] = i;
			}
		}
		return n;
	}

	// Writes one key into the selected row.
	void type( page& p, int vk )
	{
		char*  text = typed( p.options[p.row] );
		size_t used = strlen( text ), room = ( size_t )p.options[p.row].high;
		BYTE   keys[256] = {};
		WCHAR  out[4];
		if ( vk == VK_BACK )
		{
			text[used ? used - 1 : 0] = 0;
			return;
		}
		for ( int held : { VK_SHIFT, VK_CONTROL, VK_MENU } )
		{
			keys[held] = mk::key_down( held ) ? 0x80 : 0;
		}
		keys[VK_CAPITAL] = ( BYTE )( GetKeyState( VK_CAPITAL ) & 1 );
		int n            = ToUnicode( ( UINT )vk, MapVirtualKeyA( ( UINT )vk, MAPVK_VK_TO_VSC ), keys, out, 4, 0 );
		if ( n == 1 && out[0] >= ' ' && out[0] <= '~' && used + 1 < room )
		{
			text[used]     = ( char )out[0];
			text[used + 1] = 0;
		}
	}

	void turn( int step )
	{
		do
		{
			current = ( current + step + page_count ) % page_count;
		} while ( mk::mod_off( pages[current].mod ) );
	}

	bool mouse( float* x, float* y )
	{
		HWND  window = GetActiveWindow();
		POINT at;
		RECT  area;
		int   w, h;
		mk::draw_size_last( &w, &h );
		if ( !window || !GetCursorPos( &at ) || !ScreenToClient( window, &at ) || !GetClientRect( window, &area ) || !area.right || !area.bottom )
		{
			return false;
		}
		*x = ( float )at.x * ( float )w / ( float )area.right;
		*y = ( float )at.y * ( float )h / ( float )area.bottom;
		return true;
	}

	void click()
	{
		float x, y;
		page& p = pages[current];
		if ( !mouse( &x, &y ) || x < box.x || x > box.x + box.width )
		{
			return;
		}
		for ( int i = 0; y >= box.tabs && y < box.y && i < page_count; ++i )
		{
			if ( x >= box.tab[i] && x < box.tab[i + 1] && !mk::mod_off( pages[i].mod ) )
			{
				current = i;
			}
		}
		int rows[most_rows], line = ( int )floorf( ( y - box.y ) / box.row );
		int count = filled( p, rows );
		if ( y < box.y || line >= box.shown || p.first + line >= count || !selectable( p.options[rows[p.first + line]] ) )
		{
			return;
		}
		int row   = rows[p.first + line];
		p.row     = row;
		int  kind = p.options[row].kind;
		bool left = x < box.x + box.width * 0.75f;
		change( p, kind == GTM_NUMBER || kind == GTM_CHOICE ? ( left ? -1 : 1 ) : 0 );
	}

	void value_text( const gtm_option& o, char* text, size_t size )
	{
		*text = 0;
		switch ( o.kind )
		{
			case GTM_TOGGLE:
				snprintf( text, size, "%s", *o.value != 0 ? "on" : "off" );
				break;
			case GTM_NUMBER:
				snprintf( text, size, "%g", ( double )*o.value );
				break;
			case GTM_CHOICE:
				snprintf( text, size, "%s", o.choices[std::clamp( ( int )*o.value, 0, choices( o ) - 1 )] );
				break;
			case GTM_KEY:
				mk::key_name( ( int )*o.value, text, size );
				break;
			case GTM_TEXT:
				snprintf( text, size, "%s", typed( o ) );
				for ( char* c = text; *c && o.low == 1; ++c )
				{
					*c = '*';
				}
				break;
		}
	}

	void render( void*, void*, void* )
	{
		int w, h;
		mk::draw_size( &w, &h );
		if ( !open || !h )
		{
			return;
		}
		if ( mk::mod_off( pages[current].mod ) )
		{
			turn( 1 );
		}
		page&          p     = pages[current];
		const uint32_t white = 0xffe6e6dc, dim = 0xffa0a096, green = 0xff8fae4a, red = 0xffe0664f;
		const float    s = ( float )h / 1080, size = 20 * s, pad = 14 * s;
		int            rows[most_rows], count = filled( p, rows ), line = 0;
		if ( !*p.options[p.row].label )
		{
			typing = binding = false; // the mod took the selected row away
			move( p, 1 );
		}
		while ( line < count - 1 && rows[line] != p.row )
		{
			++line;
		}
		box.row      = 28 * s;
		box.width    = 620 * s;
		box.shown    = std::min( count, 26 );
		p.first      = std::max( { std::min( { p.first, line, count - box.shown } ), line - box.shown + 1, 0 } );
		float height = box.row * ( ( float )box.shown + 2.6f );
		box.x        = ( ( float )w - box.width ) / 2;
		box.tabs     = ( ( float )h - height ) / 2;
		box.y        = box.tabs + box.row * 1.5f;
		mk::draw_rect( box.x, box.tabs, box.width, height, 0xe0181a16 );
		mk::draw_rect( box.x, box.tabs, box.width, box.row * 1.2f, 0xff262a22 );
		float x = box.x;
		for ( int i = 0; i < page_count; ++i )
		{
			float wide = mk::text_width( size, pages[i].title ) + 2 * pad;
			box.tab[i] = x;
			if ( i == current )
			{
				mk::draw_rect( x, box.tabs, wide, box.row * 1.2f, 0xff5a7030 );
			}
			mk::draw_string( x + pad, box.tabs + box.row * 0.25f, size, mk::mod_off( pages[i].mod ) ? red : i == current ? white
			                                                                                                             : dim,
			                 pages[i].title );
			x += wide;
			box.tab[i + 1] = x;
		}
		for ( int at = p.first; at < p.first + box.shown; ++at )
		{
			int               i = rows[at];
			const gtm_option& o = p.options[i];
			float             y = box.y + box.row * ( float )( at - p.first );
			if ( o.kind == GTM_HEADING )
			{
				mk::draw_string( box.x + pad, y + box.row * 0.15f, size, green, o.label );
				continue;
			}
			if ( i == p.row )
			{
				mk::draw_rect( box.x, y, box.width, box.row, 0xff3a4030 );
			}
			char     text[96];
			uint32_t colour = white;
			value_text( o, text, sizeof text - 1 );
			if ( typing && i == p.row )
			{
				strcat( text, "_" );
				colour = green;
			}
			if ( binding && i == p.row )
			{
				strcpy( text, "press a key" );
				colour = green;
			}
			else if ( o.kind == GTM_TOGGLE && *o.value == 0 )
			{
				colour = dim;
			}
			for ( int k = 0; o.kind == GTM_KEY && *o.value != 0 && k < p.count; ++k )
			{
				colour = k != i && p.options[k].kind == GTM_KEY && *p.options[k].value == *o.value ? red : colour; // two functions on one key
			}
			mk::draw_string( box.x + pad, y + box.row * 0.15f, size, white, o.label );
			mk::draw_string( box.x + box.width - pad - mk::text_width( size, text ), y + box.row * 0.15f, size, colour, text );
		}
		const char* hint = typing ? "Type the text   Enter: done" : binding ? "Esc: keep the old key   Delete: no key"
		                                                                    : "Arrows: choose and change   Enter: set   Tab: next page   Esc: close";
		mk::draw_string( box.x + pad, box.tabs + height - box.row * 0.9f, size * 0.85f, dim, hint );
	}
} // namespace

bool mk::menu_open()
{
	return open;
}

// A key as it arrives. True when the menu takes it, so that neither the game nor a mod sees it.
bool mk::menu_key( int vk, bool down, bool first )
{
	if ( !open )
	{
		if ( first && vk == ( int )opener && page_count )
		{
			menu_show( nullptr );
			return true;
		}
		return false;
	}
	page& p = pages[current];
	if ( !down )
	{
		return true;
	}
	if ( typing )
	{
		if ( vk == VK_RETURN || vk == VK_ESCAPE || vk == VK_TAB || vk == VK_LBUTTON )
		{
			typing = !first;
			first ? changed( p, p.row ) : ( void )0;
		}
		else
		{
			type( p, vk );
		}
		return true;
	}
	if ( binding )
	{
		if ( first )
		{
			binding = false;
			// the key that opens this menu must not be one that works in it, nor none
			bool stuck = p.options[p.row].value == &opener && ( vk == VK_DELETE || vk == VK_RETURN || vk == VK_TAB || vk == VK_LBUTTON || ( vk >= VK_LEFT && vk <= VK_DOWN ) );
			if ( vk != VK_ESCAPE && !stuck )
			{
				*p.options[p.row].value = vk == VK_DELETE ? 0 : ( float )vk;
				changed( p, p.row );
			}
		}
		return true;
	}
	if ( vk == VK_ESCAPE || vk == ( int )opener )
	{
		open = !first;
	}
	else if ( vk == VK_UP || vk == VK_DOWN )
	{
		move( p, vk == VK_UP ? -1 : 1 ); // a held arrow repeats
	}
	else if ( vk == VK_LEFT || vk == VK_RIGHT )
	{
		change( p, vk == VK_LEFT ? -1 : 1 );
	}
	else if ( first && vk == VK_RETURN )
	{
		change( p, 0 );
	}
	else if ( first && vk == VK_TAB )
	{
		turn( key_down( VK_SHIFT ) ? -1 : 1 );
	}
	else if ( first && vk == VK_LBUTTON )
	{
		click();
	}
	return true;
}

int mk::menu_add( const char* title, gtm_option* options, int count, gtm_option_fn fn, void* user )
{
	int mod = mod_calling( __builtin_return_address( 0 ) );
	if ( page_count == max_mods || !title || !options || count < 1 || count > most_rows )
	{
		return -1;
	}
	page p = { "", "", options, count, fn, user, mod, 0, 0 };
	snprintf( p.title, sizeof p.title, "%s", title );
	if ( mod )
	{
		snprintf( p.file, sizeof p.file, "%s\\mods\\%s", dir(), mod_name( mod ) );
		strcpy( strrchr( p.file, '.' ), ".ini" );
	}
	else
	{
		snprintf( p.file, sizeof p.file, "%s\\modkit.ini", dir() );
	}
	for ( int i = 0; i < count; ++i )
	{
		gtm_option& o = options[i];
		if ( o.kind == GTM_TEXT && o.choices && o.high > 1 )
		{
			char saved[256];
			if ( o.key && GetPrivateProfileStringA( o.section, o.key, "", saved, sizeof saved, p.file ) )
			{
				snprintf( typed( o ), ( size_t )o.high, "%s", saved );
			}
			continue;
		}
		if ( !o.label || ( o.kind != GTM_HEADING && o.kind != GTM_ACTION && !o.value ) || ( o.kind == GTM_CHOICE && !choices( o ) ) || ( o.kind == GTM_NUMBER && o.step <= 0 ) )
		{
			return -1;
		}
		char  text[32], *end;
		float value;
		if ( !o.key || !o.value || !GetPrivateProfileStringA( o.section, o.key, "", text, sizeof text, p.file ) )
		{
			continue;
		}
		value     = strtof( text, &end );
		bool fits = end != text && std::isfinite( value );
		fits      = fits && ( o.kind != GTM_NUMBER || ( value >= o.low && value <= o.high ) );
		fits      = fits && ( o.kind != GTM_KEY || ( value >= 0 && value < 256 ) );
		fits      = fits && ( o.kind != GTM_CHOICE || ( value >= 0 && value < ( float )choices( o ) ) );
		if ( fits )
		{
			*o.value = value;
		}
		else
		{
			log( "%s: %s=%s is not valid, %g stays", p.file, o.key, text, ( double )*o.value );
		}
	}
	int row = 0;
	while ( row < count - 1 && !selectable( options[row] ) )
	{
		++row;
	}
	p.row = row;
	// the pages are in the order of their titles, and the modkit's own is the last one
	int at = page_count++;
	for ( ; at > 0 && ( !pages[at - 1].mod || ( mod && strcmp( pages[at - 1].title, p.title ) > 0 ) ); --at )
	{
		pages[at] = pages[at - 1];
	}
	pages[at] = p;
	return 0;
}

// Opens the page with this title, or the last one that was open. Opening the page that is on the screen closes it.
void mk::menu_show( const char* title )
{
	int wanted = current;
	for ( int i = 0; title && i < page_count; ++i )
	{
		wanted = strcmp( pages[i].title, title ) ? wanted : i;
	}
	open    = page_count && ( !open || wanted != current );
	current = wanted;
	binding = typing = false;
}

void mk::menu_init()
{
	menu_add( "Modkit", own, ( int )( sizeof own / sizeof *own ), nullptr, nullptr );
	on_message( "i_cursor", "cursor", "render", GTM_AFTER, render, nullptr );
}
