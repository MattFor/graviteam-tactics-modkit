// What status.cpp needs from the 32-bit engine. A part keeps no damage there: each hit changes the vehicle at once, and
// overwrites numbers that only the vehicle has.
#ifndef _WIN64
	#include "build.h"
	#include "call32.h"
	#include "inner.h"
	#include "modkit.h"

	#include <algorithm>
	#include <map>
	#include <string>
	#include <vector>

using build::at;
using build::slot;

namespace
{
	template <typename F>
	void each( void* owner, uintptr_t array, uintptr_t size, F fn )
	{
		char* first = at<char*>( owner, array );
		for ( uint32_t i = 0; first && i < at<uint32_t>( owner, array + build::array_count ); ++i )
		{
			fn( first + i * size );
		}
	}

	// Calls fn( bytes, size ) for what a hit on a head overwrites.
	template <typename F>
	void head_numbers( void* v, F fn )
	{
		each( v, build::techn_heads, build::head_size, [&]( char* head ) {
			fn( head + build::head_speeds, 12 );
			fn( head + build::head_limits, 16 );
			fn( head + build::head_stabilised, 2 );
		} );
	}

	// The same for the wheels.
	template <typename F>
	void wheel_numbers( void* v, F fn )
	{
		each( v, build::techn_wheels, build::wheel_size, [&]( char* wheel ) { fn( wheel + build::wheel_springs, 12 ); } );
	}

	struct numbers
	{
		std::string       name; // an address alone could be a new unit
		std::vector<char> heads, wheels;
	};
	std::map<void*, numbers> unhurt; // each vehicle before its first hit
	SRWLOCK                  lock = SRWLOCK_INIT;

	// shortcut: a vehicle that was damaged before the guards were set keeps slow drives and weak springs, read its definition when that matters
	void keep( void* v )
	{
		AcquireSRWLockExclusive( &lock );
		numbers& mine = unhurt[v];
		if ( mine.name != mk::unit_name( v ) )
		{
			mine = { mk::unit_name( v ), {}, {} };
			head_numbers( v, [&]( char* bytes, size_t size ) { mine.heads.insert( mine.heads.end(), bytes, bytes + size ); } );
			wheel_numbers( v, [&]( char* bytes, size_t size ) { mine.wheels.insert( mine.wheels.end(), bytes, bytes + size ); } );
		}
		ReleaseSRWLockExclusive( &lock );
	}

	// A function that puts the next bytes back, and does nothing for a vehicle that was never hit.
	auto putter( void* v, std::vector<char> numbers::* part )
	{
		AcquireSRWLockShared( &lock );
		auto              found = unhurt.find( v );
		std::vector<char> from  = found != unhurt.end() && found->second.name == mk::unit_name( v ) ? found->second.*part : std::vector<char>();
		ReleaseSRWLockShared( &lock );
		return [from, used = size_t( 0 )]( char* bytes, size_t size ) mutable {
			if ( used + size <= from.size() )
			{
				std::copy_n( from.data() + used, size, bytes );
			}
			used += size;
		};
	}

	void update( char* wheel )
	{
		mk::registers r = {};
		r.esi           = mk::word( wheel );
		mk::call( mk::units_library() + build::wheel_update, r );
	}

	void( ENGINE* vehicle_hit )( void*, void*, int, void*, uint32_t );
	void( ENGINE* vehicle_wave )( void*, void*, uint32_t, float*, float );
	void( ENGINE* human_hit )( void*, void*, int, void*, int );

	void ENGINE vehicle_hit_guard( void* v, void* hit, int kind, void* source, uint32_t a )
	{
		if ( !status::is_safe( v ) )
		{
			keep( v );
			vehicle_hit( v, hit, kind, source, a );
		}
	}

	void ENGINE vehicle_wave_guard( void* v, void* source, uint32_t a, float* point, float size )
	{
		if ( !status::is_safe( v ) )
		{
			keep( v );
			vehicle_wave( v, source, a, point, size );
		}
	}

	void* hurt_part;

	void on_hurt_part( mk::registers* r )
	{
		void* v = ( void* )r->edi;
		if ( status::is_safe( v ) )
		{
			r->eax = 0;
			return;
		}
		keep( v );
		r->eax = mk::call( hurt_part, *r, r->stack, 9 );
	}

	void ENGINE human_hit_guard( void* man, void* hit, int kind, void* source, int a )
	{
		if ( !status::man_is_safe( man ) )
		{
			human_hit( man, hit, kind, source, a );
		}
	}
} // namespace

// Near explosions, splinters, flames and shells all come through these.
bool status::guards()
{
	char* library = mk::units_library();
	if ( !library || vehicle_hit )
	{
		return library != nullptr;
	}
	vehicle_hit  = ( decltype( vehicle_hit ) )mk::hook_vtable( library + build::techn_vtable, build::techn_vt_hit, ( void* )vehicle_hit_guard );
	vehicle_wave = ( decltype( vehicle_wave ) )mk::hook_vtable( library + build::techn_vtable, build::techn_vt_wave, ( void* )vehicle_wave_guard );
	human_hit    = ( decltype( human_hit ) )mk::hook_vtable( library + build::human_vtable, build::human_vt_hit, ( void* )human_hit_guard );
	hurt_part    = mk::hook_call( library + build::techn_hurt_part_call, mk::register_hook( on_hurt_part, 9 * 4 ) );
	return vehicle_hit != nullptr;
}

