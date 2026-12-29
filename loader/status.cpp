// What a hit did to a vehicle, what its ammunition is called, and the ways to undo or prevent both.
#include "build.h"
#include "inner.h"
#include "modkit.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <vector>

using build::at;
using build::slot;

using namespace status;

namespace
{
	bool is_vehicle( void* v )
	{
		return mk::vehicle_of( v ) == v && v;
	}

	bool is_human( void* h )
	{
		return h && slot<char( ENGINE* )( void* )>( h, build::unit_vt_is_human )( h );
	}

	// Calls fn( element ) for an engine array: the count follows the pointer.
	template <typename F>
	void each( void* owner, uintptr_t array, uintptr_t size, F fn )
	{
		char* first = at<char*>( owner, array );
		for ( uint32_t i = 0; first && i < at<uint32_t>( owner, array + build::array_count ); ++i )
		{
			fn( first + i * size );
		}
	}

	template <typename F>
	void walk( void* node, F& fn, int depth = 0 )
	{
		if ( !node || depth > 40 || at<uint8_t>( node, build::parts_node_nil ) )
		{
			return;
		}
		walk( at<void*>( node, 0x00 ), fn, depth + 1 );
		each( node, build::parts_node_parts, build::part_size, fn );
		walk( at<void*>( node, 2 * sizeof( void* ) ), fn, depth + 1 );
	}

	// Calls fn( part ) for every part of the vehicle that a hit can break.
	template <typename F>
	void each_part( void* v, F fn )
	{
		if ( void* head = at<void*>( v, build::techn_parts_map ) )
		{
			walk( at<void*>( head, sizeof( void* ) ), fn );
		}
	}

	struct
	{
		void* unit;
		char  name[64];
		int   mod;
	} safe[64]; // protected units; an address alone could be a new unit
	bool  all_safe;
	int   all_safe_mod;
	char* physic;

	int state; // GTM_SESSION and the others

	bool may_cheat()
	{
		return !( state & GTM_SESSION ) || ( state & GTM_CHEATS && !( state & GTM_GUEST ) );
	}
} // namespace

bool status::is_safe( void* unit )
{
	if ( state & GTM_GUEST )
	{
		return true;
	}
	if ( !may_cheat() )
	{
		return false;
	}
	if ( all_safe && mk::unit_is_players( unit ) )
	{
		return true;
	}
	for ( auto& s : safe )
	{
		if ( s.unit == unit && !strcmp( s.name, mk::unit_name( unit ) ) )
		{
			return true;
		}
	}
	return false;
}

bool status::man_is_safe( void* man )
{
	int   seat;
	void* v = slot<void*( ENGINE* )( void*, int* )>( man, build::unit_vt_vehicle )( man, &seat );
	return is_safe( man ) || ( v && is_safe( v ) );
}

namespace
{
#ifdef _WIN64
	void ( *take_hits )( void* );
	void ( *vehicle_blast )( void*, int, void*, int64_t, void* );
	void ( *vehicle_wave )( void*, void*, uint32_t, float*, float );
	void ( *vehicle_splinters )( void*, void*, uint64_t, float*, float, int, uint32_t );
	void ( *human_blast )( void*, int, void*, int64_t, void* );
	void ( *human_hit )( void*, void*, int, void*, int );
	void ( *human_wave )( void*, float*, float, uint64_t );

	void hits_guard( void* v )
	{
		if ( is_safe( v ) )
		{
			at<uint32_t>( v, build::techn_hits ) = at<uint32_t>( v, build::techn_hits + 0x20 ) = 0;
		}
		take_hits( v );
	}

	void vehicle_blast_guard( void* v, int kind, void* source, int64_t a, void* sphere )
	{
		if ( !is_safe( v ) )
		{
			vehicle_blast( v, kind, source, a, sphere );
		}
	}

	void vehicle_wave_guard( void* v, void* source, uint32_t a, float* point, float size )
	{
		if ( !is_safe( v ) )
		{
			vehicle_wave( v, source, a, point, size );
		}
	}

