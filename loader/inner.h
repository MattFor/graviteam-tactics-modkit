// Functions of the engine that are not virtual, called by address. The 32-bit engine passes their arguments in
// registers of its own choice, so each one has two bodies in inner.cpp.
#pragma once
#include <cstddef>
#include <cstdint>
#include <functional>

// how the engine calls the step of a vehicle and of a soldier
#ifdef _WIN64
	#define STEP
#else
	#define STEP __stdcall
#endif

namespace inner
{
	using step_fn  = void( STEP* )( void* unit, float dt );
	using carry_fn = void ( * )( void* techn, float* point, float* direction );

	// a vehicle
	void         fire_burst( void* v, void* weapon, uint32_t shots );
	void         fire_round( void* v, void* weapon );
	void         carry( void* v, float point[4], float direction[4] );
	void         turn( float matrix[16], float angle );              // about the vertical
	float        map_edge( float x, float z );                       // metres to the edge of the map, negative beyond it
	int          aircraft( void* v );                                // 0 for none, 1 a plane, 2 a helicopter
	void         free_gun( void* v );                                // for the crew, also when the player sits at it
	bool         players_head( void* v, uint32_t head );             // the game itself moves it for the player, not the crew
	bool         steered( void* v );                                 // it has steered wheels
	bool         fights( void* v );                                  // a fit crew is aboard, and an aircraft flies
	const float* node_matrix( void* v, uint32_t node );              // of its model: right, up, forward and position, four floats each. Null for no node
	uint32_t     node_parent( void* v, uint32_t node );              // ~0 above the last one
	char*        sights( void* v, uint32_t group, uint32_t* count ); // sight[] of a group of the crew

	// its shells
	float muzzle_speed( void* weapon_def, void* shell_def, uint32_t charge );
	float reach( void* weapon_def, void* shell_def );
	float flight_time( void* weapon_def, void* shell_def, float speed, float flat, float up, bool high_arc ); // -1 out of reach

	// The nearest thing between line[0..3] and line[4..7]. False when there is none.
	bool ray( const float line[8], void* skip, float point[3], void** unit );

	// the battle
	void* selected( void* select ); // the unit that the player has selected, or the tank he sits in
	void  select( void* select, void* unit );
	bool  waits( void* intereff );             // for the start or for an answer
	void  free_view( void* gamecam, bool on ); // leaves the view of a crew place, and goes back to it
#ifdef _WIN64
	using clear_fn = void ( * )( void* gamecam, float* eye );
#else
	using clear_fn = void( STEP* )( void* gamecam );
#endif

	// a soldier
	void     reload( void* h, uint32_t weapon, uint32_t shell );
	void     muzzle( void* h, uint32_t weapon, float out[4] );
	void     launch( void* h, uint32_t weapon );
	void     clear_target( void* h );
	void     set_busy( void* h, float seconds ); // human_goal is set
	bool     fit( void* h );
	void     calm( void* h );                              // no suppression, no panic
	uint32_t pose( void* animations, uint32_t animation ); // the pose bits that it plays

#ifdef _WIN64
	// Hooks every call of a function in the library with the units. Returns that function, or null when there is no call.
	void* hook_calls( uintptr_t function, void* target );
#else
	// Hooks each call site of one function. Returns that function, or null with nothing hooked when a site calls another one.
	void* hook_sites( const uintptr_t* sites, size_t count, void* target );
	template <size_t n>
	void* hook_calls( const uintptr_t ( &sites )[n], void* target )
	{
		return hook_sites( sites, n, target );
	}
#endif
	// The same for the functions that take their arguments in registers. The result is called as in 64-bit.
	carry_fn hook_carry( carry_fn target );
	step_fn  hook_attack( step_fn target );
	step_fn  hook_helicopter( step_fn target );
} // namespace inner

// Damage: status.cpp, and status32.cpp for what the older engine keeps in another form.
namespace status
{
	bool is_safe( void* unit );
	bool man_is_safe( void* man );
#ifndef _WIN64
	bool  guards();
	void  each_sight( void* v, const std::function<void( float& damage )>& fn );
	void  more_damage( void* v, float* level );
	float wheel_level( char* wheel );
	void  hurt_wheel( void* v, char* wheel, float damage );
	float track_level( char* track );
	void  set_track( void* v, char* track, bool off );
	void  repair_wheels( void* v );
	void  repair_heads( void* v );
#endif
} // namespace status
