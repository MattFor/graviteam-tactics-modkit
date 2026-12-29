#include "locate.h"
#include "code.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <map>
#include <utility>

namespace locate
{
	namespace
	{
		// the map, in this order. tools/gtmap writes it
		struct header
		{
			char     magic[8];
			uint32_t libraries, functions, places, witnesses, tokens, unused;
		};
		struct library
		{
			char     name[16];
			uint32_t stamp, size;
		};
		struct function
		{
			uint32_t first, count; // tokens
			uint32_t library;
		};
		struct entry
		{
			char     name[32];
			uint32_t reference, first, count; // witnesses
		};
		struct witness
		{
			uint16_t function;
			uint16_t kind;
			uint32_t at;  // the instruction in the function, or as the kind says
			int32_t  add; // from the number that it holds to the place
		};
		enum : uint16_t
		{
			by_disp = 1,
			by_imm,
			by_start, // the function itself
			by_site,  // the instruction itself
			by_slot,  // where the function is in the class table that is the place number at
			by_same,  // the instruction is still there, and the number is a part of it
			by_type,  // the table of the class whose type name has the hash at; function is the library
		};

		std::map<std::string, code::library> libraries;

		std::vector<uint8_t> bytes( const std::string& path, size_t most )
		{
			std::vector<uint8_t> out;
			if ( FILE* f = fopen( path.c_str(), "rb" ) )
			{
				fseek( f, 0, SEEK_END );
				const long size = ftell( f );
				fseek( f, 0, SEEK_SET );
				out.resize( std::min<size_t>( size > 0 ? ( size_t )size : 0, most ) );
				out.resize( fread( out.data(), 1, out.size(), f ) );
				fclose( f );
			}
			return out;
		}

		template <typename T>
		T number( const std::vector<uint8_t>& from, uint64_t at )
		{
			T v = 0;
			if ( at < from.size() && from.size() - at >= sizeof v )
			{
				memcpy( &v, &from[at], sizeof v );
			}
			return v;
		}

		// A pointer in the image as an offset in it, 0 for none.
		uint32_t pointer( const std::vector<uint8_t>& image, uint64_t at )
		{
			const uint64_t p = number<uint64_t>( image, at ) - number<uint64_t>( image, number<uint32_t>( image, 0x3c ) + 0x30 );
			return p < image.size() ? ( uint32_t )p : 0;
		}

		// The table of virtual functions of a class, from the type information that the compiler left.
		uint32_t table_of( const std::vector<uint8_t>& image, uint32_t hash )
		{
			uint32_t type = 0, locator = 0;
			for ( size_t at = 16; at + 8 < image.size() && !type; at += 8 )
			{
				if ( !memcmp( &image[at], ".?A", 3 ) )
				{
					uint32_t sum = 0x811c9dc5;
					for ( size_t c = at; c < image.size() && image[c]; ++c )
					{
						sum = ( sum ^ image[c] ) * 0x01000193;
					}
					type = sum == hash ? ( uint32_t )at - 16 : 0;
				}
			}
			for ( uint64_t at = 0; type && at + 24 <= image.size() && !locator; at += 4 )
			{
				const bool is = number<uint32_t>( image, at + 12 ) == type && number<uint32_t>( image, at + 20 ) == at && number<uint32_t>( image, at + 4 ) == 0;
				locator       = is ? ( uint32_t )at : 0;
			}
			for ( uint64_t at = 0; locator && at + 16 <= image.size(); at += 8 )
			{
				if ( pointer( image, at ) == locator )
				{
					return ( uint32_t )at + 8;
				}
			}
			return 0;
		}
	} // namespace

	const place* answer::find( const char* name ) const
	{
		for ( const place& p : places )
		{
			if ( !strcmp( p.name, name ) )
			{
				return &p;
			}
		}
		return nullptr;
	}

	void forget()
	{
		libraries.clear();
	}