	void vehicle_splinters_guard( void* v, void* source, uint64_t a, float* point, float size, int b, uint32_t c )
	{
		if ( !is_safe( v ) )
		{
			vehicle_splinters( v, source, a, point, size, b, c );
		}
	}

	void human_blast_guard( void* man, int kind, void* source, int64_t a, void* sphere )
	{
		if ( !man_is_safe( man ) )
		{
			human_blast( man, kind, source, a, sphere );
		}
	}

	void human_hit_guard( void* man, void* hit, int kind, void* source, int a )
	{
		if ( !man_is_safe( man ) )
		{
			human_hit( man, hit, kind, source, a );
		}
	}

	void human_wave_guard( void* man, float* point, float force, uint64_t a )
	{
		if ( !man_is_safe( man ) )
		{
			human_wave( man, point, force, a );
		}
	}

	bool guards()
	{
		char* library = mk::units_library();
		if ( !library || take_hits )
		{
			return library != nullptr;
		}
		take_hits = ( decltype( take_hits ) )inner::hook_calls( build::techn_take_hits, ( void* )hits_guard );
		if ( !take_hits )
		{
			mk::log( "the hits of vehicles cannot be hooked: no protection" );
			return false;
		}
		void* vehicles    = build::address( library, build::techn_vtable );
		void* humans      = build::address( library, build::human_vtable );
		vehicle_blast     = ( decltype( vehicle_blast ) )mk::hook_vtable( vehicles, build::unit_vt_blast, ( void* )vehicle_blast_guard );
		vehicle_wave      = ( decltype( vehicle_wave ) )mk::hook_vtable( vehicles, build::techn_vt_wave, ( void* )vehicle_wave_guard );
		vehicle_splinters = ( decltype( vehicle_splinters ) )mk::hook_vtable( vehicles, build::techn_vt_splinters, ( void* )vehicle_splinters_guard );
		human_blast       = ( decltype( human_blast ) )mk::hook_vtable( humans, build::unit_vt_blast, ( void* )human_blast_guard );
		human_hit         = ( decltype( human_hit ) )mk::hook_vtable( humans, build::human_vt_hit, ( void* )human_hit_guard );
		human_wave        = ( decltype( human_wave ) )mk::hook_vtable( humans, build::human_vt_wave, ( void* )human_wave_guard );
		return true;
	}

	float wheel_level( char* wheel )
	{
		return at<float>( wheel, build::wheel_damage );
	}

	void hurt_wheel( void*, char* wheel, float damage )
	{
		float& mine = at<float>( wheel, build::wheel_damage );
		at<float>( wheel, build::wheel_spring ) *= ( 1 + 2 * mine ) / ( 1 + 2 * damage );
		at<uint8_t>( wheel, build::wheel_off ) = damage >= 1;
		mine                                   = damage;
	}

	float track_level( char* track )
	{
		return at<uint8_t>( track, build::track_off );
	}

	void set_track( void*, char* track, bool off )
	{
		at<uint8_t>( track, build::track_off ) = off || at<uint8_t>( track, build::track_off );
	}

	// shortcut: a turret drive that was hit turns, but stays slow; keep its first speeds when that matters
	void repair_heads( void* v )
	{
		each( v, build::techn_heads, build::head_size, []( char* head ) {
			at<uint32_t>( head, build::head_recoil ) = 0;
			at<uint8_t>( head, build::head_broken )  = 0;
		} );
	}

