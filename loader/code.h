// The code of an engine library as functions of tokens. A token is what stays of an instruction when the game is built
// again: no addresses, no offsets of fields, no long constants. Nothing here needs Windows: the tests run without the game.
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace code
{
	struct instruction
	{
		uint32_t place; // offset in the image
		uint16_t token;
		uint8_t  size;
		uint8_t  disp, disp_size; // where the displacement is, size 0 without one
		uint8_t  imm, imm_size;   // the same for the constant
		uint8_t  relative;        // 1: the displacement counts from the next instruction, 2: the constant does
	};

	struct function
	{
		uint32_t first, count; // instructions
	};

	struct library
	{
		std::vector<uint8_t>     image; // as Windows maps it
		std::vector<instruction> all;
		std::vector<function>    functions;
	};

	struct match
	{
		int                   function = -1;
		float                 likeness = 0, second = 0; // 0..1, of the best and of the next function
		std::vector<uint32_t> partner;                  // for each token its instruction in the library, ~0 for none
	};

	struct tokens
	{
		const uint16_t* first;
		uint32_t        count;
	};

	bool decode( const uint8_t* at, const uint8_t* end, instruction& out );
	// Lays a library file out as Windows does and takes its code apart. False when it is no 64-bit library.
	bool read( const std::vector<uint8_t>& file, library& out );
	// The operand of an instruction. A relative one comes as an offset in the image.
	int64_t disp( const library& lib, const instruction& i );
	int64_t imm( const library& lib, const instruction& i );
	// The function of the library that is most like each of the wanted ones.
	std::vector<match> find( const library& lib, const std::vector<tokens>& wanted );
} // namespace code
