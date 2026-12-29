// The game layer: units, the camera and the player's vehicle, built on the engine layer.
#include "build.h"
#include "inner.h"
#include "modkit.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <iterator>

using build::at;
using build::slot;

namespace
{
#ifdef _WIN64
	using aim_fn = void ( * )( void*, uint32_t, float*, float, float, float, uint8_t, uint8_t );
#else
	using aim_fn = void( ENGINE* )( void*, uint32_t, float*, float, uint8_t );
#endif
	using fire_fn  = bool( ENGINE* )( void*, uint32_t, uint32_t, uint32_t, void* );
	using hatch_fn = uint8_t( ENGINE* )( void*, uint32_t, uint8_t );
	using leave_fn = void( ENGINE* )( void*, void*, float, uint8_t, char );

	// What one player holds. Number 0 is the player at this PC, the others play over the network.
	struct hand
	{
		void* taken; // the vehicle he drives
		char  taken_name[64];
		int   taker; // the mod that has the vehicle or the soldier
		struct
		{
			uint32_t place, weapon; // he has this place of the crew, and this weapon of it
		} use;
		struct
		{
			uint32_t place, weapon;
			float    seconds;      // the request lasts this long: the weapon may need to load first
		} extra;                   // one shot asked for by vehicle_fire
		float             ripple;  // seconds until the next tube of a rocket launcher fires
		bool              turning; // the crew of a gun turns it towards the aim point
		gtm_vehicle_input input;
		float             fallen; // metres the shell falls on the way to the aim point, -1 when it cannot reach
		float             height; // metres over the ground he keeps his helicopter at
		float             wheel;  // the steering wheel now, -0.5..0.5
		float             stood;  // seconds since the taken gun last rolled
		void*             soldier;
		char              soldier_name[64];
		gtm_soldier_input walk;
		bool              held;    // the trigger, in the last step
		bool              sent;    // the loader gave the soldier the walk he is on
		float             goal[4]; // where that walk goes
		struct
		{
			float    target[3];
			uint32_t weapon;
			float    seconds; // until he gives up, or after the throw until he has the weapon in his hands again
			bool     gone;
		} grenade;
		int   fires, throws, rides; // how many the mod asked for
		void *rider, *ride;         // the last who got in or out, and the vehicle if in
		int   ride_place;
	};

	hand               hands[mk::max_players];
	thread_local hand* me = hands; // the engine steps soldiers on several threads

	bool other_has( void* unit )
	{
		return std::any_of( std::begin( hands ), std::end( hands ), [&]( hand& h ) { return &h != me && unit && ( h.taken == unit || h.soldier == unit ); } );
	}

	// The hand that has the unit, for as long as this object lives.
	struct holder
	{
		hand* before = me;
		explicit holder( void* unit )
		{
			for ( hand& h : hands )
			{
				me = unit && ( h.taken == unit || h.soldier == unit ) ? &h : me;
			}
		}
		~holder()
		{
			me = before;
		}
	};

	int            zoomer;               // the mod that set the field of view last
	float          zoomed_fov, game_fov; // what it set, and what the game had before
	uint32_t       main_place( void* v );
	inner::step_fn ai_drive;
	char*          physic; // adv_physic
	aim_fn         ai_aim;
	void ( *ai_plane )( void*, char*, float );
	inner::step_fn ai_helicopter;
	uint8_t ( *ai_avoid )( void*, float*, float*, float*, uint8_t* );
	fire_fn         ai_fire;
	hatch_fn        ai_hatch;
	leave_fn        ai_leave;
	inner::carry_fn ai_carry;
	inner::step_fn  ai_pillbox;
	uint8_t( ENGINE* ai_pace )( void*, int );

	float clamp( float value, float low, float high )
	{
		return value < low ? low : value > high ? high
		                                        : value;
	}

	float speed_of( void* v )
	{
		float *velocity = &at<float>( v, build::unit_velocity ), *forward = &at<float>( v, build::unit_forward );
		return velocity[0] * forward[0] + velocity[1] * forward[1] + velocity[2] * forward[2];
	}

	bool is_vehicle( void* v )
	{
		return v && mk::readable( v, build::unit_side + 4 ) && slot<char( ENGINE* )( void* )>( v, build::unit_vt_is_techn )( v );
	}

	// The level way to the aim point, or ahead without one.
	void way( void* v, float out[2] )
	{
		float *position = &at<float>( v, build::unit_position ), *forward = &at<float>( v, build::unit_forward );
		out[0] = me->input.aim ? me->input.target[0] - position[0] : forward[0] * 100;
		out[1] = me->input.aim ? me->input.target[2] - position[2] : forward[2] * 100;
	}

	char* place_of( void* v, uint32_t place )
	{
		return place < at<uint32_t>( v, build::techn_places + build::array_count ) ? at<char*>( v, build::techn_places ) + place * build::place_size : nullptr;
	}

	// The turret or mount a place turns, or null.
	void* head_of( void* v, uint32_t place )
	{
		char*    seat  = place_of( v, place );
		uint32_t index = seat ? at<uint32_t>( seat, build::place_head ) : ~0u;
		return index < at<uint32_t>( v, build::techn_heads + build::array_count ) ? at<char*>( v, build::techn_heads ) + index * build::head_size : nullptr;
	}

	// How many weapons turn with the head of a place.
	uint32_t mounted( void* v, uint32_t place )
	{
		void* head = head_of( v, place );
		return head ? at<uint32_t>( head, build::head_weapons + build::array_count ) : 0;
	}

	// The weapons of a place in the engine's order: first those on its head, then the others, such as smoke launchers.
	void* weapon_of( void* v, uint32_t place, uint32_t index )
	{
		uint32_t on_head = mounted( v, place );
		if ( index < on_head )
		{
			return at<void**>( head_of( v, place ), build::head_weapons )[index];
		}
		char* seat = place_of( v, place );
		return seat && index - on_head < at<uint32_t>( seat, build::place_weapons + build::array_count ) ? at<void**>( seat, build::place_weapons )[index - on_head] : nullptr;
	}

	// The turret that carries the mount of a place, such as a commander's machine gun, or null.
	void* carrier_of( void* v, uint32_t place )
	{
		void* head   = head_of( v, place );
		void* turret = head_of( v, main_place( v ) );
		if ( !head || !turret || head == turret )
		{
			return nullptr;
		}
		uint32_t node = at<uint32_t>( head, build::head_node );
		for ( int depth = 0; node != ~0u && depth < 16; ++depth )
		{
			node = inner::node_parent( v, node );
			if ( node == at<uint32_t>( turret, build::head_node ) )
			{
				return turret;
			}
		}
		return nullptr;
	}

	const char* name_of( void* weapon )
	{
		const char* name = at<const char*>( at<void*>( weapon, build::weapon_def ), build::weapon_def_name );
		return name ? name : "";
	}

	bool automatic( void* weapon )
	{
		return at<uint32_t>( at<void*>( weapon, build::weapon_def ), build::weapon_def_flags ) & 1;
	}

	bool manned( void* v, uint32_t place )
	{
		char* seat = place_of( v, place );
		void* man  = seat ? at<void*>( seat, build::place_soldier ) : nullptr;
		if ( void* head = head_of( v, place ) )
		{
			// a man without a weapon does not count for the game while he stands in his open hatch
			bool only_looks = !at<uint32_t>( head, build::head_weapons + build::array_count );
			return at<uint8_t>( head, build::head_manned ) || ( man && ( only_looks || inner::players_head( v, at<uint32_t>( seat, build::place_head ) ) ) && inner::fit( man ) );
		}
		return man && at<float>( man, build::human_health ) >= 0.5f;
	}

	// He is fit, but on the wrong side of the hatch for his weapon: hatch() moves him for the player.
	bool behind_hatch( void* v, uint32_t place )
	{
		char* seat   = place_of( v, place );
		void* man    = seat ? at<void*>( seat, build::place_soldier ) : nullptr;
		void* weapon = weapon_of( v, place, 0 );
		return man && weapon && head_of( v, place ) && at<uint8_t>( seat, build::place_out ) != at<uint8_t>( weapon, build::weapon_hatch ) && inner::fit( man ) && slot<bool( ENGINE* )( void* )>( man, build::human_vt_ready )( man );
	}

	// Seconds until the weapon holds a round. The loading animation of a missile takes minutes.
	float until_loaded( void* v, void* weapon )
	{
		uint32_t types = at<uint32_t>( v, build::techn_shells + build::array_count );
		if ( at<uint32_t>( weapon, build::weapon_loaded ) < types )
		{
			return 0;
		}
		float    left  = fmaxf( at<float>( weapon, build::weapon_fetch ), 0 ) + fmaxf( at<float>( weapon, build::weapon_reload ), 0 );
		uint32_t index = at<uint32_t>( weapon, build::weapon_motion );
		if ( index < at<uint32_t>( v, build::techn_motions + build::array_count ) )
		{
			char*    motion = at<char*>( v, build::techn_motions ) + index * build::motion_size;
			uint32_t steps  = at<uint32_t>( motion, build::motion_steps + build::array_count );
			if ( steps && at<uint32_t>( motion, build::motion_shell ) < types )
			{
				left = fmaxf( left, at<float>( at<char*>( motion, build::motion_steps ) + ( steps - 1 ) * build::motion_step_size, build::motion_step_start ) - at<float>( motion, build::motion_time ) );
			}
		}
		return left;
	}

	uint32_t place_named( void* v, const char* name )
	{
		return slot<uint32_t( ENGINE* )( void*, const char* )>( v, build::techn_vt_place )( v, name );
	}