	answer run( const void* map, size_t size, const std::string& folder )
	{
		answer      out;
		const auto& h      = *( const header* )map;
		auto        libs   = ( const library* )( &h + 1 );
		auto        fns    = ( const function* )( libs + h.libraries );
		auto        list   = ( const entry* )( fns + h.functions );
		auto        wits   = ( const witness* )( list + h.places );
		auto        tokens = ( const uint16_t* )( wits + h.witnesses );
		if ( size < sizeof h || memcmp( h.magic, "GTMAP1\0", 8 ) || ( const char* )( tokens + h.tokens ) != ( const char* )map + size )
		{
			out.error = "the map of the engine is broken";
			return out;
		}

		for ( uint32_t p = 0; p < h.places; ++p )
		{
			place is{ {}, list[p].reference, list[p].reference, 0, 0, true };
			memcpy( is.name, list[p].name, sizeof list[p].name );
			out.places.push_back( is );
		}
		for ( uint32_t l = 0; l < h.libraries && out.reference; ++l )
		{
			const auto     start = bytes( folder + "/" + libs[l].name + ".codelib", 4096 );
			const uint32_t pe    = number<uint32_t>( start, 0x3c );
			out.reference        = number<uint32_t>( start, pe + 8 ) == libs[l].stamp && number<uint32_t>( start, pe + 0x50 ) == libs[l].size;
		}
		if ( out.reference )
		{
			return out;
		}

		std::vector<code::match>          found( h.functions );
		std::vector<const code::library*> code;
		for ( uint32_t l = 0; l < h.libraries; ++l )
		{
			code::library& lib = libraries[libs[l].name];
			if ( lib.all.empty() && !code::read( bytes( folder + "/" + libs[l].name + ".codelib", ~size_t( 0 ) ), lib ) )
			{
				out.places.clear();
				out.error = std::string( libs[l].name ) + ".codelib cannot be read";
				return out;
			}
			code.push_back( &lib );
			std::vector<code::tokens> wanted;
			std::vector<uint32_t>     which;
			for ( uint32_t f = 0; f < h.functions; ++f )
			{
				if ( fns[f].library == l )
				{
					wanted.push_back( { tokens + fns[f].first, fns[f].count } );
					which.push_back( f );
				}
			}
			auto matches = code::find( lib, wanted );
			for ( size_t w = 0; w < which.size(); ++w )
			{
				found[which[w]] = std::move( matches[w] );
			}
		}

		// What a witness says, or -1.
		auto ask = [&]( const witness& w, const entry& e ) -> int64_t {
			if ( w.kind == by_type )
			{
				const uint32_t table = table_of( code[w.function]->image, w.at );
				return table ? table : -1;
			}
			const code::match&   m   = found[w.function];
			const code::library& lib = *code[fns[w.function].library];
			// half of it is new, or another function is as like: it can be the wrong one
			if ( m.function < 0 || m.likeness < 0.5f || m.second > m.likeness - 0.05f )
			{
				return -1;
			}
			if ( w.kind == by_start || w.kind == by_slot )
			{
				const uint32_t start = lib.all[lib.functions[( size_t )m.function].first].place;
				if ( m.likeness < 0.7f || w.kind == by_start )
				{
					return m.likeness < 0.7f ? -1 : start;
				}
				const place& table = out.places[w.at];
				for ( uint32_t s = 0; table.found; s += 8 )
				{
					const uint32_t p = pointer( lib.image, table.value + s );
					if ( p == start || !p )
					{
						return p ? ( int64_t )s + w.add : -1;
					}
				}
				return -1;
			}
			// at least three of the six instructions around it are where they were
			const uint32_t p      = m.partner[w.at];
			int            beside = 0;
			for ( int64_t d = -3; d <= 3; ++d )
			{
				const int64_t n = w.at + d;
				beside += d && n >= 0 && n < ( int64_t )m.partner.size() && m.partner[( size_t )n] == p + d;
			}
			if ( p == ~0u || beside < 3 )
			{
				return -1;
			}
			const code::instruction& i = lib.all[p];
			return w.add + ( w.kind == by_same ? e.reference : w.kind == by_site ? i.place
			                                           : w.kind == by_disp       ? code::disp( lib, i )
			                                                                     : code::imm( lib, i ) );
		};
		for ( uint32_t p = 0; p < h.places; ++p )
		{
			const entry&                         e  = list[p];
			place&                               is = out.places[p];
			std::vector<std::pair<int64_t, int>> votes;
			int                                  all = 0;
			for ( uint32_t w = e.first; w < e.first + e.count; ++w )
			{
				const int64_t says = ask( wits[w], e );
				if ( says < 0 )
				{
					continue;
				}
				auto same = std::find_if( votes.begin(), votes.end(), [&]( const auto& v ) { return v.first == says; } );
				if ( same == votes.end() )
				{
					same = votes.insert( same, { says, 0 } );
				}
				++all;
				if ( ++same->second > is.votes )
				{
					is.votes = same->second;
					is.value = ( uint32_t )says;
				}
			}
			is.against = all - is.votes;
			is.found   = is.votes && is.votes >= 2 * is.against;
		}
		return out;
	}
} // namespace locate
