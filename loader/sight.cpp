// What the crew sees, where a shell goes, and what the player's side knows of the enemy.
#include "build.h"
#include "modkit.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace
{
	template <typename T>
	T& at( void* base, uintptr_t offset )
	{
		return *( T* )( ( char* )base + offset );
	}

	template <typename F>
	F slot( void* object, uintptr_t offset )
	{
		return ( F )at<void*>( at<void*>( object, 0 ), offset );
	}

	// The world matrix of a node of the model: right, up, forward and position, four floats each. Null for no node.
	const float* matrix( uint32_t node )
	{
		char* physic = ( char* )mk::module( "adv_physic" );
		void* nodes  = physic ? at<void*>( physic, build::model_nodes ) : nullptr;
		return nodes && node != ~0u ? slot<const float* ( * )( void*, uint32_t )>( nodes, build::nodes_vt_matrix )( nodes, node ) : nullptr;
	}

	// The way of the shell in use, as the engine moves it: drag slows it along the bore, and it falls without drag.
	struct flight
	{
		float start[3], forward[3], wind[3];
		float speed, drag, gravity;

		bool aim( void* v )
		{
			void *weapon, *shell;
			if ( !mk::weapon_now( v, &weapon, &shell ) )
			{
				return false;
			}
			uint32_t     node = at<uint32_t>( weapon, build::weapon_fire_node );
			const float* bore = matrix( node != ~0u ? node : at<uint32_t>( weapon, build::weapon_node ) );
			if ( !bore )
			{
				return false;
			}
			memcpy( start, bore + 12, sizeof start );
			memcpy( forward, bore + 8, sizeof forward );
			uint32_t charges = std::max( at<uint32_t>( shell, build::shell_def_charges ), 1u );
			uint32_t charge  = std::min( at<uint32_t>( weapon, build::weapon_charge ), charges - 1 );
			speed            = at<float>( shell, build::shell_def_speeds + charge * 4 ) * at<float>( at<void*>( weapon, build::weapon_def ), build::weapon_def_speed );
			drag             = std::max( at<float>( shell, build::shell_def_drag ), 1e-5f );
			gravity          = fabsf( at<float>( shell, build::shell_def_drop ) );
			void*  weather   = mk::find( "i_weatherman", "weatherman" );
			float* blow      = weather ? &at<float>( weather, build::weatherman_wind ) : nullptr;
			for ( int i = 0; i < 3; ++i )
			{
				wind[i] = blow ? at<float>( shell, build::shell_def_wind ) * blow[i] * blow[3] : 0;
			}
			return speed > 1;
		}

		void at_time( float t, float out[3] ) const
		{
			float along = speed * log1pf( drag * t ) / drag;
			for ( int i = 0; i < 3; ++i )
			{
				out[i] = start[i] + forward[i] * along + wind[i] * t;
			}
			out[1] -= gravity * t * t / 2;
		}
	};
} // namespace

// The nearest thing between two points. False and the far point when there is none.
bool mk::ray( const float from[3], const float to[3], void* skip, float out[3], void** unit )
{
	alignas( 16 ) float line[8] = { from[0], from[1], from[2], 1, to[0], to[1], to[2], 1 };
	build::ray_result   result  = {};
	void*               coldet  = find( "i_coldet", "coldet" );
	*unit                       = nullptr;
	if ( !coldet || !slot<bool ( * )( void*, float*, build::ray_result*, uint32_t, void*, void* )>( coldet, build::coldet_vt_ray )( coldet, line, &result, 0, skip, nullptr ) )
	{
		memcpy( out, to, 3 * sizeof *out );
		return false;
	}
	memcpy( out, result.point, 3 * sizeof *out );
	*unit = result.type == 2 && result.body ? at<void*>( result.body, build::body_unit ) : nullptr;
	return true;
}