	// The place that serves the main gun, else the first with a weapon it can aim.
	uint32_t main_place( void* v )
	{
		uint32_t gunner = place_named( v, "wp_gunner" );
		for ( uint32_t i = 0; !mounted( v, gunner ) && i < at<uint32_t>( v, build::techn_places + build::array_count ); ++i )
		{
			gunner = mounted( v, i ) ? i : gunner;
		}
		return gunner;
	}

	// A vehicle and a soldier keep their shell types in the same form: shells is techn_shells or human_shells.
	char* shell_at( void* owner, uintptr_t shells, uint32_t type )
	{
		return at<char*>( owner, shells ) + type * build::shell_size;
	}

	int rounds( void* owner, uint32_t type, uintptr_t shells = build::techn_shells )
	{
		char*    shell = shell_at( owner, shells, type );
		uint32_t total = at<uint32_t>( shell, build::shell_reserve );
		for ( uint32_t i = 0; i < at<uint32_t>( shell, build::shell_places ) && i < 8; ++i )
		{
			total += at<uint32_t>( shell, build::shell_places + 4 + i * 4 );
		}
		return ( int )total;
	}

	bool fits( void* owner, uint32_t type, void* weapon, uintptr_t shells = build::techn_shells )
	{
		const char* wanted = at<const char*>( at<void*>( shell_at( owner, shells, type ), build::shell_def ), build::shell_def_weapon );
		return wanted && !strcmp( wanted, name_of( weapon ) );
	}

	// The first shell type that fits the weapon and has rounds left.
	uint32_t shell_for( void* owner, void* weapon, uintptr_t shells = build::techn_shells )
	{
		for ( uint32_t i = 0; i < at<uint32_t>( owner, shells + build::array_count ); ++i )
		{
			if ( fits( owner, i, weapon, shells ) && rounds( owner, i, shells ) > 0 )
			{
				return i;
			}
		}
		return ~0u;
	}

	// The shell type the main gun uses: the round in it, else the one the crew loads, else the one fired last.
	uint32_t shell_in_use( void* owner, void* gun, uintptr_t shells = build::techn_shells )
	{
		uint32_t types = at<uint32_t>( owner, shells + build::array_count );
		for ( uintptr_t field : std::initializer_list<uintptr_t>{ build::weapon_loaded, build::weapon_loading, build::weapon_requested, build::weapon_last } )
		{
			if ( at<uint32_t>( gun, field ) < types )
			{
				return at<uint32_t>( gun, field );
			}
		}
		return ~0u;
	}

	// Metres the shell in use falls on its way along direction, from the engine's own flight tables, or -1 when it
	// cannot reach. Sets the strongest charge that gets there; head limits the elevation when it is not null.
	float fall( void* owner, void* gun, const float* direction, void* head, uintptr_t shells = build::techn_shells )
	{
		uint32_t shell  = shell_in_use( owner, gun, shells );
		void*    weapon = at<void*>( gun, build::weapon_def );
		void*    def    = shell != ~0u ? at<void*>( shell_at( owner, shells, shell ), build::shell_def ) : nullptr;
		if ( !def || !weapon )
		{
			return 0;
		}
		uint8_t  high    = at<uint32_t>( def, build::shell_def_flags ) >> 15 & 1;
		uint32_t charges = at<uint32_t>( def, build::shell_def_charges );
		float    flat    = sqrtf( direction[0] * direction[0] + direction[2] * direction[2] );
		// a howitzer cannot drop its shell on a near point: it fires straight at that
		for ( uint32_t i = 0; i < charges * ( high + 1u ); ++i )
		{
			uint32_t charge  = charges - 1 - i % charges;
			uint8_t  arc     = high && i < charges;
			float    speed   = inner::muzzle_speed( weapon, def, charge );
			float    seconds = inner::flight_time( weapon, def, speed, flat, direction[1], arc );
			float    drop    = 0.5f * fabsf( at<float>( def, build::shell_def_drop ) ) * seconds * seconds;
			float    down    = -atan2f( direction[1] + drop, flat );
			// a gun that fires only straight takes its last charge anyway: its hull may lean
			if ( seconds > 0 && ( ( !charge && !high ) || !head || ( down >= at<float>( head, build::head_highest ) && down <= at<float>( head, build::head_lowest ) ) ) )
			{
				at<uint32_t>( gun, build::weapon_charge ) = charge;
				return drop;
			}
		}
		return -1;
	}

	// The crew loads a shell only on request, and one round uses the request up: ask again.
	// The type is the player's choice, else the type fired last, else the first that has rounds.
	void keep_loaded( void* v, uint32_t place, uint32_t index )
	{
		void*    gun   = weapon_of( v, place, index );
		uint32_t types = at<uint32_t>( v, build::techn_shells + build::array_count );
		if ( at<uint32_t>( gun, build::weapon_loaded ) < types || at<uint32_t>( gun, build::weapon_requested ) < types )
		{
			return;
		}
		uint32_t shell = ( uint32_t )me->input.shell - 1;
		if ( shell >= types || !fits( v, shell, gun ) || rounds( v, shell ) <= 0 )
		{
			shell = at<uint32_t>( gun, build::weapon_last );
		}
		if ( shell >= types || rounds( v, shell ) <= 0 )
		{
			shell = shell_for( v, gun );
		}
		if ( shell < types )
		{
			uint32_t charge = at<uint32_t>( gun, build::weapon_charge );
			slot<void( ENGINE* )( void*, uint32_t, uint32_t, uint32_t, float, uint32_t, uint8_t )>( v, build::techn_vt_ammo )( v, place, index, shell, 0, charge, 0 );
		}
	}

	// The mount in use turns only a little on its turret: the turret follows the player too.
	bool leads( void* v )
	{
		return carrier_of( v, me->use.place ) && at<float>( head_of( v, me->use.place ), build::head_half ) < 3;
	}

	// Fires one round, or a burst of an automatic weapon. Returns false when the weapon cannot fire now.
	bool fire_weapon( void* v, uint32_t place, uint32_t index )
	{
		void* weapon                              = weapon_of( v, place, index );
		at<uint8_t>( v, build::techn_bombs_free ) = inner::aircraft( v ) != 0;
		keep_loaded( v, place, index );
		if ( at<uint32_t>( weapon, build::weapon_loaded ) >= at<uint32_t>( v, build::techn_shells + build::array_count ) || at<uint32_t>( weapon, build::weapon_pending ) )
		{
			return false;
		}
		uint32_t shots = automatic( weapon ) ? 5 : 1;
		if ( weapon != at<char*>( v, build::techn_weapons ) + at<uint32_t>( v, build::techn_main_weapon ) * build::techn_weapon_size )
		{
			inner::fire_burst( v, weapon, shots );
			return true;
		}
		// the engine's request reads the target of the main gun, and the player has none: do its steps here
		at<uint32_t>( weapon, build::weapon_shots + 4 ) = 0;
		at<void*>( weapon, build::weapon_target )       = nullptr;
		at<uint32_t>( weapon, build::weapon_pending )   = shots;
		at<float>( v, build::techn_fire_timer )         = 30.0f;
		inner::fire_round( v, weapon );
		return true;
	}

	// Pulls the trigger of a weapon and of its twins on the same head. Tubes of a rocket launcher fire one after the other.
	void trigger( void* v, uint32_t index )
	{
		const char* name = name_of( weapon_of( v, me->use.place, index ) );
		if ( index >= mounted( v, me->use.place ) )
		{
			fire_weapon( v, me->use.place, index );
			return;
		}
		for ( uint32_t i = 0; i < mounted( v, me->use.place ); ++i )
		{
			void* weapon = weapon_of( v, me->use.place, i );
			if ( strcmp( name_of( weapon ), name ) )
			{
				continue;
			}
			if ( automatic( weapon ) )
			{
				fire_weapon( v, me->use.place, i );
			}
			else if ( me->ripple <= 0 && fire_weapon( v, me->use.place, i ) )
			{
				me->ripple = 0.5f;
			}
		}
	}

	// The first weapon on the head that is of another kind than the one in use: the coaxial machine gun of a tank.
	uint32_t second_weapon( void* v )
	{
		const char* name = name_of( weapon_of( v, me->use.place, me->use.weapon ) );
		for ( uint32_t i = 0; i < mounted( v, me->use.place ); ++i )
		{
			if ( strcmp( name_of( weapon_of( v, me->use.place, i ) ), name ) )
			{
				return i;
			}
		}
		return ~0u;
	}

	// A mortar or a gun on a tripod: its crew turns it on the spot, or picks it up and carries it 15 m towards the aim
	// point, back or to a side.
	void lift( void* v, float ahead, float turn, bool to_aim, float dt )
	{
		float* position = &at<float>( v, build::unit_position );
		if ( to_aim )
		{
			inner::turn( &at<float>( v, build::unit_matrix ), -turn * dt );
			at<float>( v, build::techn_sleep_timer ) = -0.5f;
			return;
		}
		float look[2];
		way( v, look );
		float length = hypotf( look[0], look[1] );
		float go     = hypotf( ahead, turn );
		if ( go < 0.01f || length < 1 )
		{
			return;
		}
		look[0] /= length, look[1] /= length;
		float               side         = -turn;
		alignas( 16 ) float point[4]     = { position[0] + ( look[0] * ahead + look[1] * side ) / go * 15, position[1], position[2] + ( look[1] * ahead - look[0] * side ) / go * 15, position[3] };
		alignas( 16 ) float direction[4] = { look[0], 0, look[1], 0 };
		if ( void* land = mk::find( "i_landbase", "landbase" ) )
		{
			point[1] = slot<float( ENGINE* )( void*, float* )>( land, build::landbase_vt_height )( land, point );
		}
		inner::carry( v, point, direction );
	}

