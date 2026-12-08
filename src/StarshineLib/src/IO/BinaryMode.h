#pragma once
#include "Common/Types.h"
#include <SDL3/SDL_endian.h>

namespace Starshine::IO
{
	enum class PointerSize : u8
	{
		Size32Bit,
		Size64Bit,

#if defined (_WIN64)
		Native = Size64Bit
#else
		Native = Size32Bit
#endif
	};

	enum class Endianess : u8
	{
		Little,
		Big,
		
		// NOTE/HACK???: Fuck it, let SDL decide it for me (I don't really feel like working on software targeting GameCube/Wii right now)
		Native = (SDL_BYTEORDER == SDL_LIL_ENDIAN) ? Little : Big
	};
}