void status::each_sight( void* v, const std::function<void( float& damage )>& fn )
{
	void* man = mk::find( "i_sightman", "sightman" );
	for ( uint32_t group = 0; man && group < at<uint32_t>( v, build::techn_sight_groups + build::array_count ); ++group )
	{
		uint32_t count;
		char*    sights = inner::sights( v, group, &count );
		for ( uint32_t i = 0; sights && i < count; ++i )
		{
			uint32_t handle = at<uint32_t>( sights + i * build::sight_size, build::sight_type );
			if ( handle == ~0u )
			{
				continue;
			}
			float damage = slot<float( ENGINE* )( void*, uint32_t )>( man, build::sightman_vt_crack + 4 )( man, handle );
			float before = damage;
			fn( damage );
			if ( damage != before )
			{
				slot<void( ENGINE* )( void*, uint32_t, float )>( man, build::sightman_vt_crack )( man, handle, damage );
			}
		}
	}
}

// Raises the level of the parts that the vehicle has.
void status::more_damage( void* v, float* level )
{
	guards(); // from the first look on, so that keep() comes before the first hit
	auto worse = [&]( int part, float value ) { level[part] = level[part] < 0 ? -1 : std::max( level[part], std::clamp( value, 0.0f, 1.0f ) ); };
	worse( GTM_RADIO, !at<uint8_t>( v, build::techn_has_radio ) );
	worse( GTM_BATTERY, at<float>( v, build::techn_battery ) <= 0 );
	worse( GTM_FUEL_TANKS, at<uint32_t>( v, build::techn_fuel_holes ) || at<uint8_t>( v, build::techn_fuel_holes + 4 ) );
	worse( GTM_AMMO_RACKS, at<uint8_t>( v, build::techn_cook_off ) );
	each( v, build::techn_heads, build::head_size, [&]( char* head ) { worse( GTM_GUN_DRIVE, at<uint8_t>( head, build::head_recoil ) ); } );
	each_sight( v, [&]( float& damage ) { worse( GTM_OPTICS, damage ); } );
}

float status::wheel_level( char* wheel )
{
	float limit = at<float>( wheel, build::wheel_hits + 4 );
	return limit > 0 ? std::clamp( at<float>( wheel, build::wheel_hits ) / limit, 0.0f, 1.0f ) : 0;
}

void status::hurt_wheel( void* v, char* wheel, float damage )
{
	keep( v );
	at<float>( wheel, build::wheel_hits ) = damage * at<float>( wheel, build::wheel_hits + 4 );
	if ( damage >= 1 && !at<uint8_t>( wheel, build::wheel_off ) )
	{
		at<uint8_t>( wheel, build::wheel_off )    = 1;
		at<uint8_t>( v, build::techn_lost_wheel ) = 1;
		for ( uintptr_t i = 0; i < 3; ++i )
		{
			at<float>( wheel, build::wheel_springs + i * 4 ) /= 2;
		}
		update( wheel );
	}
}

float status::track_level( char* track )
{
	float limit = at<float>( track, build::track_limit );
	float hits  = limit > 0 ? std::clamp( at<float>( track, build::track_hits ) / limit, 0.0f, 1.0f ) : 0;
	return at<uint8_t>( track, build::track_off ) ? 1 : 0.9f * hits;
}

void status::set_track( void*, char* track, bool off )
{
	char*  library = mk::units_library();
	void*  models  = at<void*>( library, build::track_models );
	void** wheels  = at<void**>( track, build::track_wheels );
	if ( !off || at<uint8_t>( track, build::track_off ) || !models || !wheels )
	{
		return;
	}
	void* links = slot<void*( ENGINE* )( void*, uint32_t, uint32_t )>( models, build::track_models_vt_links )( models, at<uint32_t>( track, build::track_model ), 0 );
	if ( links )
	{
		( ( void( __stdcall* )( void*, void*, void* ) )( library + build::track_throw ) )( track, wheels[0], links );
	}
}

void status::repair_wheels( void* v )
{
	wheel_numbers( v, putter( v, &numbers::wheels ) );
	each( v, build::techn_wheels, build::wheel_size, []( char* wheel ) {
		at<float>( wheel, build::wheel_hits ) = 0;
		if ( at<uint8_t>( wheel, build::wheel_off ) )
		{
			at<uint8_t>( wheel, build::wheel_off ) = 0;
			update( wheel );
		}
	} );
	each( v, build::techn_tracks, build::track_size, [&]( char* track ) {
		at<float>( track, build::track_hits ) = 0;
		if ( at<uint8_t>( track, build::track_off ) )
		{
			at<float>( track, build::track_repair ) = at<float>( v, build::techn_track_work ) + 1; // the engine wants more than the work
		}
	} );
	at<uint8_t>( v, build::techn_lost_wheel ) = 0;
}

void status::repair_heads( void* v )
{
	head_numbers( v, putter( v, &numbers::heads ) );
	each( v, build::techn_heads, build::head_size, []( char* head ) { at<uint8_t>( head, build::head_recoil ) = at<uint8_t>( head, build::head_broken ) = 0; } );
	at<float>( v, build::techn_hopeless_time ) = 0; // else the crew gives up again in the next step
}
#endif