	// The crew of a towed gun turns it with the steering keys, or by itself when the aim point is outside the traverse,
	// and pushes it with the throttle.
	void roll( void* v, float dt )
	{
		if ( at<uint8_t>( v, build::techn_carried ) || at<uint8_t>( v, build::techn_pillbox ) )
		{
			me->turning = false;
			return;
		}
		uint32_t men  = at<uint32_t>( v, build::techn_men );
		float    turn = -clamp( me->input.steer, -1, 1 );
		float    push = clamp( me->input.throttle, -1, 1 );
		void*    head = head_of( v, me->use.place );
		float    off  = 0;
		if ( me->input.aim && head )
		{
			float *position = &at<float>( v, build::unit_position ), *forward = &at<float>( v, build::unit_forward ), *right = &at<float>( v, build::unit_forward + 0x10 );
			float  ahead = 0, side = 0;
			for ( int i = 0; i < 3; ++i )
			{
				ahead += ( me->input.target[i] - position[i] ) * forward[i];
				side += ( me->input.target[i] - position[i] ) * right[i];
			}
			off         = remainderf( atan2f( side, ahead ) - at<float>( head, build::head_middle ), 6.2831853f );
			me->turning = fabsf( off ) > at<float>( head, build::head_half ) * ( me->turning ? 0.3f : 0.98f );
		}
		else
		{
			me->turning = false;
		}
		if ( me->turning && turn == 0 && push == 0 )
		{
			turn = off > 0 ? -1.0f : 1.0f;
		}
		if ( at<uint8_t>( v, build::techn_immobile ) )
		{
			me->turning = me->turning && push == 0 && me->input.steer == 0 && !at<uint8_t>( v, build::techn_fixed );
			lift( v, push, me->turning || me->input.steer != 0 ? turn : 0, me->turning, dt );
			return;
		}
		turn                                      = men >= at<uint32_t>( v, build::techn_turn_men ) ? turn : 0;
		push                                      = men >= at<uint32_t>( v, build::techn_push_men ) ? push : 0;
		bool rolls                                = fabsf( turn ) > 0.01f || fabsf( push ) > 0.01f;
		at<uint8_t>( v, build::techn_rolling )    = rolls;
		at<float>( v, build::techn_stood )        = rolls ? 0.0f : me->stood; // an order of the squad to move holds it at 0
		at<uint8_t>( v, build::techn_small_turn ) = 0;
		at<float>( v, build::techn_roll_turn )    = turn * 0.5f;
		at<float>( v, build::techn_roll_speed )   = push * at<float>( v, build::techn_push_speed );
		at<float>( v, build::techn_brake )        = rolls ? 0.0f : 1.0f;
		if ( rolls )
		{
			at<float>( v, build::techn_trails_time ) = 3.0f;
			at<float>( v, build::techn_sleep_timer ) = 0;
			at<uint8_t>( v, build::techn_asleep )    = 0;
		}
	}

	// Runs in the flight step, after the AI has chosen where the plane goes.
	void plane( void* v, char* command, float dt )
	{
		holder of( v );
		if ( v == me->taken && me->input.aim && !at<uint32_t>( v, build::techn_flight ) )
		{
			float* position = &at<float>( v, build::unit_position );
			float  way[4]   = { me->input.target[0] - position[0], me->input.target[1] - position[1], me->input.target[2] - position[2], 0 };
			if ( inner::map_edge( position[0], position[2] ) < 0 )
			{
				// beyond the edge it turns back: up the slope of the distance
				way[0] = inner::map_edge( position[0] + 50, position[2] ) - inner::map_edge( position[0] - 50, position[2] );
				way[2] = inner::map_edge( position[0], position[2] + 50 ) - inner::map_edge( position[0], position[2] - 50 );
				way[1] = 0;
			}
			float length = sqrtf( way[0] * way[0] + way[1] * way[1] + way[2] * way[2] );
			for ( int i = 0; i < 4 && length > 0.01f; ++i )
			{
				at<float>( command, build::plane_direction + ( uintptr_t )i * 4 ) = way[i] / length;
			}
			at<float>( command, build::plane_speed )           = at<float>( v, build::techn_cruise ) * ( 1 + 0.2f * clamp( me->input.throttle, -1, 1 ) );
			at<float>( command, build::plane_roll )            = 0;
			at<float>( command, build::plane_roll + 4 )        = 0;
			at<uint16_t>( command, build::plane_by_direction ) = 1; // and the ground avoidance stays on
		}
		ai_plane( v, command, dt );
	}

	void STEP helicopter( void* v, float dt )
	{
		holder of( v );
		if ( v == me->taken && inner::aircraft( v ) && !at<uint32_t>( v, build::techn_flight ) )
		{
			float *position = &at<float>( v, build::unit_position ), *goal = &at<float>( v, build::techn_flight_point );
			float  ahead[2];
			way( v, ahead );
			float length = hypotf( ahead[0], ahead[1] );
			float go = clamp( me->input.throttle, -1, 1 ) * 300, side = clamp( me->input.steer, -1, 1 ) * 150;
			if ( length > 1 )
			{
				goal[0] = position[0] + ( ahead[0] * go + ahead[1] * side ) / length;
				goal[2] = position[2] + ( ahead[1] * go - ahead[0] * side ) / length;
			}
			goal[1]                                    = position[1];
			me->height                                 = clamp( me->height + clamp( me->input.brake, -1, 1 ) * 15 * dt, 8, 400 );
			at<float>( v, build::techn_flight_height ) = me->height;
			at<uint8_t>( v, build::techn_hover )       = 1;
		}
		ai_helicopter( v, dt );
	}

	// The nose follows the player's aim, wherever the helicopter goes.
	uint8_t avoid( void* v, float* point, float* over_ground, float* nose, uint8_t* ground )
	{
		holder  of( v );
		uint8_t danger = ai_avoid( v, point, over_ground, nose, ground );
		if ( v == me->taken && me->input.aim && !at<uint32_t>( v, build::techn_flight ) )
		{
			nose[0] = me->input.target[0] - at<float>( v, build::unit_position );
			nose[2] = me->input.target[2] - at<float>( v, build::unit_position + 8 );
		}
		return danger;
	}

	// Runs in the vehicle's simulation step, right after its AI driver and before the physics.
	// Turns a head. A short hold: the crew takes the turret back when the mod stops sending input.
	void aim( void* v, uint32_t place, float direction[4] )
	{
#ifdef _WIN64
		ai_aim( v, place, direction, 0.25f, 0, 0, 1, 0 );
#else
		ai_aim( v, place, direction, 0.25f, 1 );
#endif
	}

	void apply( void* v, float dt )
	{
		uint32_t tracks  = at<uint32_t>( v, build::techn_track_count );
		bool     steered = inner::steered( v );
		if ( at<uint8_t>( v, build::techn_manual ) || at<uint8_t>( v, build::techn_immobile ) )
		{
			roll( v, dt );
		}
		else if ( at<uint8_t>( v, build::techn_driver_present ) && !inner::aircraft( v ) )
		{
			float throttle = clamp( me->input.throttle, -1, 1 );
			float steer    = clamp( me->input.steer, -1, 1 );
			bool  drive    = fabsf( throttle ) > 0.01f;
			// a tracked vehicle turns on the spot in first gear when there is no throttle; one with steered wheels cannot
			bool turn                                         = fabsf( steer ) > 0.01f && tracks && !steered;
			at<uint8_t>( v, build::techn_engine_request )     = 1;
			at<uint8_t>( v, build::techn_engine_request + 1 ) = 1;
			at<uint8_t>( v, build::techn_starter )            = !at<uint8_t>( v, build::techn_running );
			at<int32_t>( v, build::techn_direction )          = throttle < -0.01f ? -1 : drive || turn ? 1
			                                                                                           : 0;
			at<float>( v, build::techn_gas )                  = drive ? fabsf( throttle ) : turn ? 1.0f
			                                                                                     : 0.1f;
			at<float>( v, build::techn_clutch )               = drive || turn ? 0.0f : 1.0f;
			at<float>( v, build::techn_brake )                = clamp( me->input.brake, 0, 1 );
			// the wheels turn at the pace of the crew AI and as far
			me->wheel                          = clamp( steer * 0.5f, me->wheel - dt, me->wheel + dt );
			at<float>( v, build::techn_steer ) = steered ? me->wheel : steer;
			// a pulled lever slows its track; below zero it brakes or reverses it. A clutch-brake gearbox (KV) turns only below zero
			float pull = 1.0f - ( drive ? 1.5f : 2.0f ) * fabsf( steer );
			if ( steered )
			{
				// a half-track that stands does not reverse a track against its wheels
				pull = fmaxf( pull, 0.3f - 1.3f * clamp( fabsf( speed_of( v ) ) * 0.667f, 0, 1 ) );
			}
			at<float>( v, build::techn_lever_left )  = steer < 0 ? pull : 1.0f;
			at<float>( v, build::techn_lever_right ) = steer > 0 ? pull : 1.0f;
			at<float>( v, build::techn_sleep_timer ) = 0;
			at<uint8_t>( v, build::techn_asleep )    = 0;
		}
		if ( me->extra.seconds > 0 && manned( v, me->extra.place ) && fire_weapon( v, me->extra.place, me->extra.weapon ) )
		{
			me->extra.seconds = 0;
		}
		void* gun = weapon_of( v, me->use.place, me->use.weapon );
		if ( gun && ai_hatch && head_of( v, me->use.place ) )
		{
			ai_hatch( v, me->use.place, at<uint8_t>( gun, build::weapon_hatch ) );
		}
		if ( !gun || at<uint8_t>( v, build::techn_carried ) || !manned( v, me->use.place ) )
		{
			return;
		}
		void* head = head_of( v, me->use.place );
		float muzzle[4];
		if ( me->input.aim && head && slot<bool( ENGINE* )( void*, uint32_t, uint32_t, float* )>( v, build::techn_vt_muzzle )( v, me->use.place, me->use.weapon, muzzle ) )
		{
			float direction[4] = { me->input.target[0] - muzzle[0], me->input.target[1] - muzzle[1], me->input.target[2] - muzzle[2], 0 };
			float range        = sqrtf( direction[0] * direction[0] + direction[1] * direction[1] + direction[2] * direction[2] );
			// the gun fires along its axis: aim above the point by what the shell falls on the way, as the crew AI does
			me->fallen = me->input.aim == 2 ? 0 : fall( v, gun, direction, head );
			direction[1] += me->fallen > 0 ? me->fallen : 0;
			aim( v, me->use.place, direction );
			if ( leads( v ) )
			{
				aim( v, main_place( v ), direction );
			}
			slot<void( ENGINE* )( void*, uint32_t, float )>( v, build::techn_vt_range )( v, me->use.place, range );
		}
		keep_loaded( v, me->use.place, me->use.weapon );
		if ( me->input.fire )
		{
			trigger( v, me->use.weapon );
		}
		uint32_t second = me->input.fire_secondary ? second_weapon( v ) : ~0u;
		if ( second != ~0u )
		{
			trigger( v, second );
		}
	}

