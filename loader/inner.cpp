#include "inner.h"
#include "build.h"
#include "call32.h"
#include "modkit.h"

#include <cmath>
#include <iterator>

using build::at;
using build::slot;

namespace
{
	// The function at an address of the library with the units.
	template <typename F>
	F fn( uintptr_t place )
	{
#ifdef _WIN64
		if ( place >= build::none )
		{
			return ( F )build::nothing;
		}
#endif
		return ( F )( mk::units_library() + place );
	}

	void* nodes()
	{
		char* library = mk::units_library();
		return library ? at<void*>( library, build::model_nodes ) : nullptr;
	}
} // namespace

#ifdef _WIN64

void* inner::hook_calls( uintptr_t function, void* target )
{
	char* code = build::address( mk::units_library(), function );
	return code ? mk::hook_calls( code, target ) : nullptr;
}

#else

void* inner::hook_sites( const uintptr_t* sites, size_t count, void* target )
{
	char* library = mk::units_library();
	char* old     = nullptr;
	for ( size_t i = 0; i < count; ++i )
	{
		char*   code = library + sites[i];
		int32_t rel;
		if ( !library || !mk::readable( code, 5 ) || ( uint8_t )code[0] != 0xe8 )
		{
			return nullptr;
		}
		memcpy( &rel, code + 1, 4 );
		if ( old && code + 5 + rel != old )
		{
			return nullptr;
		}
		old = code + 5 + rel;
	}
	for ( size_t i = 0; i < count; ++i )
	{
		if ( !mk::hook_call( library + sites[i], target ) )
		{
			mk::log( "cannot hook the call at 0x%zx", ( size_t )sites[i] );
		}
	}
	return old;
}

#endif

#ifdef _WIN64

void inner::fire_burst( void* v, void* weapon, uint32_t shots )
{
	fn<void ( * )( void*, void*, uint32_t, void* )>( build::techn_fire_burst )( v, weapon, shots, nullptr );
}

void inner::fire_round( void* v, void* weapon )
{
	fn<void ( * )( void*, void*, int, int )>( build::techn_fire_round )( v, weapon, 0, 0 );
}

void inner::carry( void* v, float point[4], float direction[4] )
{
	fn<carry_fn>( build::techn_carry )( v, point, direction );
}

