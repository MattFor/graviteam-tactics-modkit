#include "code.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <utility>

namespace code
{
	namespace
	{
		enum : uint8_t
		{
			none   = 0,
			modrm  = 1,
			byte1  = 2,  // a constant of one byte
			word   = 4,  // of two
			full   = 8,  // of four, or two behind a 66 prefix
			jump   = 16, // the constant is a distance
			moffs  = 32, // eight bytes
			broken = 64,
		};

		uint8_t shape( uint8_t op )
		{
			if ( op < 0x40 )
			{
				const uint8_t low = op & 7;
				return low < 4 ? modrm : low == 4 ? byte1
				               : low == 5         ? full
				                                  : broken;
			}
			switch ( op )
			{
				case 0x68:
				case 0xa9:
					return full;
				case 0x69:
				case 0x81:
				case 0xc7:
					return modrm | full;
				case 0x6a:
				case 0xa8:
				case 0xcd:
				case 0xe4:
				case 0xe5:
				case 0xe6:
				case 0xe7:
					return byte1;
				case 0x6b:
				case 0x80:
				case 0x83:
				case 0xc0:
				case 0xc1:
				case 0xc6:
					return modrm | byte1;
				case 0x63:
				case 0xd0:
				case 0xd1:
				case 0xd2:
				case 0xd3:
				case 0xfe:
				case 0xff:
				case 0xf6:
				case 0xf7:
					return modrm;
				case 0xc2:
				case 0xca:
					return word;
				case 0xc8:
					return word | byte1;
				case 0xe8:
				case 0xe9:
					return full | jump;
				case 0xeb:
				case 0xe0:
				case 0xe1:
				case 0xe2:
				case 0xe3:
					return byte1 | jump;
				case 0x60:
				case 0x61:
				case 0x62:
				case 0x82:
				case 0x9a:
				case 0xc4:
				case 0xc5:
				case 0xce:
				case 0xd4:
				case 0xd5:
				case 0xd6:
				case 0xea:
					return broken;
			}
			if ( op >= 0x70 && op < 0x80 )
			{
				return byte1 | jump;
			}
			if ( ( op >= 0x84 && op < 0x90 ) || ( op >= 0xd8 && op < 0xe0 ) )
			{
				return modrm;
			}
			if ( op >= 0xa0 && op < 0xa4 )
			{
				return moffs;
			}
			return op >= 0xb0 && op < 0xb8 ? byte1 : op >= 0xb8 && op < 0xc0 ? full
			                                                                 : none;
		}

		uint8_t shape_0f( uint8_t op )
		{
			switch ( op )
			{
				case 0x05:
				case 0x06:
				case 0x07:
				case 0x08:
				case 0x09:
				case 0x0b:
				case 0x0e:
				case 0x30:
				case 0x31:
				case 0x32:
				case 0x33:
				case 0x34:
				case 0x35:
				case 0x37:
				case 0x77:
				case 0xa0:
				case 0xa1:
				case 0xa2:
				case 0xa8:
				case 0xa9:
				case 0xaa:
					return none;
				case 0x70:
				case 0x71:
				case 0x72:
				case 0x73:
				case 0xa4:
				case 0xac:
				case 0xba:
				case 0xc2:
				case 0xc4:
				case 0xc5:
				case 0xc6:
					return modrm | byte1;
			}
			return op >= 0x80 && op < 0x90 ? full | jump : op >= 0xc8 && op < 0xd0 ? none
			                                                                       : modrm;
		}

		struct hasher
		{
			uint32_t sum = 0x811c9dc5;
			void     add( uint8_t b )
			{
				sum = ( sum ^ b ) * 0x01000193;
			}
		};

		template <typename T>
		T load( const uint8_t* at )
		{
			T v;
			memcpy( &v, at, sizeof v );
			return v;
		}

		int64_t number( const uint8_t* at, uint8_t size )
		{
			return size == 1 ? load<int8_t>( at ) : size == 2 ? load<int16_t>( at )
			                              : size == 4         ? load<int32_t>( at )
			                              : size == 8         ? load<int64_t>( at )
			                                                  : 0;
		}
	} // namespace