	void step( void* techn, float dt )
	{
		holder of( techn );
		if ( techn == me->taken )
		{
			if ( inner::aircraft( techn ) && at<uint32_t>( techn, build::techn_task ) == 1 )
			{
				at<uint32_t>( techn, build::techn_task ) = 2; // an aircraft without an order waits in the air or beyond the edge
			}
			me->ripple -= dt;
			me->extra.seconds -= dt;
			apply( techn, dt );
		}
	}

	void STEP drive( void* techn, float dt )
	{
		holder of( techn );
		if ( techn == me->taken )
		{
			me->stood = at<float>( techn, build::techn_stood );
			inner::free_gun( techn );
		}
		ai_drive( techn, dt );
		step( techn, dt );
	}

	void STEP pillbox( void* techn, float dt )
	{
		holder of( techn );
		ai_pillbox( techn, dt );
		step( techn, dt );
	}

	// The crew AI aims and fires through these two vtable slots. It must not fight the player, but the rest of the crew
	// goes on: two places can share one head.
	bool players( void* techn, uint32_t other )
	{
		return techn == me->taken && ( other == me->use.place || ( head_of( techn, other ) && head_of( techn, other ) == head_of( techn, me->use.place ) ) );
	}

	bool keeps_aim( void* techn, uint32_t from )
	{
		return players( techn, from ) || ( techn == me->taken && leads( techn ) && head_of( techn, from ) == carrier_of( techn, me->use.place ) );
	}

#ifdef _WIN64
	void aim_guard( void* techn, uint32_t from, float* direction, float hold, float amplitude, float rate, uint8_t no_wait, uint8_t hold_elevation )
	{
		holder of( techn );
		if ( !keeps_aim( techn, from ) )
		{
			ai_aim( techn, from, direction, hold, amplitude, rate, no_wait, hold_elevation );
		}
	}
#else
	void ENGINE aim_guard( void* techn, uint32_t from, float* direction, float hold, uint8_t no_wait )
	{
		holder of( techn );
		if ( !keeps_aim( techn, from ) )
		{
			ai_aim( techn, from, direction, hold, no_wait );
		}
	}
#endif

	uint8_t ENGINE hatch_guard( void* techn, uint32_t place, uint8_t out )
	{
		holder of( techn );
		return techn == me->taken && place == me->use.place && head_of( techn, place ) ? at<uint8_t>( place_of( techn, place ), build::place_out ) : ai_hatch( techn, place, out );
	}

	// A squad under way carries its mortar on, step after step: the crew would never set it up for the player.
	void carry_guard( void* techn, float* point, float* direction )
	{
		holder of( techn );
		if ( techn != me->taken )
		{
			ai_carry( techn, point, direction );
		}
	}

	// The AI of a squad sends its men out of a carrier: the driver and the men at the weapons stay with the player.
	bool stays( void* techn, uint32_t seat )
	{
		char* place     = place_of( techn, seat );
		bool  passenger = !place || at<uint32_t>( place, build::place_flags ) & 0x400 || at<uint32_t>( place, build::place_kind ) == 5;
		return ( !passenger || mounted( techn, seat ) ) && !at<uint8_t>( techn, build::techn_given_up );
	}

	void ENGINE leave_guard( void* man, void* techn, float delay, uint8_t at_exit, char force )
	{
		holder of( techn );
		int    seat = -1;
		if ( techn && techn == me->taken && !force && slot<void*( ENGINE* )( void*, int* )>( man, build::unit_vt_vehicle )( man, &seat ) == techn && stays( techn, ( uint32_t )seat ) )
		{
			return;
		}
		ai_leave( man, techn, delay, at_exit, force );
	}

	bool ENGINE fire_guard( void* techn, uint32_t from, uint32_t index, uint32_t shots, void* target )
	{
		holder of( techn );
		return players( techn, from ) ? false : ai_fire( techn, from, index, shots, target );
	}

	// The player's soldier. He gets orders in the form the game's own code gives them, each for about a second,
	// so his AI has him back when the mod stops, when he dies and when he mounts a vehicle.
	inner::step_fn ai_think, ai_attack;

	constexpr uint32_t pose_stay = 0x1, pose_lie = 0x2, pose_move = 0x4, pose_fast = 0x8, pose_still = 0x10, pose_dead = 0x100;
	constexpr uint32_t pose_fire = 0x20 | 0x100000, pose_throw = 0x400;
	constexpr uint32_t pose_under_fire = 0x40;
	constexpr uint32_t pose_panic      = 0x40000;                                     // order() ends it: a soldier in panic can be taken
	constexpr uint32_t pose_unfit      = 0x200 | 0x800 | 0x1000 | 0x20000 | 0x200000; // swims, gives up, wounded, burns, stunned

	bool able( void* h )
	{
		return at<uint8_t>( h, build::human_on_foot ) && !at<void*>( h, build::human_vehicle ) && !at<uint8_t>( h, build::human_scripted ) && at<float>( h, build::human_health ) >= 0.5f && !( at<uint32_t>( h, build::human_pose ) & ( pose_dead | pose_unfit ) );
	}

	char* soldiers_weapon( void* h, uint32_t index )
	{
		return index < at<uint32_t>( h, build::human_weapons + build::array_count ) ? at<char*>( h, build::human_weapons ) + index * build::human_weapon_size : nullptr;
	}

	// Asks for a round when the weapon has none and none is on its way.
	void reload( void* h, uint32_t index )
	{
		char*    weapon = soldiers_weapon( h, index );
		uint32_t types  = at<uint32_t>( h, build::human_shells + build::array_count );
		uint32_t shell  = at<uint32_t>( weapon, build::weapon_loaded ) < types || at<uint32_t>( weapon, build::weapon_loading ) < types ? types : shell_for( h, weapon, build::human_shells );
		if ( shell < types )
		{
			inner::reload( h, index, shell );
		}
	}

	// Turns him so that a shot of the weapon lands at the target.
	void point_at( void* h, uint32_t index, const float* target )
	{
		float muzzle[4];
		inner::muzzle( h, index, muzzle );
		float aim[4] = { target[0] - muzzle[0], target[1] - muzzle[1], target[2] - muzzle[2], 0 };
		float drop   = fall( h, soldiers_weapon( h, index ), aim, nullptr, build::human_shells );
		aim[1] += drop > 0 ? drop : 0;
		memcpy( &at<float>( h, build::human_aim ), aim, sizeof aim );
		at<float>( h, build::human_aim_hold )  = 1;
		at<uint8_t>( h, build::human_turning ) = 0;
	}

	// The step's attack part, on the main thread. The engine's own throw needs a target unit, and the player aims at a
	// point: play its animation (pose) and let go of the grenade at the marked moment.
	void STEP attack( void* h, float dt )
	{
		holder of( h );
		if ( h == me->soldier && me->grenade.seconds > 0 && !me->grenade.gone && able( h ) )
		{
			void*    player    = at<void*>( physic, build::human_animations );
			uint32_t animation = at<uint32_t>( h, build::human_animation );
			auto     value     = [&]( uintptr_t s ) { return slot<float( ENGINE* )( void*, uint32_t )>( player, s )( player, animation ); };
			char*    weapon    = soldiers_weapon( h, me->grenade.weapon );
			if ( inner::pose( player, animation ) & pose_throw && value( build::animch_vt_time ) >= 0 && value( build::animch_vt_time ) > value( build::animch_vt_marker ) )
			{
				uint32_t shots = at<uint32_t>( weapon, build::weapon_shots );
				point_at( h, me->grenade.weapon, me->grenade.target );
				inner::launch( h, me->grenade.weapon );
				me->grenade.gone    = at<uint32_t>( weapon, build::weapon_shots ) != shots;
				me->grenade.seconds = me->grenade.gone ? 1.5f : me->grenade.seconds;
			}
		}
		ai_attack( h, dt );
	}