int mk::vehicle_sight( void* v, int index, gtm_sight* out )
{
	gtm_place place;
	if ( vehicle_place( v, index, &place ) )
	{
		return -1;
	}
	char* seat   = at<char*>( v, build::techn_places ) + ( uint32_t )index * build::place_size;
	*out         = {};
	out->name    = "";
	out->zoom    = 1;
	void*    man = find( "i_sightman", "sightman" );
	uint32_t in  = at<uint32_t>( seat, build::place_sight_group );
	// the strongest sight of his group: a gunner has an open one beside his telescope
	const float* view = nullptr;
	if ( man && in < at<uint32_t>( v, build::techn_sight_groups + 0xc ) )
	{
		char*    group = at<char*>( v, build::techn_sight_groups ) + in * build::sight_group_size;
		uint32_t first = at<uint32_t>( group, build::sight_group_first ), count = at<uint32_t>( group, build::sight_group_first + 4 );
		for ( uint32_t i = first; i < first + count && i < at<uint32_t>( v, build::techn_sights + 0xc ); ++i )
		{
			char*        sight = at<char*>( v, build::techn_sights ) + i * build::sight_size;
			void*        type  = slot<void* ( * )( void*, uint32_t )>( man, build::sightman_vt_type )( man, at<uint32_t>( sight, build::sight_type ) );
			const float* look  = matrix( at<uint32_t>( sight, build::sight_camera ) );
			float        fov   = type ? at<float>( type, build::sight_type_fov ) : 0;
			if ( look && fov > 0 && ( !view || fov < out->fov ) )
			{
				view      = look;
				out->fov  = fov;
				out->zoom = std::max( at<float>( type, build::sight_type_fov + 8 ), 1.0f );
				out->name = at<const char*>( type, build::sight_type_name );
			}
		}
	}
	out->name           = out->name ? out->name : "";
	out->optical        = view && out->fov < 0.5f;
	const float* chair  = matrix( at<uint32_t>( seat, build::place_node ) );
	const float* hatch  = matrix( at<uint32_t>( seat, build::place_hatch_node ) );
	const float* middle = &at<float>( v, build::unit_matrix );
	view                = view ? view : chair ? chair
	                                          : middle;
	memcpy( out->right, view, sizeof out->right );
	memcpy( out->up, view + 4, sizeof out->up );
	memcpy( out->forward, view + 8, sizeof out->forward );
	memcpy( out->eye, view + 12, sizeof out->eye );
	memcpy( out->hatch, ( hatch ? hatch : view ) + 12, sizeof out->hatch );
	return 0;
}

float mk::shell_path( void* v, float metres, float out[3] )
{
	flight f;
	if ( !f.aim( v ) )
	{
		return -1;
	}
	float t = expm1f( f.drag * std::max( metres, 0.0f ) / f.speed ) / f.drag;
	f.at_time( t, out );
	return t;
}

int mk::shell_hit( void* v, float out[3], void** unit, float* spread )
{
	flight f;
	void * weapon, *shell, *hit = nullptr;
	bool   struck = false;
	if ( unit )
	{
		*unit = nullptr;
	}
	if ( !f.aim( v ) || !weapon_now( v, &weapon, &shell ) )
	{
		return 0;
	}
	float from[3], to[3];
	memcpy( from, f.start, sizeof from );
	for ( float t = 0; t < 20 && !struck; memcpy( from, to, sizeof from ) )
	{
		t += t < 3 ? 0.1f : 0.25f;
		f.at_time( t, to );
		struck = ray( from, to, v, out, &hit );
	}
	if ( unit )
	{
		*unit = hit;
	}
	if ( spread )
	{
		float away = hypotf( hypotf( out[0] - f.start[0], out[1] - f.start[1] ), out[2] - f.start[2] );
		float wide = std::max( at<float>( shell, build::shell_def_spread ), at<float>( shell, build::shell_def_spread + 4 ) ) * at<float>( at<void*>( weapon, build::weapon_def ), build::weapon_def_spread );
		*spread    = away * wide * 0.2427e-3f * 2.448f; // the engine adds 16 random numbers: nearly a normal distribution
	}
	return struck;
}

int mk::unit_spotted( void* unit, float position[3] )
{
	void* visman = find( "i_visman", "visman" );
	if ( !unit )
	{
		return GTM_HIDDEN;
	}
	memcpy( position, &at<float>( unit, build::unit_position ), 3 * sizeof *position );
	char* records = visman ? at<char*>( visman, build::visman_records ) : nullptr;
	for ( uint32_t i = 0; records && i < at<uint32_t>( visman, build::visman_records + 0xc ); ++i )
	{
		char* record = records + i * build::record_size;
		if ( at<void*>( record, build::record_unit ) != unit )
		{
			continue;
		}
		bool    all   = at<uint8_t>( visman, build::visman_show_all ) || at<uint8_t>( visman, build::visman_replay ) || at<uint8_t>( visman, build::visman_replay + 1 );
		uint8_t level = at<uint8_t>( record, build::record_level );
		if ( all || !at<uint8_t>( record, build::record_enemy ) || level == 2 || level == 3 )
		{
			return GTM_SEEN;
		}
		if ( at<uint8_t>( record, build::record_gone ) || ( level != 1 && level != 4 ) )
		{
			return GTM_HIDDEN;
		}
		memcpy( position, &at<float>( record, build::record_marker ), 3 * sizeof *position );
		return level == 1 ? GTM_CONTACT : GTM_LOST;
	}
	return unit_is_players( unit ) ? GTM_SEEN : GTM_HIDDEN;
}

int mk::battle_area( float out[4] )
{
	void* gamespec = find( "i_gamespec", "gamespec" );
	if ( !gamespec )
	{
		return -1;
	}
	memcpy( out, &at<float>( gamespec, build::gamespec_area ), 4 * sizeof *out );
	return out[2] > out[0] && out[3] > out[1] ? 0 : -1;
}

float mk::ground_height( float x, float z )
{
	void* land     = find( "i_landbase", "landbase" );
	float point[4] = { x, 0, z, 1 };
	return land ? slot<float ( * )( void*, float* )>( land, build::landbase_vt_height )( land, point ) : 0;
}