	void repair_wheels( void* v )
	{
		each( v, build::techn_wheels, build::wheel_size, [&]( char* wheel ) {
			float damage = at<float>( wheel, build::wheel_damage );
			if ( damage <= 0 )
			{
				return;
			}
			// a wheel that came off lost its radius: take that of the largest wheel of the same kind
			float radius = at<float>( wheel, build::wheel_radius );
			each( v, build::techn_wheels, build::wheel_size, [&]( char* other ) {
				bool same = !at<void*>( other, build::wheel_track ) == !at<void*>( wheel, build::wheel_track );
				radius    = same ? std::max( radius, at<float>( other, build::wheel_radius ) ) : radius;
			} );
			at<float>( wheel, build::wheel_radius ) = radius;
			at<float>( wheel, build::wheel_spring ) *= 1 + 2 * damage;
			at<float>( wheel, build::wheel_damage ) = 0;
			at<uint8_t>( wheel, build::wheel_off )  = 0;
		} );
		// the engine puts a track on again when the work on it is done
		each( v, build::techn_tracks, build::track_size, [&]( char* track ) {
			if ( at<uint8_t>( track, build::track_off ) )
			{
				at<float>( track, build::track_repair ) = at<float>( v, build::techn_track_work );
			}
		} );
		at<uint8_t>( v, build::techn_lost_wheel ) = 0;
	}
#endif

	void put_out( void* v )
	{
		void* effects = at<void*>( physic, build::effects );
#ifdef _WIN64
		if ( !at<uint8_t>( v, build::techn_burns ) && !at<uint32_t>( v, build::techn_fire_groups ) )
		{
			return;
		}
#endif
		each( v, build::techn_flames, build::flame_size, [&]( char* flame ) {
			if ( at<uint32_t>( flame, 4 ) != ~0u )
			{
				slot<void( ENGINE* )( void*, uint32_t )>( effects, build::effects_vt_stop )( effects, at<uint32_t>( flame, 4 ) );
				at<uint32_t>( flame, 4 )   = ~0u;
				at<uint8_t>( flame, 0x10 ) = 0;
			}
		} );
		at<float>( v, build::techn_fire_time )      = 0;
		at<uint8_t>( v, build::techn_burns )        = 0;
		at<uint32_t>( v, build::techn_fire_groups ) = 0;
#ifdef _WIN64
		if ( auto stop = ( void ( * )( void* ) )build::address( physic, build::techn_fire_end ) )
		{
			stop( v );
		}
#else
		at<uint8_t>( v, build::techn_cook_off )       = 0;
		at<uint8_t>( v, build::techn_fuel_holes + 4 ) = 0;
#endif
	}

	// Calls fn( value, most ) for each number that damage changes, always in the same order.
	template <typename F>
	void each_damage( void* v, F fn )
	{
		auto flag  = [&]( void* base, uintptr_t offset ) { uint8_t& b = at<uint8_t>( base, offset ); float x = b; fn( x, 255.0f ); b = ( uint8_t )x; };
		auto count = [&]( void* base, uintptr_t offset ) { uint32_t& n = at<uint32_t>( base, offset ); float x = ( float )n; fn( x, 255.0f ); n = ( uint32_t )x; };
#ifdef _WIN64
		each_part( v, [&]( char* part ) {
			fn( at<float>( part, build::part_level ), 1.0f );
			flag( part, build::part_broken );
		} );
#else
		// a part has no level here: a hit on it changes one of these
		fn( at<float>( v, build::techn_battery ), 60.0f );
		flag( v, build::techn_fire_control );
		count( v, build::techn_fuel_holes );
		each_sight( v, [&]( float& damage ) { fn( damage, 1.0f ); } );
#endif
		fn( at<float>( v, build::techn_engine_damage ), 2.0f );
		for ( uintptr_t i = 0; i < 3; ++i )
		{
			flag( v, build::techn_engine_broken + i );
		}
		each( v, build::techn_heads, build::head_size, [&]( char* head ) {
#ifdef _WIN64
			count( head, build::head_recoil );
#else
			flag( head, build::head_recoil );
			flag( head, build::head_stabilised );
			flag( head, build::head_stabilised + 1 );
#endif
			flag( head, build::head_broken );
		} );
		each( v, build::techn_weapons, build::techn_weapon_size, [&]( char* weapon ) { flag( weapon, build::weapon_broken ); } );
		flag( v, build::techn_has_radio );
		flag( v, build::techn_given_up );
	}