	// Runs before the soldier's think.
	void order( void* h )
	{
		if ( at<void*>( h, build::human_target ) )
		{
			inner::clear_target( h );
		}
		at<float>( h, build::human_target_pause ) = 1;
		inner::calm( h ); // the player's soldier obeys under fire too
		at<uint32_t>( h, build::human_weapon )   = 0;
		at<uint8_t>( h, build::human_secondary ) = 0;

		float* position = &at<float>( h, build::unit_position );
		float  length   = sqrtf( me->walk.move[0] * me->walk.move[0] + me->walk.move[2] * me->walk.move[2] );
		if ( length > 0.01f && !me->walk.fire && me->grenade.seconds <= 0 )
		{
			// a new point makes the game trace a path: move it only when it is 2 m off
			float ahead[2] = { position[0] + me->walk.move[0] / length * 8, position[2] + me->walk.move[2] / length * 8 };
			if ( !me->sent || fabsf( ahead[0] - me->goal[0] ) + fabsf( ahead[1] - me->goal[2] ) > 2 )
			{
				me->goal[0] = ahead[0], me->goal[1] = position[1], me->goal[2] = ahead[1], me->goal[3] = position[3];
			}
			memcpy( &at<float>( h, build::human_goal ), me->goal, sizeof me->goal );
			at<float>( h, build::human_fire_pose ) = 0; // he does not wait in the firing pose
			inner::set_busy( h, 0.5f );
			me->sent = true;
		}
		else if ( me->sent )
		{
			at<float>( h, build::human_busy ) = -1;
			me->sent                          = false;
		}

		if ( me->grenade.seconds > 0 )
		{
			if ( !me->grenade.gone )
			{
				reload( h, me->grenade.weapon );
				point_at( h, me->grenade.weapon, me->grenade.target );
			}
			return;
		}
		char* weapon = soldiers_weapon( h, 0 );
		if ( !weapon )
		{
			return;
		}
		reload( h, 0 );
		bool firing = me->held;
		me->held    = me->walk.aim && me->walk.fire;
		if ( me->walk.aim )
		{
			point_at( h, 0, me->walk.target );
			if ( me->walk.fire )
			{
				if ( !firing )
				{
					at<uint32_t>( weapon, build::weapon_shots + 4 ) = 0; // the count of a burst: it spreads the shots
				}
				at<float>( h, build::human_fire_pose ) = 1;
				// the weapon update fires it when the firing pose is reached, and drops it until then
				if ( at<uint32_t>( weapon, build::weapon_loaded ) < at<uint32_t>( h, build::human_shells + build::array_count ) )
				{
					at<uint32_t>( weapon, build::weapon_pending ) = 1;
				}
			}
		}
	}

	// Runs after the think, which has chosen the pose and gait for this step.
	void pose( void* h )
	{
		uint32_t& bits = at<uint32_t>( h, build::human_pose );
		if ( bits & ( pose_dead | pose_unfit | pose_panic ) )
		{
			return;
		}
		bits = ( bits & ~( pose_stay | pose_lie ) ) | ( me->walk.prone ? pose_lie : pose_stay );
		if ( me->grenade.seconds > 0 )
		{
			// he faces the point with the grenade in his hand, then throws
			bool ready = me->grenade.gone || ( at<uint8_t>( h, build::human_aimed ) && at<uint32_t>( soldiers_weapon( h, me->grenade.weapon ), build::weapon_loaded ) < at<uint32_t>( h, build::human_shells + build::array_count ) );
			bits       = ( bits & ~( pose_move | pose_fast | pose_fire ) ) | ( ready ? pose_throw : 0 );
		}
		if ( me->sent )
		{
			// walk is stay + move, crawl is lie + move. Stay + fast fits two animations: a jog of 3 m/s and, with
			// "under fire", the sprint of 4.5 m/s. Without that bit the game takes either
			bits = ( bits & ~( pose_move | pose_fast | pose_still | pose_under_fire ) ) | ( me->walk.run ? pose_fast | pose_under_fire : pose_move ) | ( me->walk.prone ? pose_move : 0 );
		}
	}

	void STEP think( void* h, float dt )
	{
		holder of( h );
		bool   mine = h == me->soldier && able( h );
		if ( mine )
		{
			me->grenade.seconds -= dt;
			order( h );
		}
		ai_think( h, dt );
		if ( mine )
		{
			pose( h );
		}
	}

	// A mission script speeds a calm time up for the commander. Nobody can drive at ten times the speed.
	uint8_t ENGINE pace_guard( void* face, int mode )
	{
		return mode == 2 && ( mk::vehicle_taken() || mk::soldier_taken() ) ? 1 : ai_pace( face, mode );
	}

	void normal_speed()
	{
		void* face = mk::find( "i_intereff", "intereff" );
		void* spec = mk::find( "i_gamespec", "gamespec" );
		if ( face && spec && slot<int( ENGINE* )( void* )>( spec, build::gamespec_vt_speed )( spec ) > 0 )
		{
			at<uint32_t>( face, build::intereff_speed_up ) = 0;
			slot<void( ENGINE* )( void*, int )>( spec, build::gamespec_vt_set_speed )( spec, 0 );
		}
	}

#ifndef _WIN64
	// Steel Armor: the crew leaves the work of the player's man to the game's own controls, but not in a vehicle that a mod drives.
	uint8_t( ENGINE* is_player )( void* );

	uint8_t ENGINE player_guard( void* h )
	{
		void*  v = at<void*>( h, build::human_vehicle );
		holder of( v );
		return v && v == me->taken ? 0 : is_player( h );
	}
#endif

	bool install()
	{
		if ( ai_drive )
		{
			return true;
		}
		physic = ( char* )mk::units_library();
		if ( !physic )
		{
			return false;
		}
		// first the hook that says whether all are in place: a second try must not hook the hooks
		ai_drive = ( inner::step_fn )inner::hook_calls( build::techn_drive_calls, ( void* )drive );
		if ( !ai_drive )
		{
			mk::log( "cannot hook the vehicle step: the AI keeps them" );
			return false;
		}
		if ( void* face = mk::find( "i_intereff", "intereff" ) )
		{
			ai_pace = ( uint8_t( ENGINE* )( void*, int ) )mk::hook_vtable( at<void*>( face, 0 ), build::intereff_vt_pace, ( void* )pace_guard );
		}
#ifndef _WIN64
		status::guards();
#endif
		void* vtable = build::address( physic, build::techn_vtable );
		void* humans = build::address( physic, build::human_vtable );
		ai_aim       = ( aim_fn )mk::hook_vtable( vtable, build::techn_vt_aim, ( void* )aim_guard );
		ai_fire      = ( fire_fn )mk::hook_vtable( vtable, build::techn_vt_fire, ( void* )fire_guard );
		ai_hatch     = ( hatch_fn )mk::hook_vtable( vtable, build::techn_vt_hatch, ( void* )hatch_guard );
		ai_leave     = ( leave_fn )mk::hook_vtable( humans, build::human_vt_leave, ( void* )leave_guard );
#ifndef _WIN64
		is_player = ( uint8_t( ENGINE* )( void* ) )mk::hook_vtable( humans, build::human_vt_is_player, ( void* )player_guard );
#endif
#ifdef _WIN64
		ai_pillbox = ( inner::step_fn )mk::hook_call( build::address( physic, build::techn_pillbox_call ), ( void* )pillbox );
#else
		ai_pillbox = ( inner::step_fn )inner::hook_calls( build::techn_pillbox_call, ( void* )pillbox );
#endif
		ai_carry      = inner::hook_carry( carry_guard );
		ai_think      = ( inner::step_fn )inner::hook_calls( build::human_think_calls, ( void* )think );
		ai_attack     = inner::hook_attack( attack );
		ai_plane      = ( void ( * )( void*, char*, float ) )inner::hook_calls( build::plane_steer_call, ( void* )plane );
		ai_helicopter = inner::hook_helicopter( helicopter );
		ai_avoid      = ( uint8_t ( * )( void*, float*, float*, float*, uint8_t* ) )inner::hook_calls( build::helicopter_avoid, ( void* )avoid );
		if ( !ai_think )
		{
			mk::log( "cannot hook the step of the soldiers: the AI keeps them" );
		}
		return true;
	}
} // namespace

int mk::units( const char* cls, void** out, int max )
{
	void*  manager = objman();
	auto   objects = manager ? at<void**>( manager, build::objman_objects ) : nullptr;
	size_t length  = strlen( cls );
	int    found   = 0;
	for ( uint32_t i = 0; objects && i < at<uint32_t>( manager, build::objman_object_count ); ++i )
	{
		const char* name = objects[i] ? &at<char>( objects[i], build::object_name ) : "";
		if ( !strncmp( name, cls, length ) && name[length] == ':' && found++ < max )
		{
			out[found - 1] = objects[i];
		}
	}
	return found;
}

void* mk::unit_at( const char* cls, int index )
{
	static void*     list[4096]; // a mod asks for one index after the other, so read the objects once for each round
	static char      listed[32];
	static int       count;
	static ULONGLONG read; // the units of an older battle are gone
	if ( index <= 0 || strcmp( listed, cls ) || GetTickCount64() - read > 100 )
	{
		read = GetTickCount64();
		snprintf( listed, sizeof listed, "%s", cls );
		count = units( cls, list, ( int )std::size( list ) );
	}
	return index >= 0 && index < count && index < ( int )std::size( list ) ? list[index] : nullptr;
}

void* mk::selected()
{
	void* select = find( "i_select", "select" );
	return select ? inner::selected( select ) : nullptr;
}

void mk::select( void* unit )
{
	if ( void* object = find( "i_select", "select" ) )
	{
		inner::select( object, unit );
	}
}

// The vehicle a unit is, or the one a soldier sits in. Null for a soldier on foot.
void* mk::vehicle_of( void* unit )
{
	if ( !unit )
	{
		return nullptr;
	}
	if ( slot<char( ENGINE* )( void* )>( unit, build::unit_vt_is_techn )( unit ) )
	{
		return unit;
	}
	int seat;
	return slot<char( ENGINE* )( void* )>( unit, build::unit_vt_is_human )( unit ) ? slot<void*( ENGINE* )( void*, int* )>( unit, build::unit_vt_vehicle )( unit, &seat ) : nullptr;
}

namespace
{
	bool map_shown()
	{
		void* map = mk::find( "i_mapeff", "mapeff" );
		return map && at<uint8_t>( map, build::mapeff_shown );
	}
} // namespace

