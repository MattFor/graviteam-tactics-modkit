// Finds the places of the engine in the build of the game that is there. A map, made by tools/gtmap from a build that is
// known, holds some of its functions as tokens and says which instruction of them holds which place.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace locate
{
	struct place
	{
		char     name[33];
		uint32_t reference;      // in the build that the map was made from
		uint32_t value;          // in this one, when found
		int      votes, against; // instructions that say so, and those that say something else
		bool     found;
	};

	struct answer
	{
		std::vector<place> places;
		std::string        error;            // why there are no places
		bool               reference = true; // it is the build that the map was made from

		const place* find( const char* name ) const;
	};

	// folder holds the libraries of the engine.
	answer run( const void* map, size_t size, const std::string& folder );
	// Frees the libraries that run() keeps for the next map.
	void forget();
} // namespace locate