	const char* game_text( const char* key, uint32_t index )
	{
		void*       manager = mk::objman();
		void*       texts   = key ? slot<void*( ENGINE* )( void* )>( manager, build::objman_vt_texts )( manager ) : nullptr;
		const char* text    = texts ? slot<const char*( ENGINE* )( void*, const char*, uint32_t, int )>( texts, build::texts_vt_get )( texts, key, index, 0 ) : nullptr;
		return text ? text : "";
	}
} // namespace

int mk::vehicle_shell_info( void* v, int index, gtm_shell_info* out )
{
	if ( !is_vehicle( v ) || index < 0 || ( uint32_t )index >= at<uint32_t>( v, build::techn_shells + build::array_count ) )
	{
		return -1;
	}
	void*       def = at<void*>( at<char*>( v, build::techn_shells ) + ( uint32_t )index * build::shell_size, build::shell_def );
	const char* key = at<const char*>( def, build::shell_def_text );
	*out            = { game_text( key, 0 ), game_text( key, 1 ), game_text( key, 2 ) };
	const char* id  = at<const char*>( def, build::shell_def_name );
	out->name       = *out->name || !id ? out->name : id;
	out->short_name = *out->short_name ? out->short_name : out->name;
	return 0;
}

float mk::vehicle_fuel( void* v )
{
	double size = is_vehicle( v ) ? at<double>( v, build::techn_fuel + 8 ) : 0;
	return size > 0 ? ( float )std::clamp( at<double>( v, build::techn_fuel ) / size, 0.0, 1.0 ) : -1;
}

int mk::vehicle_damage( void* v, float* out, int count )
{
	physic = units_library();
	if ( !is_vehicle( v ) || !physic )
	{
		return -1;
	}
	float level[GTM_PARTS];
	std::fill( std::begin( level ), std::end( level ), -1.0f );
	auto worse = [&]( int part, float value ) { level[part] = std::max( level[part], std::clamp( value, 0.0f, 1.0f ) ); };

	each_part( v, [&]( char* part ) {
		const struct
		{
			uintptr_t handler;
			int       part;
		} kinds[] = {
			{ build::part_engine, GTM_ENGINE },
			{ build::part_engine2, GTM_ENGINE },
			{ build::part_transmission, GTM_TRANSMISSION },
			{ build::part_weapon, GTM_BARREL },
			{ build::part_gun_mechanism, GTM_GUN_DRIVE },
			{ build::part_turret, GTM_TURRET_DRIVE },
			{ build::part_sight, GTM_OPTICS },
			{ build::part_radio, GTM_RADIO },
			{ build::part_fuel, GTM_FUEL_TANKS },
			{ build::part_ammo, GTM_AMMO_RACKS },
			{ build::part_battery, GTM_BATTERY },
			{ build::part_autoloader, GTM_AUTOLOADER },
		};
		for ( auto& kind : kinds )
		{
			if ( at<char*>( part, build::part_handler ) == physic + kind.handler )
			{
				worse( kind.part, at<uint8_t>( part, build::part_broken ) ? 1 : at<float>( part, build::part_level ) );
			}
		}
	} );
	if ( at<uint32_t>( v, build::techn_top_gear ) )
	{
		worse( GTM_ENGINE, at<uint8_t>( v, build::techn_engine_broken ) ? 1 : at<float>( v, build::techn_engine_damage ) / 2 );
		worse( GTM_TRANSMISSION, at<uint8_t>( v, build::techn_engine_broken + 1 ) ? 1.0f : at<uint8_t>( v, build::techn_engine_broken + 2 ) ? 0.6f
		                                                                                                                                    : 0.0f );
	}
	bool tracked = at<uint32_t>( v, build::techn_track_count ) != 0;
	each( v, build::techn_wheels, build::wheel_size, [&]( char* wheel ) {
		bool  carries = at<void*>( wheel, build::wheel_track ) != nullptr;
		float damage  = at<uint8_t>( wheel, build::wheel_off ) ? 1 : wheel_level( wheel );
		// a hurt wheel of a track still rolls: only a lost track is broken
		worse( !carries ? GTM_WHEELS : at<float>( wheel, build::wheel_side ) > 0 ? GTM_RIGHT_TRACK
		                                                                         : GTM_LEFT_TRACK,
		       carries ? damage * 0.9f : damage );
	} );
	each( v, build::techn_tracks, build::track_size, [&]( char* track ) {
		void** wheels = at<void**>( track, build::track_wheels );
		if ( wheels && wheels[0] )
		{
			worse( at<float>( wheels[0], build::wheel_side ) > 0 ? GTM_RIGHT_TRACK : GTM_LEFT_TRACK, track_level( track ) );
		}
	} );
	if ( tracked && level[GTM_WHEELS] == 0 )
	{
		level[GTM_WHEELS] = -1; // return rollers
	}
	uint32_t main = at<uint32_t>( v, build::techn_main_weapon );
	if ( main < at<uint32_t>( v, build::techn_weapons + build::array_count ) )
	{
		worse( GTM_BARREL, at<uint8_t>( at<char*>( v, build::techn_weapons ) + main * build::techn_weapon_size, build::weapon_broken ) );
	}
	each( v, build::techn_heads, build::head_size, [&]( char* head ) {
		worse( GTM_TURRET_DRIVE, at<uint8_t>( head, build::head_broken ) );
#ifdef _WIN64
		worse( GTM_BARREL, ( float )at<uint32_t>( head, build::head_recoil ) / 2 );
#endif
	} );
#ifndef _WIN64
	more_damage( v, level );
#endif
	level[GTM_FIRE] = at<uint8_t>( v, build::techn_burns ) || at<uint32_t>( v, build::techn_fire_groups ) ? 1.0f : 0.0f;
	std::copy_n( level, std::clamp( count, 0, ( int )GTM_PARTS ), out );
	return 0;
}