int mk::in_battle()
{
	void* face = find( "i_intereff", "intereff" );
	if ( !face || map_shown() || menu_open() )
	{
		return 0;
	}
	uint32_t mode = build::intereff_mode == build::none ? 1 : at<uint32_t>( face, build::intereff_mode ); // without its place the other signs decide
	return ( mode == 1 || mode == 2 ) && !inner::waits( face ) && !at<uint8_t>( face, build::intereff_menu ) && !at<uint16_t>( face, build::intereff_deployment ) && !at<uint8_t>( face, build::intereff_ended ) && !at<uint32_t>( face, build::intereff_leaving );
}

const char* mk::unit_name( void* unit )
{
	return unit ? at<const char*>( unit, build::unit_name ) : "";
}

int mk::unit_is_players( void* unit )
{
	void* gamespec = find( "i_gamespec", "gamespec" );
	return unit && gamespec && at<uint32_t>( unit, build::unit_side ) == at<uint32_t>( gamespec, build::gamespec_player_side );
}

int mk::vehicle_take( void* vehicle )
{
	gtm_vehicle_state state;
	if ( session( -1 ) & GTM_NO_CONTROL || other_has( vehicle ) || vehicle_state( vehicle, &state ) || !state.alive || !install() || ( vehicle_kind( vehicle ) == GTM_PLANE && !ai_plane ) || ( vehicle_kind( vehicle ) == GTM_HELICOPTER && !( ai_helicopter && ai_avoid ) ) )
	{
		return -1;
	}
	me->input  = {};
	me->use    = { main_place( vehicle ), 0 };
	me->extra  = {};
	me->wheel  = 0;
	me->fallen = 0;
	me->height = at<float>( vehicle, build::techn_flight_height );
	me->taken  = vehicle;
	me->taker  = mod_calling( __builtin_return_address( 0 ) );
	snprintf( me->taken_name, sizeof me->taken_name, "%s", unit_name( vehicle ) );
	normal_speed();
	for ( uint32_t i = 0; char* seat = place_of( vehicle, i ); ++i )
	{
		// an order to get out from before does not count
		void* man = at<void*>( seat, build::place_soldier );
		if ( man && stays( vehicle, i ) )
		{
			at<uint8_t>( man, build::human_leaving ) = 0;
		}
	}
	return 0;
}

int mk::vehicle_kind( void* v )
{
	if ( !is_vehicle( v ) )
	{
		return -1;
	}
	if ( int air = inner::aircraft( v ) )
	{
		return air == 2 ? GTM_HELICOPTER : GTM_PLANE;
	}
	if ( at<uint8_t>( v, build::techn_manual ) || at<uint8_t>( v, build::techn_immobile ) || !at<uint32_t>( v, build::techn_top_gear ) )
	{
		return GTM_GUN;
	}
	bool steered = inner::steered( v );
	return !at<uint32_t>( v, build::techn_track_count ) ? GTM_WHEELED : steered ? GTM_HALF_TRACK
	                                                                            : GTM_TRACKED;
}

void mk::vehicle_release()
{
	if ( void* v = vehicle_taken() )
	{
		at<uint8_t>( v, build::techn_bombs_free ) = 0;
	}
	me->taken = nullptr;
}

void* mk::vehicle_taken()
{
	// the engine frees the vehicle when the battle ends: its name no longer finds it then
	if ( me->taken && find( "i_techn", me->taken_name ) != me->taken )
	{
		me->taken = nullptr;
	}
	return me->taken;
}

void mk::vehicle_input( const gtm_vehicle_input* in )
{
	me->input = *in;
}

bool mk::weapon_now( void* v, void** weapon, void** shell_def )
{
	if ( !is_vehicle( v ) )
	{
		return false;
	}
	*weapon        = v == me->taken ? weapon_of( v, me->use.place, me->use.weapon ) : weapon_of( v, main_place( v ), 0 );
	uint32_t shell = *weapon ? shell_in_use( v, *weapon ) : ~0u;
	shell          = *weapon && shell == ~0u ? shell_for( v, *weapon ) : shell;
	*shell_def     = shell != ~0u ? at<void*>( shell_at( v, build::techn_shells, shell ), build::shell_def ) : nullptr;
	return *weapon && *shell_def && at<void*>( *weapon, build::weapon_def );
}

int mk::vehicle_state( void* v, gtm_vehicle_state* out )
{
	if ( !is_vehicle( v ) )
	{
		return -1;
	}
	*out = {};
	memcpy( out->position, &at<float>( v, build::unit_position ), sizeof out->position );
	memcpy( out->forward, &at<float>( v, build::unit_forward ), sizeof out->forward );
	out->speed     = speed_of( v );
	out->gear      = ( int )at<uint32_t>( v, build::techn_gear ) - ( int )at<uint32_t>( v, build::techn_neutral );
	out->rpm       = at<float>( v, build::techn_rpm );
	bool gone      = inner::aircraft( v ) && at<uint32_t>( v, build::techn_flight );
	out->alive     = ( inner::fights( v ) || at<uint8_t>( v, build::techn_carried ) ) && !gone;
	out->driver    = at<uint8_t>( v, build::techn_driver_present );
	uint32_t place = v == me->taken ? me->use.place : main_place( v );
	uint32_t index = v == me->taken ? me->use.weapon : 0;
	void*    head  = head_of( v, place );
	void*    gun   = weapon_of( v, place, index );
	out->gunner    = ( manned( v, place ) || behind_hatch( v, place ) ) && !at<uint8_t>( v, build::techn_carried );
	if ( head )
	{
		void* carrier = physic ? carrier_of( v, place ) : nullptr;
		out->turret   = remainderf( at<float>( head, build::head_azimuth ) + ( carrier ? at<float>( carrier, build::head_azimuth ) : 0 ), 6.2831853f );
		out->gun      = -at<float>( head, build::head_elevation );
	}
	if ( gun )
	{
		uint32_t shell  = at<uint32_t>( gun, build::weapon_loaded );
		uint32_t types  = at<uint32_t>( v, build::techn_shells + build::array_count );
		uint32_t wanted = shell_in_use( v, gun );
		out->drop       = v == me->taken ? me->fallen : 0;
		out->loaded     = shell < types;
		out->reload     = until_loaded( v, gun );
		out->shots      = ( int )at<uint32_t>( gun, build::weapon_shots );
		out->rounds     = wanted < types ? rounds( v, wanted ) : 0;
		out->shell      = wanted < types ? ( int )wanted : -1;
		// the gun's line from the hull's axes: the turret turns about up, the gun lifts from the hull's plane
		float *up = &at<float>( v, build::unit_forward - 0x10 ), *right = &at<float>( v, build::unit_forward + 0x10 );
		float  muzzle[4] = {};
		slot<bool( ENGINE* )( void*, uint32_t, uint32_t, float* )>( v, build::techn_vt_muzzle )( v, place, index, muzzle );
		for ( int i = 0; i < 3; ++i )
		{
			out->muzzle[i]      = muzzle[i];
			out->gun_forward[i] = cosf( out->gun ) * ( cosf( out->turret ) * out->forward[i] + sinf( out->turret ) * right[i] ) + sinf( out->gun ) * up[i];
		}
		// the model knows better: a mount on a turret, a gun that is set at an angle
		uint32_t node = at<uint32_t>( gun, build::weapon_fire_node );
		node          = node != ~0u ? node : at<uint32_t>( gun, build::weapon_node );
		if ( const float* matrix = inner::node_matrix( v, node ) )
		{
			memcpy( out->gun_forward, matrix + 8, sizeof out->gun_forward );
		}
	}
	else
	{
		out->shell = -1;
	}
	return 0;
}

int mk::vehicle_shell( void* v, int index, gtm_shell* out )
{
	if ( !is_vehicle( v ) || index < 0 || ( uint32_t )index >= at<uint32_t>( v, build::techn_shells + build::array_count ) )
	{
		return -1;
	}
	void* gun   = v == me->taken ? weapon_of( v, me->use.place, me->use.weapon ) : weapon_of( v, main_place( v ), 0 );
	out->name   = at<const char*>( at<void*>( shell_at( v, build::techn_shells, ( uint32_t )index ), build::shell_def ), build::shell_def_name );
	out->rounds = rounds( v, ( uint32_t )index );
	out->main   = gun && fits( v, ( uint32_t )index, gun );
	return 0;
}

int mk::vehicle_place( void* v, int index, gtm_place* out )
{
	char* seat = is_vehicle( v ) ? place_of( v, ( uint32_t )index ) : nullptr;
	if ( !seat )
	{
		return -1;
	}
	uint32_t place = ( uint32_t )index;
	out->name      = at<const char*>( seat, build::place_name );
	out->soldier   = at<void*>( seat, build::place_soldier );
	out->manned    = manned( v, place ) || behind_hatch( v, place );
	out->mounted   = ( int )mounted( v, place );
	out->weapons   = out->mounted + ( int )at<uint32_t>( seat, build::place_weapons + build::array_count );
	return 0;
}

int mk::vehicle_weapon( void* v, int place, int index, gtm_weapon* out )
{
	void* weapon = is_vehicle( v ) ? weapon_of( v, ( uint32_t )place, ( uint32_t )index ) : nullptr;
	if ( !weapon )
	{
		return -1;
	}
	uint32_t types = at<uint32_t>( v, build::techn_shells + build::array_count );
	uint32_t shell = shell_in_use( v, weapon );
	shell          = shell < types ? shell : shell_for( v, weapon );
	out->name      = name_of( weapon );
	out->automatic = automatic( weapon );
	out->loaded    = at<uint32_t>( weapon, build::weapon_loaded ) < types;
	out->rounds    = shell < types ? rounds( v, shell ) : 0;
	out->shots     = ( int )at<uint32_t>( weapon, build::weapon_shots );
	return 0;
}