	bool decode( const uint8_t* start, const uint8_t* end, instruction& out )
	{
		const uint8_t* at = start;
		hasher         h;
		uint8_t        rex   = 0, op, what;
		bool           small = false, test = false;
		uint8_t        safe[32]; // near the end of the code a copy, so no read leaves it
		if ( end - start < 16 )
		{
			const size_t left = ( size_t )( end - start );
			memset( safe, 0xcc, sizeof safe );
			memcpy( safe, start, left );
			at = start = safe;
			end        = safe + left;
		}
		for ( ;; ++at )
		{
			const uint8_t b = *at;
			if ( at - start > 14 )
			{
				return false;
			}
			if ( b == 0x66 || b == 0x67 || b == 0xf0 || b == 0xf2 || b == 0xf3 || b == 0x2e || b == 0x36 || b == 0x3e || b == 0x26 || b == 0x64 || b == 0x65 )
			{
				small |= b == 0x66;
				h.add( b );
				continue;
			}
			if ( b >= 0x40 && b < 0x50 )
			{
				rex = b;
				h.add( b );
				++at;
			}
			break;
		}
		op = *at++;
		if ( op == 0xc4 || op == 0xc5 || op == 0x62 )
		{
			const int more = op == 0xc5 ? 1 : op == 0xc4 ? 2
			                                             : 3;
			const int map  = op == 0xc5 ? 1 : at[0] & ( op == 0x62 ? 7 : 31 );
			h.add( op );
			for ( int i = 0; i < more; ++i )
			{
				h.add( *at++ );
			}
			op = *at++;
			h.add( op );
			what  = map == 1 ? shape_0f( op ) : map == 2 ? modrm
			                                             : modrm | byte1;
			small = false;
			if ( what & jump )
			{
				return false;
			}
		}
		else if ( op == 0x0f )
		{
			op = *at++;
			if ( op == 0x38 || op == 0x3a )
			{
				h.add( 0x0f );
				h.add( op );
				what = op == 0x38 ? modrm : modrm | byte1;
				op   = *at++;
				h.add( op );
			}
			else
			{
				what = shape_0f( op );
				if ( what & jump )
				{
					h.add( op - 0x10 ); // as its short form
				}
				else
				{
					h.add( 0x0f );
					h.add( op );
				}
			}
		}
		else
		{
			what = shape( op );
			test = op == 0xf6 || op == 0xf7; // two of its eight forms have a constant
			h.add( op == 0xe9 ? 0xeb : op );
		}
		if ( what & broken )
		{
			return false;
		}
		out.disp = out.disp_size = out.imm = out.imm_size = out.relative = 0;
		if ( what & modrm )
		{
			const uint8_t m = *at++, mod = m >> 6, rm = m & 7;
			// an offset can grow out of one byte
			h.add( mod == 2 ? m - 0x40 : m );
			if ( test && !( m & 0x30 ) )
			{
				what |= op == 0xf6 ? byte1 : full;
			}
			uint8_t base = rm;
			if ( mod != 3 && rm == 4 )
			{
				h.add( *at );
				base = *at++ & 7;
			}
			const uint8_t size = mod == 1 ? 1 : mod == 2 || ( mod == 0 && base == 5 ) ? 4
			                                                                          : 0;
			if ( size )
			{
				out.disp      = ( uint8_t )( at - start );
				out.disp_size = size;
				out.relative  = mod == 0 && rm == 5;
				at += size;
			}
		}
		if ( const uint8_t size = what & moffs ? 8 : what & full ? ( what & jump ? 4 : small                                               ? 2
		                                                                       : ( op & 0xf8 ) == 0xb8 && ( rex & 8 ) && !( what & modrm ) ? 8
		                                                                                                                                   : 4 )
		                                   : what & word         ? 2 + ( what & byte1 ? 1 : 0 )
		                                                         : ( what & byte1 ) / byte1 )
		{
			out.imm      = ( uint8_t )( at - start );
			out.imm_size = size;
			if ( what & jump )
			{
				out.relative = 2;
			}
			else if ( size == 1 )
			{
				h.add( *at );
			}
			at += size;
		}
		out.size  = ( uint8_t )( at - start );
		out.token = ( uint16_t )( h.sum ^ h.sum >> 16 );
		return at <= end && out.size <= 15;
	}

	int64_t disp( const library& lib, const instruction& i )
	{
		const int64_t v = number( &lib.image[i.place + i.disp], i.disp_size );
		return i.relative == 1 ? i.place + i.size + v : v;
	}

	int64_t imm( const library& lib, const instruction& i )
	{
		const int64_t v = number( &lib.image[i.place + i.imm], i.imm_size );
		return i.relative == 2 ? i.place + i.size + v : v;
	}