void inner::turn( float matrix[16], float angle )
{
	alignas( 16 ) float by[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
	fn<void ( * )( float*, float )>( build::techn_turn )( by, angle );
	fn<void ( * )( float*, float* )>( build::techn_multiply )( matrix, by );
}

float inner::map_edge( float x, float z )
{
	alignas( 16 ) float point[4] = { x, 0, z, 1 };
	return fn<float ( * )( void*, const float* )>( build::map_edge )( nullptr, point );
}

int inner::aircraft( void* v )
{
	uint32_t kind = at<uint32_t>( v, build::techn_aircraft );
	return !kind ? 0 : kind > 3 ? 2
	                            : 1;
}

void inner::free_gun( void* )
{
}

bool inner::players_head( void*, uint32_t )
{
	return false;
}

bool inner::steered( void* v )
{
	return at<uint8_t>( v, build::techn_steered_wheel );
}

bool inner::fights( void* v )
{
	return at<uint32_t>( v, build::unit_flags ) & 8 || at<uint8_t>( v, build::techn_beyond );
}

const float* inner::node_matrix( void*, uint32_t node )
{
	void* all = nodes();
	return all && node != ~0u ? slot<const float* ( * )( void*, uint32_t )>( all, build::nodes_vt_matrix )( all, node ) : nullptr;
}

uint32_t inner::node_parent( void*, uint32_t node )
{
	void* all = nodes();
	if ( !all )
	{
		return ~0u;
	}
	slot<void ( * )( void*, uint32_t*, uint32_t )>( all, build::nodes_vt_parent )( all, &node, node );
	return node;
}

char* inner::sights( void* v, uint32_t group, uint32_t* count )
{
	char*    in    = at<char*>( v, build::techn_sight_groups ) + group * build::sight_group_size;
	uint32_t first = at<uint32_t>( in, build::sight_group_first ), all = at<uint32_t>( v, build::techn_sights + build::array_count );
	first  = first < all ? first : all;
	*count = at<uint32_t>( in, build::sight_group_first + 4 );
	*count = *count < all - first ? *count : all - first;
	return at<char*>( v, build::techn_sights ) + first * build::sight_size;
}

float inner::muzzle_speed( void* weapon_def, void* shell_def, uint32_t charge )
{
	return at<float>( shell_def, build::shell_def_speeds + charge * 4 ) * at<float>( weapon_def, build::weapon_def_speed );
}

float inner::reach( void* weapon_def, void* shell_def )
{
	return at<float>( weapon_def, build::weapon_def_speed ) * at<float>( shell_def, build::shell_def_range );
}

float inner::flight_time( void* weapon_def, void* shell_def, float speed, float flat, float up, bool high_arc )
{
	void* weapons = at<void*>( mk::units_library(), build::physic_weapons );
	return weapons ? slot<float ( * )( void*, void*, void*, float, float, float, uint8_t, uint8_t )>( weapons, build::weapons_vt_flight )( weapons, weapon_def, shell_def, speed, flat, up, high_arc, 1 ) : -1;
}

bool inner::ray( const float line[8], void* skip, float point[3], void** unit )
{
	build::ray_result result = {};
	void*             coldet = mk::find( "i_coldet", "coldet" );
	if ( !coldet || !slot<bool ( * )( void*, const float*, build::ray_result*, uint32_t, void*, void* )>( coldet, build::coldet_vt_ray )( coldet, line, &result, 0, skip, nullptr ) )
	{
		return false;
	}
	memcpy( point, result.point, 3 * sizeof *point );
	*unit = result.type == 2 && result.body ? at<void*>( result.body, build::body_unit ) : nullptr;
	return true;
}

void* inner::selected( void* select )
{
	return at<void*>( select, build::select_current );
}

void inner::select( void* select, void* unit )
{
	slot<void ( * )( void*, void*, int, int )>( select, build::select_vt_set )( select, unit, 0, 0 );
}

bool inner::waits( void* intereff )
{
	return build::intereff_question != build::none && at<uint32_t>( intereff, build::intereff_question ) != 7; // 7: no message box
}

void inner::free_view( void*, bool )
{
}

bool inner::fit( void* h )
{
	return slot<bool ( * )( void* )>( h, build::human_vt_fit )( h );
}

void inner::calm( void* h )
{
	at<float>( h, build::human_suppression ) = 0;
}

uint32_t inner::pose( void* animations, uint32_t animation )
{
	return slot<uint32_t ( * )( void*, uint32_t )>( animations, build::animch_vt_pose )( animations, animation );
}

void inner::reload( void* h, uint32_t weapon, uint32_t shell )
{
	fn<void ( * )( void*, uint32_t, uint32_t, uint32_t )>( build::human_reload )( h, weapon, shell, 0 );
}

void inner::muzzle( void* h, uint32_t weapon, float out[4] )
{
	fn<float* ( * )( void*, float*, int )>( build::human_muzzle )( h, out, ( int )weapon );
}

void inner::launch( void* h, uint32_t weapon )
{
	fn<void ( * )( void*, uint32_t, uint64_t, uint32_t )>( build::human_launch )( h, weapon, 1, 1 );
}

void inner::clear_target( void* h )
{
	fn<void ( * )( void*, void* )>( build::human_set_target )( h, nullptr );
}

void inner::set_busy( void* h, float seconds )
{
	fn<void ( * )( void*, float, void*, const char* )>( build::human_set_busy )( h, seconds, nullptr, "direct control" );
}

inner::carry_fn inner::hook_carry( carry_fn target )
{
	return ( carry_fn )hook_calls( build::techn_carry, ( void* )target );
}

inner::step_fn inner::hook_attack( step_fn target )
{
	return ( step_fn )hook_calls( build::human_attack_call, ( void* )target );
}

inner::step_fn inner::hook_helicopter( step_fn target )
{
	return ( step_fn )hook_calls( build::helicopter_call, ( void* )target );
}

#else

using mk::registers;
using mk::word;

namespace
{
	void *          game_carry, *game_attack, *game_helicopter; // the engine's functions behind the hooks
	inner::carry_fn my_carry;
	inner::step_fn  my_attack, my_helicopter;

	void call_carry( void* v, float* point, float* direction )
	{
		registers r      = {};
		r.ecx            = word( point );
		r.eax            = word( direction );
		uint32_t stack[] = { word( v ) };
		mk::call( game_carry ? game_carry : fn<void*>( build::techn_carry ), r, stack, 1 );
	}

	void on_carry( registers* r )
	{
		my_carry( ( void* )r->stack[0], ( float* )r->ecx, ( float* )r->eax );
	}

	void STEP call_attack( void* h, float dt )
	{
		registers r      = {};
		r.eax            = word( h );
		r.xmm[0][0]      = dt;
		uint32_t stack[] = { word( dt ) };
		mk::call( game_attack, r, stack, 1 );
	}

	void on_attack( registers* r )
	{
		my_attack( ( void* )r->eax, std::bit_cast<float>( r->stack[0] ) );
	}

	// The engine steps every vehicle through this one, in fixed parts of 0.01 s.
	void STEP call_helicopter( void* v, float )
	{
		registers r = {};
		r.eax       = word( v );
		mk::call( game_helicopter, r );
	}

	void on_helicopter( registers* r )
	{
		my_helicopter( ( void* )r->eax, 0.01f );
	}

	template <size_t n>
	void* hook( const uintptr_t ( &sites )[n], void ( *handler )( registers* ), uint32_t pop )
	{
		void* stub = mk::register_hook( handler, pop );
		return stub ? inner::hook_sites( sites, n, stub ) : nullptr;
	}

	void* weapon_at( void* h, uint32_t index )
	{
		return at<char*>( h, build::human_weapons ) + index * build::human_weapon_size;
	}
} // namespace

void inner::fire_burst( void* v, void* weapon, uint32_t shots )
{
	registers r      = {};
	r.esi            = word( weapon );
	r.ecx            = shots;
	uint32_t stack[] = { word( v ) };
	mk::call( fn<void*>( build::techn_fire_burst ), r, stack, 1 );
}

void inner::fire_round( void* v, void* weapon )
{
	registers r      = {};
	r.eax            = word( weapon );
	r.edi            = word( v );
	uint32_t stack[] = { 0 };
	mk::call( fn<void*>( build::techn_fire_round ), r, stack, 1 );
}

void inner::carry( void* v, float point[4], float direction[4] )
{
	call_carry( v, point, direction );
}

void inner::turn( float matrix[16], float angle )
{
	float               s = sinf( angle ), c = cosf( angle );
	alignas( 16 ) float by[16] = { c, 0, -s, 0, 0, 1, 0, 0, s, 0, c, 0, 0, 0, 0, 1 };
	registers           r      = {};
	r.ecx = r.edx    = word( matrix );
	uint32_t stack[] = { word( &by[0] ) };
	mk::call( fn<void*>( build::techn_multiply ), r, stack, 1 );
}

float inner::map_edge( float x, float z )
{
	void* spec = mk::find( "i_gamespec", "gamespec" );
	if ( !spec )
	{
		return 1e9f;
	}
	const float* area = &at<float>( spec, build::gamespec_area );
	return fminf( fminf( x - area[0], area[2] - x ), fminf( z - area[1], area[3] - z ) );
}

int inner::aircraft( void* v )
{
	return at<uint8_t>( v, build::techn_aircraft ) ? 2 : 0;
}

void inner::free_gun( void* v )
{
	at<uint32_t>( v, build::techn_players_head ) = ~0u;
}

bool inner::players_head( void* v, uint32_t head )
{
	return at<uint32_t>( v, build::techn_players_head ) == head;
}

bool inner::steered( void* v )
{
	char* wheels = at<char*>( v, build::techn_wheels );
	for ( uint32_t i = 0; wheels && i < at<uint32_t>( v, build::techn_wheels + build::array_count ); ++i )
	{
		if ( at<uint8_t>( wheels + i * build::wheel_size, build::wheel_steers ) )
		{
			return true;
		}
	}
	return false;
}

bool inner::fights( void* v )
{
	return at<uint8_t>( v, build::techn_fights );
}

const float* inner::node_matrix( void* v, uint32_t node )
{
	void* all = nodes();
	if ( !all || node == ~0u )
	{
		return nullptr;
	}
	const float* matrix = slot<const float*( ENGINE* )( void*, uint32_t, uint32_t )>( all, build::nodes_vt_matrix )( all, at<uint32_t>( v, build::techn_model ), node );
	return matrix && matrix[15] > 0 ? matrix : nullptr; // all zeros for a part that the picture does not need
}

uint32_t inner::node_parent( void* v, uint32_t node )
{
	void* all = nodes();
	return all ? slot<uint32_t( ENGINE* )( void*, uint32_t, uint32_t )>( all, build::nodes_vt_parent )( all, at<uint32_t>( v, build::techn_model ), node ) : ~0u;
}

char* inner::sights( void* v, uint32_t group, uint32_t* count )
{
	char* in = at<char*>( v, build::techn_sight_groups ) + group * build::sight_group_size;
	*count   = at<uint32_t>( in, build::group_sights + build::array_count );
	return at<char*>( in, build::group_sights );
}

float inner::muzzle_speed( void* weapon_def, void* shell_def, uint32_t charge )
{
	float barrel = at<float>( shell_def, build::shell_def_barrel );
	return at<float>( shell_def, build::shell_def_speeds + charge * 4 ) * ( barrel > 0 ? at<float>( weapon_def, build::weapon_def_barrel ) / barrel : 1 );
}

float inner::reach( void*, void* shell_def )
{
	return at<float>( shell_def, build::shell_def_range );
}

float inner::flight_time( void* weapon_def, void* shell_def, float speed, float flat, float up, bool high_arc )
{
	registers r      = {};
	r.ecx            = word( weapon_def );
	r.edi            = word( shell_def );
	uint32_t stack[] = { word( speed ), at<uint32_t>( shell_def, build::shell_def_drop ), word( flat ), word( up ), at<uint32_t>( shell_def, build::shell_def_drag ), high_arc };
	return mk::call_xmm( fn<void*>( build::shell_flight_time ), r, stack, 6 );
}

bool inner::ray( const float line[8], void* skip, float point[3], void** unit )
{
	struct alignas( 16 )
	{
		float point[4], more[16];
		void* body;
		int   part, unknown;
		int   type; // 1 the ground, 2 a body
		float rest[4];
	} result = {};
	static_assert( offsetof( decltype( result ), body ) == 0x50 && sizeof result == 0x70 );
	void* coldet = mk::find( "i_coldet", "coldet" );
	if ( !coldet || !slot<bool( ENGINE* )( void*, const float*, void*, void*, uint32_t, uint32_t, void*, uint32_t )>( coldet, build::coldet_vt_ray )( coldet, line, &result, skip, 0, 0, nullptr, 0 ) )
	{
		return false;
	}
	memcpy( point, result.point, 3 * sizeof *point );
	*unit = result.type == 2 && result.body ? at<void*>( result.body, build::body_unit ) : nullptr;
	return true;
}

void* inner::selected( void* select )
{
	void* unit = at<void*>( select, build::select_current );
	return unit ? unit : at<void*>( select, build::select_own );
}

void inner::select( void* select, void* unit )
{
	slot<void( ENGINE* )( void*, void*, int )>( select, build::select_vt_set )( select, unit, 0 );
}

bool inner::waits( void* intereff )
{
	return at<uint8_t>( intereff, build::intereff_waits ) || !at<uint32_t>( intereff, build::intereff_truce );
}

void inner::free_view( void* gamecam, bool on )
{
	static void* left; // the crew view that this function switched off, by its object: it dies with the battle
	void*        crew = mk::find( "i_cocpits", "cocpits" );
	auto         go   = [&]( int outside ) { slot<void( ENGINE* )( void*, int )>( crew, build::cocpits_vt_go_out )( crew, outside ); };
	if ( on && crew && at<uint32_t>( gamecam, build::gamecam_mode ) >= 2 )
	{
		go( 1 );
		left = crew;
	}
	else if ( !on && left )
	{
		if ( left == crew && slot<uint8_t( ENGINE* )( void* )>( crew, build::cocpits_vt_outside )( crew ) )
		{
			go( 0 );
		}
		left = nullptr;
	}
}

bool inner::fit( void* h )
{
	return slot<bool( ENGINE* )( void*, int )>( h, build::human_vt_fit )( h, 0 ); // it does not read the argument
}

void inner::calm( void* h )
{
	at<float>( h, build::human_suppression ) = 0;
	at<uint8_t>( h, build::human_panic )     = 0;
	memset( &at<float>( h, build::human_fear ), 0, 4 * sizeof( float ) );
}

uint32_t inner::pose( void* animations, uint32_t animation )
{
	return at<uint32_t>( at<char*>( animations, build::animch_items ) + animation * build::animch_item_size, build::animch_item_pose );
}

void inner::reload( void* h, uint32_t weapon, uint32_t shell )
{
	registers r      = {};
	r.ecx            = weapon;
	r.edx            = shell;
	r.esi            = word( h );
	uint32_t stack[] = { 0 };
	mk::call( fn<void*>( build::human_reload ), r, stack, 1 );
}

void inner::muzzle( void* h, uint32_t weapon, float out[4] )
{
	registers           r        = {};
	alignas( 16 ) float place[4] = {};
	r.eax                        = word( weapon_at( h, weapon ) );
	r.ecx                        = word( h );
	r.edi                        = word( &place[0] );
	mk::call( fn<void*>( build::human_muzzle ), r );
	memcpy( out, place, sizeof place );
}

void inner::launch( void* h, uint32_t weapon )
{
	registers r      = {};
	r.esi            = word( h );
	uint32_t stack[] = { word( weapon_at( h, weapon ) ) };
	mk::call( fn<void*>( build::human_launch ), r, stack, 1 );
}

void inner::clear_target( void* h )
{
	at<void*>( h, build::human_target ) = nullptr;
}

void inner::set_busy( void* h, float seconds )
{
	at<float>( h, build::human_busy ) = seconds;
}

inner::carry_fn inner::hook_carry( carry_fn target )
{
	my_carry   = target;
	game_carry = hook( build::techn_carry_calls, on_carry, 4 );
	return game_carry ? call_carry : nullptr;
}

inner::step_fn inner::hook_attack( step_fn target )
{
	my_attack   = target;
	game_attack = hook( build::human_attack_call, on_attack, 4 );
	return game_attack ? call_attack : nullptr;
}

inner::step_fn inner::hook_helicopter( step_fn target )
{
	my_helicopter   = target;
	game_helicopter = hook( build::helicopter_call, on_helicopter, 0 );
	return game_helicopter ? call_helicopter : nullptr;
}

#endif
