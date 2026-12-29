// The loader's own code for tools/gtmap, as a C interface.
#include "../../loader/code.h"
#include "../../loader/locate.h"

#include <string>

extern "C"
{
	code::library* lib_open( const uint8_t* file, size_t size )
	{
		auto lib = new code::library;
		return code::read( { file, file + size }, *lib ) ? lib : nullptr;
	}

	size_t lib_image( const code::library* lib, const void** out )
	{
		*out = lib->image.data();
		return lib->image.size();
	}

	size_t lib_all( const code::library* lib, const void** out )
	{
		*out = lib->all.data();
		return lib->all.size();
	}

	size_t lib_functions( const code::library* lib, const void** out )
	{
		*out = lib->functions.data();
		return lib->functions.size();
	}

	void lib_find( const code::library* lib, const uint16_t* const* tokens, const uint32_t* sizes, uint32_t count, int* function, float* like, float* second )
	{
		std::vector<code::tokens> wanted;
		for ( uint32_t i = 0; i < count; ++i )
		{
			wanted.push_back( { tokens[i], sizes[i] } );
		}
		for ( const code::match& m : code::find( *lib, wanted ) )
		{
			*function++ = m.function;
			*like++     = m.likeness;
			*second++   = m.second;
		}
	}

	// A line for each place: name, number in the map, number here, found, votes, votes against. An error starts with "error".
	const char* engine_find( const void* map, size_t size, const char* folder )
	{
		static std::string   out;
		const locate::answer engine = locate::run( map, size, folder );
		locate::forget();
		out = engine.error.empty() ? "" : "error " + engine.error;
		for ( const locate::place& p : engine.places )
		{
			out += std::string( p.name );
			for ( int64_t v : { ( int64_t )p.reference, ( int64_t )p.value, ( int64_t )p.found, ( int64_t )p.votes, ( int64_t )p.against } )
			{
				out += ' ' + std::to_string( v );
			}
			out += '\n';
		}
		return out.c_str();
	}
}