	bool read( const std::vector<uint8_t>& file, library& lib )
	{
		auto         u32 = [&]( size_t at ) { return at + 4 <= file.size() ? load<uint32_t>( &file[at] ) : 0; };
		const size_t pe = u32( 0x3c ), size = u32( pe + 0x50 ), head = u32( pe + 0x54 ), sections = pe + 24 + ( u32( pe + 20 ) & 0xffff );
		if ( u32( pe ) != 0x4550 || ( u32( pe + 24 ) & 0xffff ) != 0x20b || size > 1u << 28 || head > file.size() || head > size )
		{
			return false;
		}
		lib.image.assign( size, 0 );
		memcpy( lib.image.data(), file.data(), head );
		for ( size_t s = sections, n = u32( pe + 6 ) & 0xffff; n--; s += 40 )
		{
			const size_t to = u32( s + 12 ), length = u32( s + 16 ), from = u32( s + 20 );
			if ( from <= file.size() && to <= size )
			{
				memcpy( lib.image.data() + to, file.data() + from, std::min( { length, file.size() - from, size - to } ) );
			}
		}

		const uint8_t* image = lib.image.data();
		const uint32_t table = u32( pe + 0xa0 ), entries = u32( pe + 0xa4 ) / 12;
		uint32_t       before   = u32( sections + 12 ); // the first section is the code
		const uint32_t text_end = before + u32( sections + 8 );
		if ( table >= size || entries > ( size - table ) / 12 || text_end > size || text_end < before )
		{
			return false;
		}
		auto add = [&]( uint32_t& at, uint32_t end ) {
			instruction i;
			if ( !decode( image + at, image + end, i ) )
			{
				return false; // data between the code: a jump table
			}
			i.place = at;
			at += i.size;
			lib.all.push_back( i );
			++lib.functions.back().count;
			return true;
		};
		// Small functions have no entry in the table: they lie between the others, with int3 around them.
		auto gap = [&]( uint32_t at, uint32_t end ) {
			while ( at < end )
			{
				if ( image[at] == 0xcc )
				{
					++at;
					continue;
				}
				lib.functions.push_back( { ( uint32_t )lib.all.size(), 0 } );
				for ( bool last = false; at < end && !last; )
				{
					const uint8_t op = image[at];
					if ( !add( at, end ) )
					{
						return;
					}
					last = ( op == 0xc3 || op == 0xc2 || op == 0xe9 || op == 0xeb || op == 0xff || op == 0x48 ) && ( at == end || image[at] == 0xcc );
				}
			}
		};
		for ( uint32_t e = 0; e < entries; ++e )
		{
			const uint8_t* entry = image + table + e * 12;
			const uint32_t begin = load<uint32_t>( entry ), end = load<uint32_t>( entry + 4 ), unwind = load<uint32_t>( entry + 8 );
			if ( begin < before || begin >= end || end > text_end || unwind >= size )
			{
				continue;
			}
			const bool part = begin == before && image[unwind] >> 3 & 4 && !lib.functions.empty(); // of the function before it
			gap( before, begin );
			if ( !part )
			{
				lib.functions.push_back( { ( uint32_t )lib.all.size(), 0 } );
			}
			for ( uint32_t at = begin; at < end && add( at, end ); )
			{
			}
			before = end;
		}
		gap( before, text_end );
		return true;
	}

	namespace
	{
		const uint32_t group = 4; // tokens in a row that count as one sign

		uint32_t sign( const uint16_t* t, size_t step )
		{
			uint32_t sum = 0x811c9dc5;
			for ( uint32_t i = 0; i < group; ++i, t = ( const uint16_t* )( ( const char* )t + step ) )
			{
				sum = ( sum ^ *t ) * 0x01000193;
				sum ^= sum >> 15;
			}
			return sum;
		}