void mk::protect_forget( int mod )
{
	all_safe = all_safe && all_safe_mod != mod;
	for ( auto& s : safe )
	{
		s.unit = s.mod == mod ? nullptr : s.unit;
	}
}

void mk::unit_protect( void* unit, int on )
{
	int mod = mod_calling( __builtin_return_address( 0 ) );
	if ( !guards() )
	{
		return;
	}
	if ( !unit )
	{
		all_safe     = on != 0;
		all_safe_mod = mod;
		return;
	}
	int free = -1;
	for ( int i = 0; i < ( int )std::size( safe ); ++i )
	{
		if ( safe[i].unit == unit )
		{
			safe[i].unit = nullptr;
		}
		free = safe[i].unit ? free : i;
	}
	if ( on && free < 0 )
	{
		log( "no room to protect one more unit" );
	}
	else if ( on )
	{
		safe[free].unit = unit;
		safe[free].mod  = mod;
		snprintf( safe[free].name, sizeof safe[free].name, "%s", unit_name( unit ) );
	}
}

int mk::session_mod = -1;

int mk::session( int flags )
{
	if ( flags >= 0 )
	{
		state       = flags;
		session_mod = mod_calling( __builtin_return_address( 0 ) );
		guards();
	}
	return state;
}

int mk::unit_damage_get( void* unit, uint8_t* out, int size )
{
	if ( size > 0 && is_human( unit ) )
	{
		out[0] = ( uint8_t )( std::clamp( at<float>( unit, build::human_health ), 0.0f, 1.0f ) * 255 );
		return 1;
	}
	int used = 0;
	if ( !is_vehicle( unit ) )
	{
		return -1;
	}
	auto put = [&]( float value, float most ) {
		if ( used < size )
		{
			out[used] = ( uint8_t )( std::clamp( value / most, 0.0f, 1.0f ) * 255 + 0.5f );
		}
		++used;
	};
	each_damage( unit, put );
	each( unit, build::techn_wheels, build::wheel_size, [&]( char* wheel ) { put( wheel_level( wheel ), 1 ); } );
	each( unit, build::techn_tracks, build::track_size, [&]( char* track ) { put( at<uint8_t>( track, build::track_off ), 255 ); } );
	put( ( float )( at<uint32_t>( unit, build::techn_fire_groups ) & 0xff ), 255 );
	return used <= size ? used : -1;
}

