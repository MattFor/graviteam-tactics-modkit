// Graviteam Tactics Modkit: the interface between the loader and a mod.
// A mod is a DLL in <game>/modkit/mods that exports gtm_mod_init.
#ifndef GTMOD_H
#define GTMOD_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif

#define GTM_API_VERSION 5

	// An engine message handler. The message begins with two pointers, the second one its name.
	typedef void ( *gtm_message_fn )( void* object, void* message, void* user );

	// The seconds of game time that a "tick" message is for.
	static inline float gtm_message_seconds( const void* message )
	{
		return *( const float* )( ( const char* )message + 2 * sizeof( void* ) );
	}

// Before the name of a function that hook_vtable puts into the engine, and in the type of one that a mod calls there.
// The 32-bit engine (Steel Armor) passes the object in a register, and the function removes its own arguments: it needs
// the exact number of them.
#ifdef _WIN64
	#define GTM_METHOD
#else
	#define GTM_METHOD __thiscall
#endif

	// A console command. Write the answer into reply (a C string of at most reply_size bytes).
	typedef void ( *gtm_command_fn )( const char* args, char* reply, size_t reply_size, void* user );

	enum
	{
		GTM_BEFORE = 0, // run before the engine's own handler
		GTM_AFTER  = 1, // run after it
	};

	// What the player asks of the vehicle he drives. The loader applies it in every simulation step.
	typedef struct gtm_vehicle_input
	{
		float throttle;       // -1 full reverse .. 1 full forward
		float steer;          // -1 left .. 1 right
		float brake;          // 0 .. 1
		int   aim;            // 1: the gunner lays the gun so that a shell reaches target. Since version 3, 2: the bore points at target
		float target[3];      // a point in the world
		int   fire;           // 1: fire the weapon in use as soon as a round is loaded; the crew loads the next one
		int   fire_secondary; // 1: fire the other weapon on the same mount, such as the coaxial machine gun
		int   shell;          // 1 + the index of the shell type the crew loads next; 0 leaves the choice to the crew
	} gtm_vehicle_input;

	typedef struct gtm_vehicle_state
	{
		float position[3]; // metres, y is up
		float forward[3];
		float speed; // m/s, negative in reverse
		float rpm;
		int   gear; // 0 neutral, 1.. forward, -1.. reverse
		int   alive;
		int   driver; // a driver is at his place
		// from here on: the place and the weapon in use (vehicle_use), or the main gun of a vehicle that is not taken
		int   gunner; // the place is manned, and the crew does not carry the gun
		float turret; // rad from the hull's forward, negative left
		float gun;    // rad, positive up
		int   loaded; // the weapon holds a round
		float reload; // seconds until it does
		int   rounds; // rounds left of the shell type in use
		int   shots;  // shots the weapon has fired
		int   shell;  // index of the shell type in use, -1 without a weapon
		float muzzle[3];
		float gun_forward[3]; // where the weapon points now
		float drop;           // metres a shell falls on the way to the target of vehicle_input, -1 when it cannot reach it
	} gtm_vehicle_state;

	// One place of a vehicle's or gun's crew.
	typedef struct gtm_place
	{
		const char* name;    // the game's name of it: "wp_gunner", "wp_mgunner", "wp_commander", "wp_driver"
		void*       soldier; // who sits there, or NULL
		int         manned;  // somebody fit serves its weapons
		int         weapons; // how many weapons it has
		int         mounted; // how many of them turn with its turret or mount; those come first, and only they can be aimed
	} gtm_place;

	enum
	{
		GTM_TRACKED,
		GTM_WHEELED,
		GTM_HALF_TRACK,
		GTM_GUN, // its crew turns and pushes it, or it stands in one place
		GTM_PLANE,
		GTM_HELICOPTER
	};

	typedef struct gtm_weapon
	{
		const char* name;      // the game's name of it: "M3", "M1919A4"
		int         automatic; // it fires bursts
		int         loaded;
		int         rounds; // rounds left of the shell type in use
		int         shots;  // shots it has fired
	} gtm_weapon;

	// One type of ammunition a vehicle carries.
	typedef struct gtm_shell
	{
		const char* name;   // the game's name of it: "M3_M61"
		int         rounds; // rounds left
		int         main;   // 1 when it fits the weapon in use
	} gtm_shell;

	// What the player asks of the soldier he moves. The loader applies it in every simulation step.
	typedef struct gtm_soldier_input
	{
		float move[3];   // the direction to go, in the world; all zero: stay
		int   run;       // 1: run; a prone soldier has one speed
		int   prone;     // 1: lie down, 0: stand up
		int   aim;       // 1: turn to target while he stays in place
		float target[3]; // a point in the world
		int   fire;      // 1: stop and fire his first weapon at target
	} gtm_soldier_input;

	typedef struct gtm_soldier_state
	{
		float       position[3];
		float       yaw;    // rad, 0 is +z, pi/2 is +x
		float       health; // 1 is fit
		int         alive;
		int         on_foot; // 0 while he sits in a vehicle: position is not valid then
		int         able;    // 1: he does what soldier_input asks; 0 while he is wounded, stunned or not on foot
		int         prone;
		int         aimed;  // he faces the target
		int         loaded; // his first weapon holds a round
		int         rounds; // rounds left for it
		int         shots;  // shots it has fired
		const char* weapon; // the game's name of it: "B_792"
	} gtm_soldier_state;

	// Since version 3: what the game's own texts say about a type of ammunition.
	typedef struct gtm_shell_info
	{
		const char* name;       // "5 cm PzGr.39"
		const char* short_name; // "PzGr.39"
		const char* kind;       // "AP", "APC", "APHE", "APCR", "HEAT", "HE", "FRAG", "SMK", "CAN", "FL"
	} gtm_shell_info;

	// Since version 3: what a man sees at his place in a vehicle.
	typedef struct gtm_sight
	{
		const char* name;     // the game's name of the sight he uses: "m38"
		int         optical;  // 0: he looks over the gun or out of the hatch
		float       eye[3];   // in the world
		float       right[3]; // the way he looks now
		float       up[3];
		float       forward[3];
		float       fov;      // rad, the field of view of the sight
		float       zoom;     // its magnification
		float       hatch[3]; // where he stands in the open hatch, or eye when he has none
	} gtm_sight;

	// Since version 3: what the player's side knows of a unit.
	enum
	{
		GTM_HIDDEN,
		GTM_CONTACT, // something is there; the place is not exact
		GTM_SEEN,
		GTM_LOST // seen before; the place is the last known one
	};

	// Since version 3: the parts of a vehicle that vehicle_damage reports.
	enum
	{
		GTM_ENGINE,
		GTM_TRANSMISSION,
		GTM_LEFT_TRACK,
		GTM_RIGHT_TRACK,
		GTM_WHEELS, // of a vehicle without tracks
		GTM_BARREL,
		GTM_GUN_DRIVE,    // what raises the gun
		GTM_TURRET_DRIVE, // what turns the turret
		GTM_OPTICS,
		GTM_RADIO,
		GTM_FUEL_TANKS,
		GTM_AMMO_RACKS,
		GTM_BATTERY,
		GTM_AUTOLOADER,
		GTM_FIRE, // 1 while the vehicle burns
		GTM_PARTS
	};

	// Since version 4: all that one player steers himself, for a multiplayer mod.
	typedef struct gtm_hand
	{
		void*             vehicle; // or NULL
		gtm_vehicle_input drive;
		int               place, weapon;                  // as in vehicle_use
		int               fires, fire_place, fire_weapon; // vehicle_fire was called this many times, last with these
		void*             soldier;                        // or NULL
		gtm_soldier_input walk;
		int               throws; // soldier_throw was called this many times, last with this point
		float             throw_at[3];
		int               rides; // soldier_mount or soldier_dismount was called this many times by another mod than that of session,
		void*             rider; // last for him
		void*             ride;  // and this vehicle, NULL when he got out
		int               ride_place;
	} gtm_hand;

	// Since version 4: what session returns.
	enum
	{
		GTM_SESSION = 1,
		GTM_GUEST   = 2, // another PC decides: hits do no damage here
		GTM_CHEATS  = 4, // the host allows cheats

		// Since version 5.
		GTM_NO_CONTROL = 8 // the host does not allow a player to steer a unit: vehicle_take and soldier_take return -1
	};

	// Since version 3: one line of a page in the options menu.
	enum
	{
		GTM_HEADING,
		GTM_TOGGLE, // value 0 or 1
		GTM_NUMBER, // value from low to high in steps
		GTM_CHOICE, // value is the index of one of choices
		GTM_KEY,    // value is a Windows virtual-key code, 0 for none
		GTM_ACTION, // a button: changed is called, value may be NULL
		GTM_TEXT    // since version 4: the player types printable ASCII. choices points to a char[high] of the mod instead,
		            // value may be NULL, and low 1 shows stars, for a password
	};

	typedef struct gtm_option
	{
		int                kind;
		const char*        section; // where the value is in the settings file of the mod, modkit/mods/<mod>.ini
		const char*        key;     // NULL: the value is not saved
		const char*        label;   // since version 4: the menu leaves the row out while this is ""
		float*             value;   // of the mod. The loader reads it from the file once and writes it when the player changes it
		float              low, high, step;
		const char* const* choices; // NULL after the last one
	} gtm_option;

	// Runs after the player changed the option with this index, or chose the action.
	typedef void ( *gtm_option_fn )( int index, void* user );

