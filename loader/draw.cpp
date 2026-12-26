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

static int last_width, last_height;

void mk::draw_size( int* width, int* height )
{
	void*  font = find( "i_simplefont", "simplefont" );
	float* m    = font ? matrix( font ) : nullptr;
	*width      = m && m[0] > 0 ? ( int )( 2.0f / m[0] + 0.5f ) : 0;
	*height     = m && m[5] < 0 ? ( int )( -2.0f / m[5] + 0.5f ) : 0;
	last_width  = *width;
	last_height = *height;
}

// The size of the last frame, for code that runs outside of one.
void mk::draw_size_last( int* width, int* height )
{
	*width  = last_width;
	*height = last_height;
}

void mk::draw_rect( float x, float y, float width, float height, uint32_t argb )
{
	const float rect[4] = { x, y, width, height };
	draw_rects( &rect, 1, argb );
}

void mk::draw_rects( const float ( *rects )[4], int count, uint32_t argb )
{
	void* font  = find( "i_simplefont", "simplefont" );
	void* lines = find( "i_lines2d", "lines2d" );
	if ( !font || !lines )
	{
		return;
	}
	slot<void ( * )( void*, float* )>( lines, build::lines_vt_matrix )( lines, matrix( font ) );
	slot<void ( * )( void*, uint32_t, uint32_t, float )>( lines, build::lines_vt_begin )( lines, 0, 0, 1.0f ); // no outline
	slot<void ( * )( void*, uint32_t )>( lines, build::lines_vt_fill )( lines, argb );
	for ( int i = 0; i < count; ++i )
	{
		float x = rects[i][0], y = rects[i][1], right = x + rects[i][2], bottom = y + rects[i][3];
		float points[4][4] = { { x, y }, { right, y }, { right, bottom }, { x, bottom } };
		slot<void ( * )( void*, float ( * )[4], uint32_t )>( lines, build::lines_vt_shape )( lines, points, 4 );
	}
	slot<void ( * )( void*, uint32_t )>( lines, build::lines_vt_end )( lines, 0 );
}

void mk::draw_text( int x, int y, uint32_t argb, const char* text )
{
	draw_string( ( float )x, ( float )y, 0, argb, text );
}

// Selects the face whose letters are nearest to size and returns the scale that makes up the rest.
static float face( void* font, float size )
{
	const char* name   = size <= 0 ? build::font_face : size < 17 ? "micro"
	                                                              : "regular";
	float       height = size < 17 ? 15.0f : 25.0f;
	uint32_t    index  = slot<uint32_t ( * )( void*, const char* )>( font, build::font_vt_face )( font, name );
	slot<void ( * )( void*, uint32_t )>( font, build::font_vt_select )( font, index );
	return size <= 0 ? 1 : size / height;
}

float mk::text_width( float size, const char* text )
{
	void* font = find( "i_simplefont", "simplefont" );
	if ( !font || !text || !*text )
	{
		return 0;
	}
	int extent[4] = {};
	slot<void ( * )( void*, int*, const char*, float, float, uint32_t, uint8_t )>( font, build::font_vt_measure )( font, extent, text, face( font, size ), 1.0f, ~0u, 1 );
	return ( float )extent[2];
}

void mk::draw_string( float x, float y, float size, uint32_t argb, const char* text )
{
	void* font = find( "i_simplefont", "simplefont" );
	if ( !font || !text || !*text )
	{
		return;
	}
	slot<void ( * )( void*, uint32_t, int )>( font, build::font_vt_color )( font, argb, 0 );
	slot<void ( * )( void*, uint32_t )>( font, build::font_vt_align )( font, 0 );
	float scale = face( font, size );
	slot<void ( * )( void*, int, int, const char*, float, uint8_t, float, char )>( font, build::font_vt_text )( font, ( int )x, ( int )y, text, scale, 1, 1.0f, 0 );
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