int mk::unit_damage_set( void* unit, const uint8_t* from, int size )
{
	physic = units_library();
	if ( !physic || size < 1 )
	{
		return -1;
	}
	if ( is_human( unit ) )
	{
		// the engine lets a man without health die in his next step
		float& health = at<float>( unit, build::human_health );
		health        = health > 0 && size == 1 ? ( float )*from / 255 : health;
		return size == 1 ? 0 : -1;
	}
	std::vector<uint8_t> now( ( size_t )size );
	if ( unit_damage_get( unit, now.data(), size ) != size )
	{
		return -1; // another number of parts: not the same vehicle
	}
	if ( !memcmp( now.data(), from, now.size() ) )
	{
		return 0;
	}
	int  at_byte = 0;
	bool whole   = true;
	auto next    = [&]() { return ( float )from[at_byte++] / 255; };
	each_damage( unit, [&]( float& value, float most ) { value = next() * most; } );
	each( unit, build::techn_wheels, build::wheel_size, [&]( char* wheel ) {
		float damage = next();
		whole &= damage == 0;
		if ( damage > wheel_level( wheel ) + 0.005f )
		{
			hurt_wheel( unit, wheel, damage );
		}
	} );
	each( unit, build::techn_tracks, build::track_size, [&]( char* track ) {
		bool off = next() > 0;
		whole &= !off;
		set_track( unit, track, off );
	} );
	if ( whole )
	{
		repair_wheels( unit );
	}
	uint32_t fire = from[at_byte];
	if ( fire )
	{
		at<uint32_t>( unit, build::techn_fire_groups ) |= fire;
	}
	else
	{
		put_out( unit );
	}
	return 0;
}

int mk::unit_refill( void* unit )
{
	bool vehicle = is_vehicle( unit );
	if ( !may_cheat() || ( !vehicle && !is_human( unit ) ) )
	{
		return -1;
	}
	each( unit, vehicle ? build::techn_shells : build::human_shells, build::shell_size, []( char* shell ) {
		uint32_t places = std::min( at<uint32_t>( shell, build::shell_places ), 8u );
		uint32_t left   = at<uint32_t>( shell, build::shell_reserve );
		for ( uint32_t i = 0; i < places; ++i )
		{
			left += at<uint32_t>( shell, build::shell_places + 4 + i * 4 );
		}
		uint32_t stock = at<uint32_t>( shell, build::shell_stock );
		if ( left < stock )
		{
			at<uint32_t>( shell, build::shell_reserve ) += stock - left; // rounds in a ready rack would load faster
#ifndef _WIN64
			at<uint32_t>( shell, build::shell_in_reach ) += stock - left; // the engine adds the crates near it from time to time
#endif
		}
	} );
	if ( vehicle && at<double>( unit, build::techn_fuel + 8 ) > 0 )
	{
		at<double>( unit, build::techn_fuel )      = at<double>( unit, build::techn_fuel + 8 );
		at<uint8_t>( unit, build::techn_fuel_out ) = 0;
	}
	return 0;
}

