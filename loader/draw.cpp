// 2D drawing with the game's own font and line objects. It works only while the engine renders a frame.
#include "build.h"
#include "modkit.h"

namespace
{
	template <typename F>
	F slot( void* object, uintptr_t offset )
	{
		return ( *( F** )object )[offset / sizeof( void* )];
	}

	// the font keeps the matrix that maps screen pixels to the view: 2 / width and -2 / height
	float* matrix( void* font )
	{
		return slot<float* ( * )( void* )>( font, build::font_vt_matrix )( font );
	}
} // namespace

void mk::draw_size( int* width, int* height )
{
	void*  font = find( "i_simplefont", "simplefont" );
	float* m    = font ? matrix( font ) : nullptr;
	*width      = m && m[0] > 0 ? ( int )( 2.0f / m[0] + 0.5f ) : 0;
	*height     = m && m[5] < 0 ? ( int )( -2.0f / m[5] + 0.5f ) : 0;
}

void mk::draw_text( int x, int y, uint32_t argb, const char* text )
{
	void* font = find( "i_simplefont", "simplefont" );
	if ( !font || !text || !*text )
	{
		return;
	}
	slot<void ( * )( void*, uint32_t, int )>( font, build::font_vt_color )( font, argb, 0 );
	slot<void ( * )( void*, uint32_t )>( font, build::font_vt_align )( font, 0 );
	uint32_t face = slot<uint32_t ( * )( void*, const char* )>( font, build::font_vt_face )( font, build::font_face );
	slot<void ( * )( void*, uint32_t )>( font, build::font_vt_select )( font, face );
	slot<void ( * )( void*, int, int, const char*, float, uint8_t, float, char )>( font, build::font_vt_text )( font, x, y, text, 0, 1, 1.0f, 0 );
	slot<void ( * )( void* )>( font, build::font_vt_flush )( font );
}

void mk::draw_line( float x0, float y0, float x1, float y1, float width, uint32_t argb )
{
	void* font  = find( "i_simplefont", "simplefont" );
	void* lines = find( "i_lines2d", "lines2d" );
	if ( !font || !lines )
	{
		return;
	}
	float a[4] = { x0, y0, 0, 0 }, b[4] = { x1, y1, 0, 0 };
	slot<void ( * )( void*, float* )>( lines, build::lines_vt_matrix )( lines, matrix( font ) );
	slot<void ( * )( void*, uint32_t, uint32_t, float )>( lines, build::lines_vt_begin )( lines, 0, argb, width );
	slot<void ( * )( void*, float*, float* )>( lines, build::lines_vt_line )( lines, a, b );
	slot<void ( * )( void*, uint32_t )>( lines, build::lines_vt_end )( lines, 0 );
}
