// The game layer: units, the camera and the player's vehicle, built on the engine layer.
#include "build.h"
#include "modkit.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>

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

	using aim_fn  = void ( * )( void*, uint32_t, float*, float, float, float, uint8_t, uint8_t );
	using fire_fn = bool ( * )( void*, uint32_t, uint32_t, uint32_t, void* );

	void*             taken; // the vehicle the player drives
	char              taken_name[64];
	uint32_t          gunner; // its gunner's place
	gtm_vehicle_input input;
	void ( *ai_drive )( void*, float );
	char*   physic; // adv_physic
	float   fallen; // metres the shell falls on the way to the aim point
	aim_fn  ai_aim;
	fire_fn ai_fire;

	float clamp( float value, float low, float high )
	{
		return value < low ? low : value > high ? high
		                                        : value;
	}

	// The head and weapon of the gunner's place, or null.
	void* head_of( void* v, uint32_t place )
	{
		if ( place >= at<uint32_t>( v, build::techn_places + 0xc ) )
		{
			return nullptr;
		}
		uint32_t index = at<uint32_t>( at<char*>( v, build::techn_places ) + place * build::place_size, build::place_head );
		return index < at<uint32_t>( v, build::techn_heads + 0xc ) ? at<char*>( v, build::techn_heads ) + index * build::head_size : nullptr;
	}

	void* weapon_of( void* head, uint32_t index )
	{
		return head && index < at<uint32_t>( head, build::head_weapons + 0xc ) ? at<void**>( head, build::head_weapons )[index] : nullptr;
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
		void* def = at<void*>( shell_at( owner, shells, type ), build::shell_def );
		return !strcmp( at<const char*>( def, build::shell_def_weapon ), at<const char*>( at<void*>( weapon, build::weapon_def ), build::weapon_def_name ) );
	}

	// The first shell type that fits the weapon and has rounds left.
	uint32_t shell_for( void* owner, void* weapon, uintptr_t shells = build::techn_shells )
	{
		for ( uint32_t i = 0; i < at<uint32_t>( owner, shells + 0xc ); ++i )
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
		uint32_t types = at<uint32_t>( owner, shells + 0xc );
		for ( uintptr_t field : { build::weapon_loaded, build::weapon_loading, build::weapon_requested, build::weapon_last } )
		{
			if ( at<uint32_t>( gun, field ) < types )
			{
				return at<uint32_t>( gun, field );
			}
		}
		return ~0u;
	}

	// Metres the shell in use falls on its way along direction, from the engine's own flight tables.
	float fall( void* owner, void* gun, const float* direction, uintptr_t shells = build::techn_shells )
	{
		uint32_t shell = shell_in_use( owner, gun, shells );
		if ( shell == ~0u )
		{
			return 0;
		}
		void* def     = at<void*>( shell_at( owner, shells, shell ), build::shell_def );
		void* weapon  = at<void*>( gun, build::weapon_def );
		void* weapons = at<void*>( physic, build::physic_weapons );
		if ( !def || !weapon || !weapons || !at<uint32_t>( def, build::shell_def_charges ) )
		{
			return 0;
		}
		uint32_t charges = at<uint32_t>( def, build::shell_def_charges );
		uint32_t charge  = at<uint32_t>( gun, build::weapon_charge ) < charges ? at<uint32_t>( gun, build::weapon_charge ) : charges - 1;
		float    speed   = at<float>( def, build::shell_def_speeds + charge * 4 ) * at<float>( weapon, build::weapon_def_speed );
		float    flat    = sqrtf( direction[0] * direction[0] + direction[2] * direction[2] );
		float    seconds = slot<float ( * )( void*, void*, void*, float, float, float, uint8_t, uint8_t )>( weapons, build::weapons_vt_flight )( weapons, weapon, def, speed, flat, direction[1], 0, 1 );
		return seconds > 0 ? 0.5f * at<float>( def, build::shell_def_drop ) * seconds * seconds : 0;
	}

	// The crew loads a shell only on request, and one round uses the request up: ask again.
	// The type is the player's choice, else the type fired last, else the first that has rounds.
	void keep_loaded( void* v, void* gun )
	{
		uint32_t types = at<uint32_t>( v, build::techn_shells + 0xc );
		if ( at<uint32_t>( gun, build::weapon_loaded ) < types || at<uint32_t>( gun, build::weapon_requested ) < types )
		{
			return;
		}
		uint32_t shell = ( uint32_t )input.shell - 1;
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
			slot<void ( * )( void*, uint32_t, uint32_t, uint32_t, float, uint32_t, uint8_t )>( v, build::techn_vt_ammo )( v, gunner, 0, shell, 0, 0, 0 );
		}
	}

	bool loaded( void* v, uint32_t weapon )
	{
		uint32_t shell;
		return slot<bool ( * )( void*, uint32_t, uint32_t, uint32_t* )>( v, build::techn_vt_loaded )( v, gunner, weapon, &shell );
	}

	// The same request the engine's own fire code makes, without a target unit.
	void shoot( void* v, void* weapon, uint32_t shots )
	{
		at<uint32_t>( weapon, build::weapon_shots + 4 ) = 0;
		at<void*>( weapon, build::weapon_target )       = nullptr;
		at<uint32_t>( weapon, build::weapon_pending )   = shots;
		at<float>( v, build::techn_fire_timer )         = 30.0f;
	}

	// Runs in the vehicle's simulation step, right after its AI driver and before the physics.
	void apply( void* v )
	{
		if ( at<uint8_t>( v, build::techn_driver_present ) )
		{
			float throttle = clamp( input.throttle, -1, 1 );
			float steer    = clamp( input.steer, -1, 1 );
			bool  drive    = fabsf( throttle ) > 0.01f;
			bool  turn     = fabsf( steer ) > 0.01f;
			// a tracked vehicle turns on the spot in first gear when there is no throttle
			at<uint8_t>( v, build::techn_engine_request )     = 1;
			at<uint8_t>( v, build::techn_engine_request + 1 ) = 1;
			at<uint8_t>( v, build::techn_starter )            = !at<uint8_t>( v, build::techn_running );
			at<int32_t>( v, build::techn_direction )          = throttle < -0.01f ? -1 : drive || turn ? 1
			                                                                                           : 0;
			at<float>( v, build::techn_gas )                  = drive ? fabsf( throttle ) : turn ? 1.0f
			                                                                                     : 0.1f;
			at<float>( v, build::techn_clutch )               = drive || turn ? 0.0f : 1.0f;
			at<float>( v, build::techn_brake )                = clamp( input.brake, 0, 1 );
			at<float>( v, build::techn_steer )                = steer;
			// a pulled lever slows its track; below zero it brakes or reverses it. A clutch-brake gearbox (KV) turns only below zero
			float pull                               = 1.0f - ( drive ? 1.5f : 2.0f ) * fabsf( steer );
			at<float>( v, build::techn_lever_left )  = steer < 0 ? pull : 1.0f;
			at<float>( v, build::techn_lever_right ) = steer > 0 ? pull : 1.0f;
			at<float>( v, build::techn_sleep_timer ) = 0;
			at<uint8_t>( v, build::techn_asleep )    = 0;
		}
		void* head = head_of( v, gunner );
		if ( !head || at<uint8_t>( v, build::techn_destroyed ) || !at<uint8_t>( head, build::head_manned ) )
		{
			return;
		}
		void* gun = weapon_of( head, 0 );
		float muzzle[4];
		if ( input.aim && slot<bool ( * )( void*, uint32_t, uint32_t, float* )>( v, build::techn_vt_muzzle )( v, gunner, 0, muzzle ) )
		{
			float direction[4] = { input.target[0] - muzzle[0], input.target[1] - muzzle[1], input.target[2] - muzzle[2], 0 };
			float range        = sqrtf( direction[0] * direction[0] + direction[1] * direction[1] + direction[2] * direction[2] );
			// the gun fires along its axis: aim above the point by what the shell falls on the way, as the crew AI does
			fallen = gun ? fall( v, gun, direction ) : 0;
			direction[1] += fallen;
			// a short hold: the crew takes the turret back when the mod stops sending input
			ai_aim( v, gunner, direction, 0.25f, 0, 0, 1, 0 );
			slot<void ( * )( void*, uint32_t, float )>( v, build::techn_vt_range )( v, gunner, range );
		}
		if ( gun )
		{
			keep_loaded( v, gun );
		}
		if ( input.fire && gun && loaded( v, 0 ) )
		{
			shoot( v, gun, 1 );
			( ( void ( * )( void*, void*, int, int ) )( physic + build::techn_fire_round ) )( v, gun, 0, 0 );
		}
		void* coaxial = weapon_of( head, 1 );
		if ( input.fire_secondary && coaxial && at<uint32_t>( coaxial, build::weapon_pending ) == 0 )
		{
			shoot( v, coaxial, 5 ); // an automatic weapon fires its pending shots by itself
		}
	}

	void drive( void* techn, float dt )
	{
		ai_drive( techn, dt );
		if ( techn == taken )
		{
			apply( techn );
		}
	}

	// The crew AI aims and fires through these two vtable slots. It must not fight the player.
	void aim_guard( void* techn, uint32_t place, float* direction, float hold, float amplitude, float rate, uint8_t no_wait, uint8_t hold_elevation )
	{
		if ( techn != taken || place != gunner )
		{
			ai_aim( techn, place, direction, hold, amplitude, rate, no_wait, hold_elevation );
		}
	}

	bool fire_guard( void* techn, uint32_t place, uint32_t weapon, uint32_t shots, void* target )
	{
		return techn == taken && place == gunner ? false : ai_fire( techn, place, weapon, shots, target );
	}

	// The player's soldier. He gets orders in the form the game's own code gives them, each for about a second,
	// so his AI has him back when the mod stops, when he dies and when he mounts a vehicle.
	void*             soldier;
	char              soldier_name[64];
	gtm_soldier_input walk;
	bool              sent;    // the loader gave him the walk he is on
	float             goal[4]; // where that walk goes
	void ( *ai_think )( void*, float );

	constexpr uint32_t pose_stay = 0x1, pose_lie = 0x2, pose_move = 0x4, pose_fast = 0x8, pose_still = 0x10, pose_dead = 0x100;
	constexpr uint32_t pose_panic = 0x40000;                                     // order() ends it: a soldier in panic can be taken
	constexpr uint32_t pose_unfit = 0x200 | 0x800 | 0x1000 | 0x20000 | 0x200000; // swims, gives up, wounded, burns, stunned

	bool able( void* h )
	{
		return at<uint8_t>( h, build::human_on_foot ) && !at<void*>( h, build::human_vehicle ) && !at<uint8_t>( h, build::human_scripted ) && at<float>( h, build::human_health ) >= 0.5f && !( at<uint32_t>( h, build::human_pose ) & ( pose_dead | pose_unfit ) );
	}

	char* first_weapon( void* h )
	{
		return at<uint32_t>( h, build::human_weapons + 0xc ) ? at<char*>( h, build::human_weapons ) : nullptr;
	}

	// Runs before the soldier's think.
	void order( void* h )
	{
		if ( at<void*>( h, build::human_target ) )
		{
			( ( void ( * )( void*, void* ) )( physic + build::human_set_target ) )( h, nullptr );
		}
		at<float>( h, build::human_target_pause ) = 1;
		at<float>( h, build::human_suppression )  = 0; // the player's soldier obeys under fire too
		at<uint32_t>( h, build::human_weapon )    = 0;
		at<uint8_t>( h, build::human_secondary )  = 0;

		float* position = &at<float>( h, build::unit_position );
		float  length   = sqrtf( walk.move[0] * walk.move[0] + walk.move[2] * walk.move[2] );
		if ( length > 0.01f && !walk.fire )
		{
			// a new point makes the game trace a path: move it only when it is 2 m off
			float ahead[2] = { position[0] + walk.move[0] / length * 8, position[2] + walk.move[2] / length * 8 };
			if ( !sent || fabsf( ahead[0] - goal[0] ) + fabsf( ahead[1] - goal[2] ) > 2 )
			{
				goal[0] = ahead[0], goal[1] = position[1], goal[2] = ahead[1], goal[3] = position[3];
			}
			memcpy( &at<float>( h, build::human_goal ), goal, sizeof goal );
			( ( void ( * )( void*, float, void*, const char* ) )( physic + build::human_set_busy ) )( h, 0.5f, nullptr, "direct control" );
			sent = true;
		}
		else if ( sent )
		{
			at<float>( h, build::human_busy ) = -1;
			sent                              = false;
		}

		char* weapon = first_weapon( h );
		if ( !weapon )
		{
			return;
		}
		uint32_t types = at<uint32_t>( h, build::human_shells + 0xc );
		if ( at<uint32_t>( weapon, build::weapon_loaded ) >= types && at<uint32_t>( weapon, build::weapon_loading ) >= types )
		{
			uint32_t shell = shell_for( h, weapon, build::human_shells );
			if ( shell < types )
			{
				( ( void ( * )( void*, uint32_t, uint32_t, uint32_t ) )( physic + build::human_reload ) )( h, 0, shell, 0 );
			}
		}
		if ( walk.aim )
		{
			float muzzle[4];
			( ( float* ( * )( void*, float*, int ))( physic + build::human_muzzle ) )( h, muzzle, 0 );
			float aim[4] = { walk.target[0] - muzzle[0], walk.target[1] - muzzle[1], walk.target[2] - muzzle[2], 0 };
			aim[1] += fall( h, weapon, aim, build::human_shells );
			memcpy( &at<float>( h, build::human_aim ), aim, sizeof aim );
			at<float>( h, build::human_aim_hold )  = 1;
			at<uint8_t>( h, build::human_turning ) = 0;
			if ( walk.fire )
			{
				at<float>( h, build::human_fire_pose ) = 1;
				// the weapon update fires it when the firing pose is reached, and drops it until then
				if ( at<uint32_t>( weapon, build::weapon_loaded ) < types )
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
		bits = ( bits & ~( pose_stay | pose_lie ) ) | ( walk.prone ? pose_lie : pose_stay );
		if ( sent )
		{
			// seen in the game: walk is stay + move, run is stay + fast, crawl is lie + move
			bits = ( bits & ~( pose_move | pose_fast | pose_still ) ) | ( walk.run ? pose_fast : pose_move ) | ( walk.prone ? pose_move : 0 );
		}
	}

	void think( void* h, float dt )
	{
		bool mine = h == soldier && able( h );
		if ( mine )
		{
			order( h );
		}
		ai_think( h, dt );
		if ( mine )
		{
			pose( h );
		}
	}

	// Hooks each call site of one function. Returns that function, or null with nothing hooked when a site calls another one.
	template <size_t n>
	void* hook_calls( const uintptr_t ( &sites )[n], void* target )
	{
		char* old = nullptr;
		for ( uintptr_t site : sites )
		{
			char*   code = physic + site;
			int32_t rel;
			if ( !mk::readable( code, 5 ) || ( uint8_t )code[0] != 0xe8 )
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
		for ( uintptr_t site : sites )
		{
			mk::hook_call( physic + site, target );
		}
		return old;
	}

	bool install()
	{
		if ( ai_drive )
		{
			return true;
		}
		physic = ( char* )mk::module( "adv_physic" );
		if ( !physic )
		{
			return false;
		}
		void* vtable = physic + build::techn_vtable;
		ai_aim       = ( aim_fn )mk::hook_vtable( vtable, build::techn_vt_aim, ( void* )aim_guard );
		ai_fire      = ( fire_fn )mk::hook_vtable( vtable, build::techn_vt_fire, ( void* )fire_guard );
		ai_drive     = ( void ( * )( void*, float ) )hook_calls( build::techn_drive_calls, ( void* )drive );
		ai_think     = ( void ( * )( void*, float ) )hook_calls( build::human_think_calls, ( void* )think );
		if ( !ai_drive || !ai_think )
		{
			mk::log( "cannot hook the %s step: the AI keeps them", ai_drive ? "soldier" : "vehicle" );
		}
		return ai_drive != nullptr;
	}
} // namespace

void* mk::selected()
{
	void* select = find( "i_select", "select" );
	return select ? at<void*>( select, build::select_current ) : nullptr;
}

void mk::select( void* unit )
{
	if ( void* object = find( "i_select", "select" ) )
	{
		slot<void ( * )( void*, void*, int, int )>( object, build::select_vt_set )( object, unit, 0, 0 );
	}
}

// The vehicle a unit is, or the one a soldier sits in. Null for a soldier on foot.
void* mk::vehicle_of( void* unit )
{
	if ( !unit )
	{
		return nullptr;
	}
	if ( slot<char ( * )( void* )>( unit, build::unit_vt_is_techn )( unit ) )
	{
		return unit;
	}
	int seat;
	return slot<char ( * )( void* )>( unit, build::unit_vt_is_human )( unit ) ? slot<void* ( * )( void*, int* )>( unit, build::unit_vt_vehicle )( unit, &seat ) : nullptr;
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
	if ( !vehicle || at<uint32_t>( vehicle, build::techn_aircraft ) || at<uint8_t>( vehicle, build::techn_destroyed ) || !install() )
	{
		return -1;
	}
	input  = {};
	gunner = slot<uint32_t ( * )( void*, const char* )>( vehicle, build::techn_vt_place )( vehicle, "wp_gunner" );
	taken  = vehicle;
	snprintf( taken_name, sizeof taken_name, "%s", unit_name( vehicle ) );
	return 0;
}

void mk::vehicle_release()
{
	taken = nullptr;
}

void* mk::vehicle_taken()
{
	// the engine frees the vehicle when the battle ends: its name no longer finds it then
	if ( taken && find( "i_techn", taken_name ) != taken )
	{
		taken = nullptr;
	}
	return taken;
}

void mk::vehicle_input( const gtm_vehicle_input* in )
{
	input = *in;
}

int mk::vehicle_state( void* v, gtm_vehicle_state* out )
{
	if ( !v || !readable( v, build::techn_size ) )
	{
		return -1;
	}
	*out = {};
	memcpy( out->position, &at<float>( v, build::unit_position ), sizeof out->position );
	memcpy( out->forward, &at<float>( v, build::unit_forward ), sizeof out->forward );
	float* velocity = &at<float>( v, build::unit_velocity );
	out->speed      = velocity[0] * out->forward[0] + velocity[1] * out->forward[1] + velocity[2] * out->forward[2];
	out->gear       = ( int )at<uint32_t>( v, build::techn_gear ) - ( int )at<uint32_t>( v, build::techn_neutral );
	out->rpm        = at<float>( v, build::techn_rpm );
	out->alive      = !at<uint8_t>( v, build::techn_destroyed );
	out->driver     = at<uint8_t>( v, build::techn_driver_present );
	uint32_t place  = slot<uint32_t ( * )( void*, const char* )>( v, build::techn_vt_place )( v, "wp_gunner" );
	void*    head   = head_of( v, place );
	void*    gun    = weapon_of( head, 0 );
	if ( gun )
	{
		uint32_t shell  = at<uint32_t>( gun, build::weapon_loaded );
		uint32_t types  = at<uint32_t>( v, build::techn_shells + 0xc );
		uint32_t wanted = shell_in_use( v, gun );
		out->drop       = v == taken ? fallen : 0;
		out->gunner     = at<uint8_t>( head, build::head_manned );
		out->turret     = at<float>( head, build::head_azimuth );
		out->gun        = -at<float>( head, build::head_elevation );
		out->loaded     = shell < types;
		out->reload     = at<float>( gun, build::weapon_reload );
		out->shots      = ( int )at<uint32_t>( gun, build::weapon_shots );
		out->rounds     = wanted < types ? rounds( v, wanted ) : 0;
		out->shell      = wanted < types ? ( int )wanted : -1;
		// the gun's line from the hull's axes: the turret turns about up, the gun lifts from the hull's plane
		float *up = &at<float>( v, build::unit_forward - 0x10 ), *right = &at<float>( v, build::unit_forward + 0x10 );
		float  muzzle[4] = {};
		slot<bool ( * )( void*, uint32_t, uint32_t, float* )>( v, build::techn_vt_muzzle )( v, place, 0, muzzle );
		for ( int i = 0; i < 3; ++i )
		{
			out->muzzle[i]      = muzzle[i];
			out->gun_forward[i] = cosf( out->gun ) * ( cosf( out->turret ) * out->forward[i] + sinf( out->turret ) * right[i] ) + sinf( out->gun ) * up[i];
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
	if ( !v || !readable( v, build::techn_size ) || index < 0 || ( uint32_t )index >= at<uint32_t>( v, build::techn_shells + 0xc ) )
	{
		return -1;
	}
	void* gun   = weapon_of( head_of( v, slot<uint32_t ( * )( void*, const char* )>( v, build::techn_vt_place )( v, "wp_gunner" ) ), 0 );
	out->name   = at<const char*>( at<void*>( at<char*>( v, build::techn_shells ) + index * build::shell_size, build::shell_def ), build::shell_def_name );
	out->rounds = rounds( v, ( uint32_t )index );
	out->main   = gun && fits( v, ( uint32_t )index, gun );
	return 0;
}

int mk::soldier_take( void* unit )
{
	if ( !unit || !slot<char ( * )( void* )>( unit, build::unit_vt_is_human )( unit ) || !able( unit ) || !install() || !ai_think )
	{
		return -1;
	}
	walk    = {};
	sent    = false;
	soldier = unit;
	snprintf( soldier_name, sizeof soldier_name, "%s", unit_name( unit ) );
	return 0;
}

void mk::soldier_release()
{
	soldier = nullptr; // his orders run out by themselves
}

void* mk::soldier_taken()
{
	if ( soldier && find( "i_human", soldier_name ) != soldier )
	{
		soldier = nullptr;
	}
	return soldier;
}

void mk::soldier_input( const gtm_soldier_input* in )
{
	walk = *in;
}

int mk::soldier_state( void* h, gtm_soldier_state* out )
{
	if ( !h || !readable( h, build::human_size ) || !slot<char ( * )( void* )>( h, build::unit_vt_is_human )( h ) )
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
	if ( char* weapon = first_weapon( h ) )
	{
		uint32_t types = at<uint32_t>( h, build::human_shells + 0xc );
		uint32_t shell = shell_in_use( h, weapon, build::human_shells );
		shell          = shell < types ? shell : shell_for( h, weapon, build::human_shells );
		out->loaded    = at<uint32_t>( weapon, build::weapon_loaded ) < types;
		out->rounds    = ( shell < types ? rounds( h, shell, build::human_shells ) : 0 ) + out->loaded;
		out->shots     = ( int )at<uint32_t>( weapon, build::weapon_shots );
		out->weapon    = at<const char*>( at<void*>( weapon, build::weapon_def ), build::weapon_def_name );
	}
	return 0;
}

// Puts the free camera at position, looking along yaw (0 is +z, pi/2 is +x) and pitch (positive up).
void mk::camera_set( const float position[3], float yaw, float pitch )
{
	void* cam = find( "i_gamecam", "gamecam" );
	if ( !cam )
	{
		return;
	}
	if ( at<void*>( cam, build::gamecam_target ) )
	{
		slot<void ( * )( void*, void*, int )>( cam, build::gamecam_vt_attach )( cam, nullptr, 0 );
	}
	// the game keeps the eye a set height above the ground under it
	void* land                              = find( "i_landbase", "landbase" );
	float point[4]                          = { position[0], position[1], position[2], 1 };
	float ground                            = land ? slot<float ( * )( void*, float* )>( land, build::landbase_vt_height )( land, point ) : position[1];
	at<float>( cam, build::gamecam_height ) = position[1] - ground > 0.3f ? position[1] - ground : 0.3f;
	memcpy( &at<float>( cam, build::gamecam_position ), position, 3 * sizeof( float ) );
	memset( &at<float>( cam, build::gamecam_move ), 0, 6 * sizeof( float ) );
	at<float>( cam, build::gamecam_yaw )   = yaw;
	at<float>( cam, build::gamecam_pitch ) = -pitch;
}

// Where a ray meets a unit or the ground, whichever is nearer. direction has length 1. Returns the unit, or null.
void* mk::ray_hit( const float origin[3], const float direction[3], void* skip, float out[3] )
{
	ground_hit( origin, direction, out );
	float reach = 0;
	for ( int i = 0; i < 3; ++i )
	{
		reach += ( out[i] - origin[i] ) * direction[i];
	}
	void* found   = nullptr;
	void* manager = objman();
	auto  objects = at<void**>( manager, build::objman_objects );
	for ( uint32_t n = 0; n < at<uint32_t>( manager, build::objman_object_count ); ++n )
	{
		void*       unit  = objects[n];
		const char* name  = unit ? &at<char>( unit, build::object_name ) : "";
		bool        techn = !strncmp( name, "i_techn:", 8 );
		if ( unit == skip || ( !techn && strncmp( name, "i_human:", 8 ) ) )
		{
			continue;
		}
		// ponytail: a unit is a ball here (1.8 m vehicle, 0.8 m soldier); use the engine's collision test when that is too coarse
		float* position  = &at<float>( unit, build::unit_position );
		float  centre[3] = { position[0] - origin[0], position[1] + ( techn ? 1.3f : 0.9f ) - origin[1], position[2] - origin[2] };
		float  radius    = techn ? 1.8f : 0.8f;
		float  along     = centre[0] * direction[0] + centre[1] * direction[1] + centre[2] * direction[2];
		float  distance  = centre[0] * centre[0] + centre[1] * centre[1] + centre[2] * centre[2];
		float  off       = distance - along * along;
		// a ray that starts inside a ball, as one from a lying soldier beside his comrade, does not hit it
		if ( along > 0 && along < reach && off < radius * radius && distance > radius * radius )
		{
			reach = along;
			found = unit;
		}
	}
	for ( int i = 0; found && i < 3; ++i )
	{
		out[i] = origin[i] + direction[i] * reach;
	}
	return found;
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
	float range    = slot<float ( * )( void* )>( land, build::landbase_vt_range )( land ) * 3.0f;
	bool  hit      = slot<bool ( * )( void*, float*, float*, float, int )>( land, build::landbase_vt_ray )( land, point, dir, range, 0 );
	for ( int i = 0; i < 3; ++i )
	{
		out[i] = hit ? point[i] : origin[i] + direction[i] * range;
	}
	return hit;
}