int mk::vehicle_use( int place, int weapon )
{
	if ( !vehicle_taken() || !weapon_of( me->taken, ( uint32_t )place, ( uint32_t )weapon ) )
	{
		return -1;
	}
	me->use    = { ( uint32_t )place, ( uint32_t )weapon };
	me->fallen = 0;
	return 0;
}

int mk::vehicle_fire( int place, int weapon )
{
	if ( !vehicle_taken() || !weapon_of( me->taken, ( uint32_t )place, ( uint32_t )weapon ) )
	{
		return -1;
	}
	me->extra = { ( uint32_t )place, ( uint32_t )weapon, 15.0f };
	++me->fires;
	return 0;
}

int mk::vehicle_seat( void* unit )
{
	int seat = -1;
	if ( !unit || !slot<char( ENGINE* )( void* )>( unit, build::unit_vt_is_human )( unit ) || !slot<void*( ENGINE* )( void*, int* )>( unit, build::unit_vt_vehicle )( unit, &seat ) )
	{
		return -1;
	}
	return seat;
}

int mk::soldier_take( void* unit )
{
	if ( session( -1 ) & GTM_NO_CONTROL || !unit || other_has( unit ) || !slot<char( ENGINE* )( void* )>( unit, build::unit_vt_is_human )( unit ) || !able( unit ) || !install() || !ai_think )
	{
		return -1;
	}
	me->walk    = {};
	me->grenade = {};
	me->sent = me->held                  = false;
	at<float>( unit, build::human_busy ) = -1; // a man who got out of a vehicle runs away from it for a while
	me->soldier                          = unit;
	me->taker                            = mod_calling( __builtin_return_address( 0 ) );
	snprintf( me->soldier_name, sizeof me->soldier_name, "%s", unit_name( unit ) );
	normal_speed();
	return 0;
}

void mk::soldier_release()
{
	me->soldier = nullptr; // his orders run out by themselves
}

void mk::units_forget( int mod )
{
	if ( zoomer == mod && game_fov > 0 )
	{
		camera_fov( game_fov );
	}
	for ( hand& h : hands )
	{
		if ( h.taker == mod )
		{
			me = &h;
			vehicle_release();
			soldier_release();
		}
	}
	me = hands;
}

void* mk::soldier_taken()
{
	if ( me->soldier && find( "i_human", me->soldier_name ) != me->soldier )
	{
		me->soldier = nullptr;
	}
	return me->soldier;
}

void mk::soldier_input( const gtm_soldier_input* in )
{
	me->walk = *in;
}

int mk::soldier_state( void* h, gtm_soldier_state* out )
{
	if ( !h || !readable( h, build::unit_side + 4 ) || !slot<char( ENGINE* )( void* )>( h, build::unit_vt_is_human )( h ) )
	{
		return -1;
	}
	*out = {};
	memcpy( out->position, &at<float>( h, build::unit_position ), sizeof out->position );
	out->yaw     = at<float>( h, build::human_yaw );
	out->health  = at<float>( h, build::human_health );
	out->alive   = !( at<uint32_t>( h, build::human_pose ) & pose_dead );
	out->on_foot = !at<void*>( h, build::human_vehicle );
	out->able    = able( h );
	out->prone   = at<float>( h, build::human_lying ) > 0.5f;
	out->aimed   = at<uint8_t>( h, build::human_aimed );
	out->weapon  = "";
	if ( char* weapon = soldiers_weapon( h, 0 ) )
	{
		uint32_t types = at<uint32_t>( h, build::human_shells + build::array_count );
		out->loaded    = at<uint32_t>( weapon, build::weapon_loaded ) < types;
		out->rounds    = out->loaded;
		for ( uint32_t i = 0; i < types; ++i )
		{
			out->rounds += fits( h, i, weapon, build::human_shells ) ? rounds( h, i, build::human_shells ) : 0;
		}
		out->shots  = ( int )at<uint32_t>( weapon, build::weapon_shots );
		out->weapon = at<const char*>( at<void*>( weapon, build::weapon_def ), build::weapon_def_name );
	}
	return 0;
}

int mk::soldier_weapon( void* h, int index, gtm_weapon* out )
{
	bool  human  = h && readable( h, build::unit_side + 4 ) && slot<char( ENGINE* )( void* )>( h, build::unit_vt_is_human )( h );
	char* weapon = human ? soldiers_weapon( h, ( uint32_t )index ) : nullptr;
	if ( !weapon || !at<void*>( weapon, build::weapon_def ) )
	{
		return -1;
	}
	uint32_t types = at<uint32_t>( h, build::human_shells + build::array_count );
	uint32_t shell = shell_for( h, weapon, build::human_shells );
	out->name      = name_of( weapon );
	out->automatic = automatic( weapon );
	out->loaded    = at<uint32_t>( weapon, build::weapon_loaded ) < types;
	out->rounds    = ( shell < types ? rounds( h, shell, build::human_shells ) : 0 ) + out->loaded;
	out->shots     = ( int )at<uint32_t>( weapon, build::weapon_shots );
	return 0;
}

int mk::soldier_throw( const float target[3] )
{
	if ( !soldier_taken() || !able( me->soldier ) || !ai_attack || me->grenade.seconds > 0 )
	{
		return -1;
	}
	gtm_weapon weapon;
	for ( int i = 1; !soldier_weapon( me->soldier, i, &weapon ); ++i )
	{
		void*    def   = at<void*>( soldiers_weapon( me->soldier, ( uint32_t )i ), build::weapon_def );
		uint32_t shell = shell_for( me->soldier, soldiers_weapon( me->soldier, ( uint32_t )i ), build::human_shells );
		if ( !( at<uint32_t>( def, build::weapon_def_flags ) & 0x4000 ) || weapon.rounds <= 0 )
		{
			continue;
		}
		memcpy( me->grenade.target, target, sizeof me->grenade.target );
		++me->throws;
		if ( shell < at<uint32_t>( me->soldier, build::human_shells + build::array_count ) )
		{
			float* from  = &at<float>( me->soldier, build::unit_position );
			float  range = 0.95f * inner::reach( def, at<void*>( shell_at( me->soldier, build::human_shells, shell ), build::shell_def ) );
			float  flat  = hypotf( target[0] - from[0], target[2] - from[2] );
			if ( flat > range )
			{
				me->grenade.target[0] = from[0] + ( target[0] - from[0] ) * range / flat;
				me->grenade.target[2] = from[2] + ( target[2] - from[2] ) * range / flat;
				void* land            = find( "i_landbase", "landbase" );
				float point[4]        = { me->grenade.target[0], target[1], me->grenade.target[2], 1 };
				me->grenade.target[1] = land ? slot<float( ENGINE* )( void*, float* )>( land, build::landbase_vt_height )( land, point ) : target[1];
			}
		}
		me->grenade.weapon  = ( uint32_t )i;
		me->grenade.gone    = false;
		me->grenade.seconds = 5 + 7; // to take it out, then the limit of the engine for a throw
		return 0;
	}
	return -1;
}

// The mod of the session gets soldiers in and out for the other players: that is not what this player did.
static void note_ride( int mod, void* rider, void* ride, int place )
{
	if ( me == hands && mod != mk::session_mod )
	{
		++me->rides, me->rider = rider, me->ride = ride, me->ride_place = place;
	}
}

int mk::soldier_mount( void* h, void* vehicle, int place )
{
	if ( !h || !is_vehicle( vehicle ) || !slot<char( ENGINE* )( void* )>( h, build::unit_vt_is_human )( h ) || !able( h ) || !place_of( vehicle, 0 ) || at<uint8_t>( vehicle, build::techn_given_up ) )
	{
		return -1;
	}
	auto free = [&]( uint32_t i ) {
		char* seat = place_of( vehicle, i );
		return seat && !at<void*>( seat, build::place_soldier ) && !at<uint8_t>( seat, build::place_closed ) && at<uint32_t>( seat, build::place_node ) != ~0u;
	};
	uint32_t best = place < 0 ? ~0u : ( uint32_t )place;
	for ( uint32_t i = 0; place < 0 && i < at<uint32_t>( vehicle, build::techn_places + build::array_count ); ++i )
	{
		if ( free( i ) && ( best == ~0u || at<float>( place_of( vehicle, i ), build::place_priority ) > at<float>( place_of( vehicle, best ), build::place_priority ) ) )
		{
			best = i;
		}
	}
	if ( !free( best ) )
	{
		return -1;
	}
	slot<void( ENGINE* )( void*, void*, uint32_t )>( h, build::human_vt_mount )( h, vehicle, best );
	note_ride( mod_calling( __builtin_return_address( 0 ) ), h, vehicle, ( int )best );
	return 0;
}

int mk::soldier_dismount( void* h )
{
	int   seat    = -1;
	void* vehicle = h && slot<char( ENGINE* )( void* )>( h, build::unit_vt_is_human )( h ) ? slot<void*( ENGINE* )( void*, int* )>( h, build::unit_vt_vehicle )( h, &seat ) : nullptr;
	if ( !vehicle )
	{
		return -1;
	}
	( ai_leave ? ai_leave : slot<leave_fn>( h, build::human_vt_leave ) )( h, vehicle, 0, 1, 0 );
	note_ride( mod_calling( __builtin_return_address( 0 ) ), h, nullptr, 0 );
	return 0;
}

namespace
{
	uint8_t( ENGINE* game_to_map )( void* );
	ULONGLONG camera_time; // when a mod last set the camera
	float     camera_eye[3];
	bool      camera_set_now; // for the frame that comes