// What engine_find fills in.
#define GTM_NOWHERE ( ( uintptr_t )0xfff00000 )
	typedef struct gtm_found
	{
		const char* name; // in the map
		uintptr_t   value;
	} gtm_found;

	typedef struct gtm_api
	{
		uint32_t version; // GTM_API_VERSION of the loader

		// Writes one line to modkit/modkit.log.
		void ( *log )( const char* fmt, ... );

		// Base address of a loaded engine library ("adv_physic" or "adv_physic.codelib"), or NULL.
		// Steel Armor has other libraries: its units are in "basic_physic".
		void* ( *module )( const char* name );

		// The engine object "cls:instance" ("i_select", "select"), or NULL while it does not exist.
		// Main thread only: call it from a message handler or a command.
		void* ( *find )( const char* cls, const char* instance );

		// Runs fn around a named message of an object ("i_gamecam", "gamecam", "tick").
		// The loader installs the hook when the object appears and again after the engine rebuilds it.
		// Returns 0, or -1 when the hook table is full.
		int ( *on_message )( const char* cls, const char* instance, const char* message, int when, gtm_message_fn fn, void* user );

		// Adds a console command (see docs/console.md). name and help must stay valid.
		int ( *add_command )( const char* name, const char* help, gtm_command_fn fn, void* user );

		// 1 while the key or mouse button (a Windows virtual-key code) is held, also when the game does not see it.
		int ( *key_down )( int vk );

		// Hides a key or mouse button from the game (on = 1) or gives it back (on = 0). key_down still reports it.
		void ( *capture_key )( int vk, int on );

		// Triggers a control of the game by its name in the key binding table ("do_pause", "do_attach"):
		// down = 1 is the key press, down = 0 the release. Returns -1 while the game has no controls.
		int ( *control )( const char* name, int down );

		// Points the "call rel32" instruction at site to target. Returns the function it called before, or NULL.
		void* ( *hook_call )( void* site, void* target );

		// Replaces the vtable slot at offset. Returns the old function, or NULL. Both are GTM_METHOD functions.
		void* ( *hook_vtable )( void* vtable, size_t offset, void* target );

		// Mouse movement in counts since the last call.
		void ( *mouse_delta )( int* dx, int* dy );

		// 1 when the key went down since the last call for it. It does not miss a tap shorter than a frame.
		int ( *key_pressed )( int vk );

		// The game layer. A unit is a vehicle, a gun or a soldier (the engine's i_techn and i_human objects).

		// The unit the player has selected, or NULL.
		void* ( *selected )( void );
		void ( *select )( void* unit );

		// The vehicle a unit is, or the one a soldier sits in. NULL for a soldier on foot: soldier_take is for him.
		void* ( *vehicle_of )( void* unit );

		// The engine's name of a unit ("tec_18882221"): find( "i_techn", name ) returns it again.
		const char* ( *unit_name )( void* unit );

		// 1 when the unit fights on the player's side.
		int ( *unit_is_players )( void* unit );

		// Gives one vehicle to the player: its AI driver and gunner stop, and vehicle_input steers it.
		// Returns -1 for NULL, a vehicle without a live crew, and an aircraft that is shot down or has flown home.
		// Time goes back to normal speed, and a mission script cannot speed it up until the release. The player can.
		int ( *vehicle_take )( void* vehicle );
		void ( *vehicle_release )( void );

		// The vehicle the player has, or NULL: also after the game removed it, so ask before each use of the pointer.
		void* ( *vehicle_taken )( void );
		void ( *vehicle_input )( const gtm_vehicle_input* input );
		int ( *vehicle_state )( void* vehicle, gtm_vehicle_state* out );

		// The shell types of a vehicle, from index 0. Returns -1 when index is past the last one.
		int ( *vehicle_shell )( void* vehicle, int index, gtm_shell* out );

		// Puts the game's free camera at position, looking along yaw (0 is +z, pi/2 is +x) and pitch (positive up).
		// Call it before the game's own camera update: GTM_BEFORE on "i_gamecam", "gamecam", "tick".
		void ( *camera_set )( const float position[3], float yaw, float pitch );
		int ( *camera_get )( float position[3], float forward[3] );

		// Where a ray meets the ground. Returns 0 and the far end of the ray when it meets nothing.
		int ( *ground_hit )( const float origin[3], const float direction[3], float out[3] );

		// Where a ray meets a unit or the ground, whichever is nearer: the point a player aims at.
		// direction has length 1, skip is a unit the ray ignores. It also ignores a unit it starts inside.
		// Returns the unit, or NULL for the ground.
		void* ( *ray_hit )( const float origin[3], const float direction[3], void* skip, float out[3] );

		// Sets the vertical field of view of the camera when radians is above zero: a smaller angle zooms in.
		// Returns the value it had, so a mod can put it back.
		float ( *camera_fov )( float radians );

		// Where a point of the world is on the screen, in pixels. Returns 0 when it is behind the camera.
		int ( *screen_point )( const float world[3], float* x, float* y );

		// 2D drawing in screen pixels from the top left corner, with colours as 0xAARRGGBB.
		// It works only while the engine draws a frame: call it from a handler of the "render" message of
		// "i_cursor", "cursor". GTM_AFTER draws over the game's own interface.
		void ( *draw_size )( int* width, int* height );
		void ( *draw_text )( int x, int y, uint32_t argb, const char* text );
		void ( *draw_line )( float x0, float y0, float x1, float y1, float width, uint32_t argb );

		// Gives one soldier on foot to the player: soldier_input moves him, and his AI chooses no target.
		// He obeys also when his AI would panic. Returns -1 for a soldier in a vehicle, a dead or wounded one, or NULL.
		int ( *soldier_take )( void* soldier );
		void ( *soldier_release )( void );

		// The soldier the player has, or NULL: also after the game removed him, so ask before each use of the pointer.
		void* ( *soldier_taken )( void );
		void ( *soldier_input )( const gtm_soldier_input* input );
		int ( *soldier_state )( void* soldier, gtm_soldier_state* out );

		// Since version 2.

		// The places of a vehicle's crew, from index 0, and the weapons of a place. Both return -1 past the last one.
		int ( *vehicle_place )( void* vehicle, int index, gtm_place* out );
		int ( *vehicle_weapon )( void* vehicle, int place, int index, gtm_weapon* out );

		// Chooses the place and the weapon of the taken vehicle that vehicle_input aims and fires. vehicle_take starts
		// with the main gun. The rest of the crew fights on by itself. Returns -1 when there is no such weapon.
		int ( *vehicle_use )( int place, int weapon );

		// Fires any weapon of the taken vehicle once, also one that is not in use, such as a smoke launcher.
		// The crew loads it first when it is empty, and gives up after 15 seconds. Returns -1 when there is no such weapon.
		int ( *vehicle_fire )( int place, int weapon );

		// The place a soldier has in his vehicle, or -1 when he is on foot.
		int ( *vehicle_seat )( void* soldier );

		// 1 while the player sees the battle and no menu, map, question or statistics page covers it, nor the options
		// menu of the mods. A mod that holds keys or the mouse must give them back while this is 0.
		int ( *in_battle )( void );

		// The weapons of a soldier: index 0 is the one in his hands, the next are his grenades. Returns -1 past the last one.
		int ( *soldier_weapon )( void* soldier, int index, gtm_weapon* out );

		// The taken soldier throws a grenade at the point, or as far towards it as he can. It takes a few seconds, and
		// soldier_input waits until he is done. Returns -1 when he has none or is throwing one already.
		int ( *soldier_throw )( const float target[3] );

		// Sends a soldier on foot to a place of a vehicle or gun: he walks there and gets in. Place -1 is the free place
		// the crew needs most. Returns -1 when the place is taken or he cannot go.
		int ( *soldier_mount )( void* soldier, void* vehicle, int place );

		// A soldier leaves his vehicle or gun. soldier_state shows him on foot once he is out.
		int ( *soldier_dismount )( void* soldier );

		// What a vehicle is: GTM_TRACKED and the others. -1 when it is none.
		// A plane flies towards the target of vehicle_input, and the throttle changes its speed by a fifth. A helicopter
		// turns to the target: throttle and steer move it, brake 1 climbs and brake -1 goes down.
		int ( *vehicle_kind )( void* vehicle );

		// The units of the battle one by one: class "i_techn" for vehicles and guns, "i_human" for soldiers, index from 0.
		// NULL past the last one.
		void* ( *unit_at )( const char* cls, int index );

		// Since version 3.

		// All units of a class at once: writes at most max of them to out and returns how many there are.
		int ( *units )( const char* cls, void** out, int max );

		// Adds a page to the options menu of the mods. The player opens the menu with a key (Insert) and changes the
		// values there. title, options and all they point to must stay valid; options must not move.
		int ( *menu )( const char* title, gtm_option* options, int count, gtm_option_fn changed, void* user );

		// Opens the page with this title. The same page again, or NULL while the menu is open, closes the menu.
		void ( *menu_show )( const char* title );

		// The name of a key on the keyboard of the player: "W", "Space", "Left mouse button". Writes "none" for 0.
		void ( *key_name )( int vk, char* out, size_t size );

		// More 2D drawing, under the rules of draw_text. size is the height of the letters in pixels.
		void ( *draw_rect )( float x, float y, float width, float height, uint32_t argb );
		void ( *draw_string )( float x, float y, float size, uint32_t argb, const char* text );
		float ( *text_width )( float size, const char* text );

		// The names and the kind of the shell type of a vehicle, for the indexes of vehicle_shell.
		int ( *vehicle_shell_info )( void* vehicle, int index, gtm_shell_info* out );

		// How damaged each part is, from 0 (intact) to 1 (broken), for the first count of GTM_ENGINE and the others.
		// -1: the vehicle has no such part.
		int ( *vehicle_damage )( void* vehicle, float* out, int count );

		// The fuel left, 0 to 1. -1 for a vehicle without an engine.
		float ( *vehicle_fuel )( void* vehicle );

		// The sight a place of the crew uses, and the view through it. An empty place has one too. Returns -1 without a place.
		int ( *vehicle_sight )( void* vehicle, int place, gtm_sight* out );

		// Where the shell in use of the weapon in use is after it flew metres along the bore, with its drop and the wind:
		// for the range marks of a sight. Returns the seconds it takes, or -1 without a weapon.
		float ( *shell_path )( void* vehicle, float metres, float out[3] );

		// Where that shell hits when the gun fires now, and what: the unit, or NULL for the ground, a building or nothing.
		// spread is the radius in metres around the point that takes 95 of 100 shells of a vehicle that stands; may be NULL.
		// Returns 0 when it hits nothing within 20 seconds.
		int ( *shell_hit )( void* vehicle, float out[3], void** unit, float* spread );

		// What the player's side knows of a unit: GTM_HIDDEN and the others, and the place to show on a map.
		// A unit of his own side is always GTM_SEEN.
		int ( *unit_spotted )( void* unit, float position[3] );

		// The battle area: least x, least z, greatest x, greatest z. Returns -1 without a battle.
		int ( *battle_area )( float out[4] );

		// The height of the ground at a place, or 0 without a battle.
		float ( *ground_height )( float x, float z );

		// Where the eyes of a soldier are, for a view from them. They move with his animation. Returns -1 without a soldier.
		int ( *soldier_eye )( void* soldier, float eye[3] );

		// Cheats. unit is a vehicle, a gun or a soldier.

		// Hits do nothing to the unit and the men in it while on is 1. NULL: every unit of the player's side.
		void ( *unit_protect )( void* unit, int on );

		// Fills up the ammunition to the full stock, and the fuel. A mission can start a unit with less than that.
		int ( *unit_refill )( void* unit );

		// Repairs a vehicle, puts out its fire and heals its live crew, or heals a live soldier. A destroyed vehicle stays so.
		int ( *unit_repair )( void* unit );

		// The weapons of a vehicle that load now are ready at once.
		int ( *vehicle_reload )( void* vehicle );

		// Since version 4. Many filled rectangles of one colour, each x, y, width, height. Much faster than draw_rect for each.
		void ( *draw_rects )( const float ( *rects )[4], int count, uint32_t argb );

		// For a multiplayer mod: what the player at this PC steers, and the same for a player elsewhere (1 to 7). Call
		// hand_set for each new state; it takes and releases the units. NULL releases them. Returns -1 when he cannot
		// have the unit.
		void ( *hand_get )( gtm_hand* out );
		int ( *hand_set )( int player, const gtm_hand* state );

		// GTM_SESSION and the others while a multiplayer battle runs, 0 without one. flags -1 only asks. Without
		// GTM_CHEATS the functions that protect, refill, repair and load do nothing.
		int ( *session )( int flags );

		// The damage of a vehicle, or the health of a soldier, as bytes for the same unit on another PC. get returns how
		// many bytes there are, set 0 when they fit the unit; both return -1 for no unit or too little room.
		int ( *unit_damage_get )( void* unit, uint8_t* out, int size );
		int ( *unit_damage_set )( void* unit, const uint8_t* from, int size );

		// Since version 5. For a mod that needs more of the engine than this header has. map comes from tools/gtmap. It
		// says how to find each place in a build of the game that is not known yet. Fills in the values: an address in
		// its library, an offset of a field, or GTM_NOWHERE. Returns how many are not found. Call it in gtm_mod_init.
		int ( *engine_find )( const void* map, size_t size, gtm_found* out, int count );

		// Makes every "call rel32" of a function in its library call target instead. Returns the function, or NULL when
		// nothing calls it.
		void* ( *hook_calls )( void* function, void* target );

		// Hides the cursor of the game and holds it in the middle of the window, for a view that the mouse turns. Call it in
		// each frame of that view. on 0, or a third of a second without a call, gives the cursor back.
		void ( *mouse_hold )( int on );
	} gtm_api;

	// Called once on the game's main thread after the engine has started. Return 0 to stay loaded.
	__declspec( dllexport ) int gtm_mod_init( const gtm_api* api );

#ifdef __cplusplus
}
#endif

#endif