		// The longest common subsequence of two functions, as partners. Returns its length.
		uint32_t align( const tokens& a, const instruction* b, uint32_t m, std::vector<uint32_t>& partner )
		{
			const uint32_t n = a.count;
			partner.assign( n, ~0u );
			uint32_t head = 0, tail = 0;
			while ( head < n && head < m && a.first[head] == b[head].token )
			{
				partner[head] = head;
				++head;
			}
			while ( head + tail < n && head + tail < m && a.first[n - 1 - tail] == b[m - 1 - tail].token )
			{
				partner[n - 1 - tail] = m - 1 - tail;
				++tail;
			}
			uint32_t       same = head + tail;
			const uint32_t w = n - same, h = m - same;
			if ( !w || !h || ( uint64_t )w * h > 200000000 )
			{
				return same;
			}
			std::vector<uint32_t> row( h + 1 ), last( h + 1 );
			std::vector<uint8_t>  way( ( ( size_t )w * h + 3 ) / 4 ); // two bits each: 1 a pair, 2 leave out one of a, 3 one of b
			for ( uint32_t i = w; i-- > 0; )
			{
				std::swap( row, last );
				row[h] = 0;
				for ( uint32_t j = h; j-- > 0; )
				{
					uint8_t to = last[j] >= row[j + 1] ? 2 : 3;
					row[j]     = std::max( last[j], row[j + 1] );
					if ( a.first[head + i] == b[head + j].token && last[j + 1] + 1 >= row[j] )
					{
						row[j] = last[j + 1] + 1;
						to     = 1;
					}
					const size_t c = ( size_t )i * h + j;
					way[c / 4] |= ( uint8_t )( to << c % 4 * 2 );
				}
			}
			for ( uint32_t i = 0, j = 0; i < w && j < h; )
			{
				const size_t  c  = ( size_t )i * h + j;
				const uint8_t to = way[c / 4] >> c % 4 * 2 & 3;
				if ( to == 1 )
				{
					partner[head + i] = head + j;
					++same;
				}
				i += to != 3;
				j += to != 2;
			}
			return same;
		}
	} // namespace

	std::vector<match> find( const library& lib, const std::vector<tokens>& wanted )
	{
		// where each sign occurs in the wanted functions, sorted, with a table of the first 16 bits
		std::vector<std::pair<uint32_t, uint32_t>> signs;
		for ( uint32_t w = 0; w < wanted.size(); ++w )
		{
			for ( uint32_t i = 0; i + group <= wanted[w].count; ++i )
			{
				signs.push_back( { sign( wanted[w].first + i, sizeof( uint16_t ) ), w } );
			}
		}
		std::sort( signs.begin(), signs.end() );
		signs.erase( std::unique( signs.begin(), signs.end() ), signs.end() );
		std::vector<uint32_t> table( 65537 );
		for ( const auto& s : signs )
		{
			++table[( s.first >> 16 ) + 1];
		}
		for ( size_t i = 1; i < table.size(); ++i )
		{
			table[i] += table[i - 1];
		}

		// the functions that share the most signs with each wanted one, against the longer of the two
		struct candidate
		{
			float share    = 0;
			int   function = -1;
		};
		std::vector<std::array<candidate, 4>> best( wanted.size() );
		std::vector<uint32_t>                 hits( wanted.size() ), touched;
		for ( uint32_t f = 0; f < lib.functions.size(); ++f )
		{
			const function& is = lib.functions[f];
			for ( uint32_t i = 0; i + group <= is.count; ++i )
			{
				const uint32_t s = sign( &lib.all[is.first + i].token, sizeof( instruction ) );
				for ( uint32_t at = table[s >> 16]; at < table[( s >> 16 ) + 1]; ++at )
				{
					if ( signs[at].first == s && !hits[signs[at].second]++ )
					{
						touched.push_back( signs[at].second );
					}
				}
			}
			for ( uint32_t w : touched )
			{
				candidate c{ ( float )hits[w] / ( float )std::max( wanted[w].count, is.count ), ( int )f };
				for ( candidate& had : best[w] )
				{
					if ( c.share > had.share )
					{
						std::swap( c, had );
					}
				}
				hits[w] = 0;
			}
			touched.clear();
		}

		std::vector<match>    out( wanted.size() );
		std::vector<uint32_t> partner;
		for ( size_t w = 0; w < wanted.size(); ++w )
		{
			for ( const candidate& c : best[w] )
			{
				if ( c.function < 0 )
				{
					break;
				}
				match&          m    = out[w];
				const function& f    = lib.functions[( size_t )c.function];
				const float     like = 2.0f * ( float )align( wanted[w], &lib.all[f.first], f.count, partner ) / ( float )( wanted[w].count + f.count );
				if ( like <= m.likeness )
				{
					m.second = std::max( m.second, like );
					continue;
				}
				m.second   = m.likeness;
				m.likeness = like;
				m.function = c.function;
				for ( uint32_t& p : partner )
				{
					p += p == ~0u ? 0 : f.first;
				}
				m.partner = partner;
			}
		}
		return out;
	}
} // namespace code