	using attach_fn = void( ENGINE* )( void* cam, void* unit, int at_once );
	attach_fn game_attach;

#ifndef _WIN64
	// Steel Armor: the view from outside ties the camera to the player's tank again in each frame.
	void ENGINE attach( void* cam, void* unit, int at_once )
	{
		if ( GetTickCount64() - camera_time >= 300 )
		{
			game_attach( cam, unit, at_once );
		}
	}
#endif
	inner::clear_fn game_clear;

	// The game moves its camera out of a unit or a wall and smooths its height. A mod gets the place it asked for:
	// a gunner looks from inside his tank.
#ifdef _WIN64
	void clear( void* cam, float* eye )
	{
#else
	void STEP clear( void* cam )
	{
		float* eye = &at<float>( cam, build::gamecam_free_eye );
#endif
		if ( camera_set_now )
		{
			memcpy( eye, camera_eye, sizeof camera_eye );
#ifndef _WIN64
			// at rest: a spring that swings between the player's tank and this place grows without end
			float spring[8] = { eye[0], eye[1], eye[2] };
			memcpy( &at<float>( cam, build::gamecam_spring ), spring, sizeof spring );
#endif
			camera_set_now = false;
			return;
		}
#ifdef _WIN64
		game_clear( cam, eye );
#else
		game_clear( cam );
#endif
	}
	bool leave_map; // a mod set it while the map was open: go to the unit it shows

	// A mod's camera may fly high behind an aircraft: the game does not change to the map then.
	uint8_t ENGINE to_map( void* cam )
	{
		if ( GetTickCount64() - camera_time >= 500 )
		{
			return game_to_map( cam );
		}
		return leave_map && map_shown();
	}
} // namespace

// Gives the view back when no mod sets the camera any more.
void mk::camera_poll()
{
	void* cam = find( "i_gamecam", "gamecam" );
	if ( cam && GetTickCount64() - camera_time >= 300 )
	{
		inner::free_view( cam, false );
	}
}

// Puts the free camera at position, looking along yaw (0 is +z, pi/2 is +x) and pitch (positive up).
void mk::camera_set( const float position[3], float yaw, float pitch )
{
	void* cam = find( "i_gamecam", "gamecam" );
	if ( !cam )
	{
		return;
	}
	// the game smooths its camera: one bad number stays in it for good, and its landscape then never ends
	if ( !std::isfinite( position[0] + position[1] + position[2] + yaw + pitch ) )
	{
		mk::log( "camera: refused %f %f %f yaw %f pitch %f", position[0], position[1], position[2], yaw, pitch );
		return;
	}
	if ( !game_to_map )
	{
		game_to_map = ( uint8_t( ENGINE* )( void* ) )hook_vtable( at<void*>( cam, 0 ), build::gamecam_vt_to_map, ( void* )to_map );
	}
	camera_time = GetTickCount64();
	leave_map   = map_shown();
	inner::free_view( cam, true );
#ifndef _WIN64
	if ( !game_attach )
	{
		game_attach = ( attach_fn )hook_vtable( at<void*>( cam, 0 ), build::gamecam_vt_attach, ( void* )attach );
	}
#endif
	if ( at<void*>( cam, build::gamecam_target ) )
	{
		( game_attach ? game_attach : slot<attach_fn>( cam, build::gamecam_vt_attach ) )( cam, nullptr, 0 );
	}
	if ( !game_clear )
	{
		char* library = ( char* )module( "basic_game" );
		game_clear    = ( inner::clear_fn )hook_call( build::address( library, build::gamecam_clear_call ), ( void* )clear );
	}
	memcpy( camera_eye, position, sizeof camera_eye );
	camera_set_now = true;
	// the game keeps the eye a set height above the ground under it
	void* land                              = find( "i_landbase", "landbase" );
	float point[4]                          = { position[0], position[1], position[2], 1 };
	float ground                            = land ? slot<float( ENGINE* )( void*, float* )>( land, build::landbase_vt_height )( land, point ) : position[1];
	at<float>( cam, build::gamecam_height ) = position[1] - ground > 0.3f ? position[1] - ground : 0.3f;
	memcpy( &at<float>( cam, build::gamecam_position ), position, 3 * sizeof( float ) );
	memset( &at<float>( cam, build::gamecam_move ), 0, build::gamecam_move_size );
	at<float>( cam, build::gamecam_yaw )   = yaw;
	at<float>( cam, build::gamecam_pitch ) = -pitch;
}

// Where a ray meets a unit or the ground, whichever is nearer. direction has length 1. Returns the unit, or null.
void* mk::ray_hit( const float origin[3], const float direction[3], void* skip, float out[3] )
{
	void* unit = nullptr;
	float far_end[3];
	for ( int i = 0; i < 3; ++i )
	{
		far_end[i] = origin[i] + direction[i] * 6000;
	}
	ray( origin, far_end, skip, out, &unit );
	return unit;
}

// Sets the vertical field of view when radians is above zero. Returns the value it had.
float mk::camera_fov( float radians )
{
	void* cam = find( "i_gamecam", "gamecam" );
	if ( !cam )
	{
		return 0;
	}
	float before = at<float>( cam, build::gamecam_fov );
	if ( radians > 0 )
	{
		if ( before != zoomed_fov )
		{
			game_fov = before;
		}
		zoomed_fov                           = radians;
		zoomer                               = mod_calling( __builtin_return_address( 0 ) );
		at<float>( cam, build::gamecam_fov ) = radians;
	}
	return before;
}

int mk::screen_point( const float world[3], float* x, float* y )
{
	void* cam = find( "i_gamecam", "gamecam" );
	int   width, height;
	draw_size( &width, &height );
	if ( !cam || !height )
	{
		return 0;
	}
	float* right = &at<float>( cam, build::gamecam_right ); // rows of 4 floats: right, up, forward, eye
	float  view[3];
	for ( int row = 0; row < 3; ++row )
	{
		view[row] = 0;
		for ( int i = 0; i < 3; ++i )
		{
			view[row] += ( world[i] - right[12 + i] ) * right[row * 4 + i];
		}
	}
	if ( view[2] < 0.1f )
	{
		return 0;
	}
	float focal = ( float )height / 2 / tanf( at<float>( cam, build::gamecam_fov ) / 2 );
	*x          = ( float )width / 2 + view[0] / view[2] * focal;
	*y          = ( float )height / 2 - view[1] / view[2] * focal;
	return 1;
}

int mk::camera_get( float position[3], float forward[3] )
{
	void* cam = find( "i_gamecam", "gamecam" );
	if ( !cam )
	{
		return -1;
	}
	memcpy( position, &at<float>( cam, build::gamecam_eye ), 3 * sizeof( float ) );
	memcpy( forward, &at<float>( cam, build::gamecam_forward ), 3 * sizeof( float ) );
	return 0;
}

// Where a ray meets the ground. Without a hit, out is the point at the end of the ray and the result is 0.
int mk::ground_hit( const float origin[3], const float direction[3], float out[3] )
{
	void* land = find( "i_landbase", "landbase" );
	if ( !land )
	{
		return 0;
	}
	float point[4] = { origin[0], origin[1], origin[2], 1 };
	float dir[4]   = { direction[0], direction[1], direction[2], 0 };
	float range    = slot<float( ENGINE* )( void* )>( land, build::landbase_vt_range )( land ) * 3.0f;
	bool  hit      = slot<bool( ENGINE* )( void*, float*, float*, float, int )>( land, build::landbase_vt_ray )( land, point, dir, range, 0 );
	for ( int i = 0; i < 3; ++i )
	{
		out[i] = hit ? point[i] : origin[i] + direction[i] * range;
	}
	return hit;
}

void mk::hand_get( gtm_hand* out )
{
	*out         = {};
	out->vehicle = vehicle_taken();
	out->soldier = soldier_taken();
	out->drive   = me->input;
	out->place   = ( int )me->use.place;
	out->weapon  = ( int )me->use.weapon;
	out->fires = me->fires, out->fire_place = ( int )me->extra.place, out->fire_weapon = ( int )me->extra.weapon;
	out->walk   = me->walk;
	out->throws = me->throws;
	memcpy( out->throw_at, me->grenade.target, sizeof out->throw_at );
	out->rides = me->rides, out->rider = me->rider, out->ride = me->ride, out->ride_place = me->ride_place;
}

int mk::hand_set( int player, const gtm_hand* state )
{
	if ( player < 1 || player >= max_players )
	{
		return -1;
	}
	me = &hands[player];
	static gtm_hand before[max_players];
	gtm_hand&       old        = before[player];
	int             result     = 0;
	void*           vehicle    = state ? state->vehicle : nullptr;
	void*           soldier    = state ? state->soldier : nullptr;
	bool            new_driver = vehicle_taken() != vehicle, new_man = soldier_taken() != soldier;
	if ( new_driver )
	{
		vehicle_release();
		result = vehicle ? vehicle_take( vehicle ) : 0;
	}
	if ( new_man )
	{
		soldier_release();
		result |= soldier ? soldier_take( soldier ) : 0;
	}
	if ( me->taken )
	{
		vehicle_input( &state->drive );
		if ( state->place != ( int )me->use.place || state->weapon != ( int )me->use.weapon )
		{
			vehicle_use( state->place, state->weapon );
		}
		if ( !new_driver && state->fires != old.fires )
		{
			vehicle_fire( state->fire_place, state->fire_weapon );
		}
	}
	if ( me->soldier )
	{
		soldier_input( &state->walk );
		if ( !new_man && state->throws != old.throws )
		{
			soldier_throw( state->throw_at );
		}
	}
	if ( state && state->rides != old.rides && state->rider )
	{
		state->ride ? soldier_mount( state->rider, state->ride, state->ride_place ) : soldier_dismount( state->rider );
	}
	int rides = old.rides;
	old       = state ? *state : gtm_hand{};
	old.rides = state ? old.rides : rides; // an old ride is not done again after a gap in the connection
	me        = hands;
	return result;
}