int mk::unit_repair( void* unit )
{
	physic = units_library();
	gtm_soldier_state man;
	if ( !may_cheat() || !physic || !unit )
	{
		return -1;
	}
	if ( !soldier_state( unit, &man ) )
	{
		if ( !man.alive )
		{
			return -1;
		}
		at<float>( unit, build::human_health ) = 1;
		return 0;
	}
	gtm_vehicle_state state;
	if ( vehicle_state( unit, &state ) || !state.alive )
	{
		return -1;
	}
	put_out( unit );
	bool radio = false;
	each_part( unit, [&]( char* part ) {
		at<float>( part, build::part_level ) = at<float>( part, build::part_hit ) = 0;
		at<uint8_t>( part, build::part_broken )                                   = 0;
		radio |= at<char*>( part, build::part_handler ) == physic + build::part_radio;
	} );
	at<uint8_t>( unit, build::techn_has_radio ) |= radio;
	repair_wheels( unit );
	at<float>( unit, build::techn_engine_damage ) = at<float>( unit, build::techn_autoloader ) = 0;
	std::fill_n( &at<uint8_t>( unit, build::techn_engine_broken ), 3, ( uint8_t )0 );
	at<uint32_t>( unit, build::techn_fuel_holes )      = 0;
	at<uint8_t>( unit, build::techn_fuel_holes + 4 )   = 0;
	at<float>( unit, build::techn_battery )            = std::max( at<float>( unit, build::techn_battery ), 60.0f );
	at<uint8_t>( unit, build::techn_fire_control )     = 0;
	at<uint8_t>( unit, build::techn_given_up )         = 0;
	at<const char*>( unit, build::techn_why_given_up ) = nullptr;
	repair_heads( unit );
	each( unit, build::techn_weapons, build::techn_weapon_size, []( char* weapon ) { at<uint8_t>( weapon, build::weapon_broken ) = 0; } );
	gtm_place place;
	for ( int i = 0; !vehicle_place( unit, i, &place ); ++i )
	{
		if ( place.soldier && !soldier_state( place.soldier, &man ) && man.alive )
		{
			at<float>( place.soldier, build::human_health ) = 1;
		}
	}
	return 0;
}

int mk::vehicle_reload( void* v )
{
	if ( !may_cheat() || !is_vehicle( v ) )
	{
		return -1;
	}
	uint32_t types = at<uint32_t>( v, build::techn_shells + build::array_count );
	each( v, build::techn_weapons, build::techn_weapon_size, [&]( char* weapon ) {
		if ( at<uint32_t>( weapon, build::weapon_loaded ) < types )
		{
			return;
		}
		at<float>( weapon, build::weapon_fetch )  = std::min( at<float>( weapon, build::weapon_fetch ), 0.0f );
		at<float>( weapon, build::weapon_reload ) = std::min( at<float>( weapon, build::weapon_reload ), 0.0f );
		uint32_t index                            = at<uint32_t>( weapon, build::weapon_motion );
		if ( index < at<uint32_t>( v, build::techn_motions + build::array_count ) )
		{
			char*    motion = at<char*>( v, build::techn_motions ) + index * build::motion_size;
			uint32_t steps  = at<uint32_t>( motion, build::motion_steps + build::array_count );
			if ( steps && at<uint32_t>( motion, build::motion_shell ) < types )
			{
				float& time = at<float>( motion, build::motion_time );
				time        = std::max( time, at<float>( at<char*>( motion, build::motion_steps ) + ( steps - 1 ) * build::motion_step_size, build::motion_step_start ) );
			}
		}
	} );
	return 0;
}

int mk::soldier_eye( void* unit, float eye[3] )
{
	if ( !is_human( unit ) )
	{
		return -1;
	}
	memcpy( eye, &at<float>( unit, build::unit_position ), 3 * sizeof *eye );
	int                 link = slot<int( ENGINE* )( void*, const char* )>( unit, build::human_vt_link )( unit, "head2" );
	alignas( 16 ) float m[16];
#ifdef _WIN64
	auto place = slot<bool ( * )( void*, uint32_t, float*, uint8_t, uint8_t )>( unit, build::human_vt_link_place );
	if ( link < 0 || !place( unit, ( uint32_t )link, m, 1, 1 ) )
#else
	auto place = slot<bool( ENGINE* )( void*, uint32_t, float*, uint8_t, uint8_t, uint8_t )>( unit, build::human_vt_link_place );
	if ( link < 0 || !place( unit, ( uint32_t )link, m, 1, 1, 0 ) )
#endif
	{
		eye[1] += 1.6f;
		return 0;
	}
	const float* body = &at<float>( unit, build::human_matrix );
	for ( int i = 0; i < 3; ++i )
	{
		eye[i] = m[12] * body[i] + m[13] * body[4 + i] + m[14] * body[8 + i] + body[12 + i];
	}
	return 0;
}
