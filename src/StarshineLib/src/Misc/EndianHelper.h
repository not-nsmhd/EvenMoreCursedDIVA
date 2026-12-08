#pragma once
#include "Common/Types.h"
#include <SDL3/SDL_endian.h>

namespace Starshine::Misc
{
	inline u16 ConvertU16ToLE(u16 value) { return SDL_Swap16LE(value); }
	inline u32 ConvertU32ToLE(u32 value) { return SDL_Swap32LE(value); }
	inline u64 ConvertU64ToLE(u64 value) { return SDL_Swap64LE(value); }

	inline i16 ConvertI16ToLE(i16 value) { return SDL_Swap16LE(value); }
	inline i32 ConvertI32ToLE(i32 value) { return SDL_Swap32LE(value); }
	inline i64 ConvertI64ToLE(i64 value) { return SDL_Swap64LE(value); }

	inline f32 ConvertF32ToLE(f32 value) { return SDL_SwapFloatLE(value); }
	inline f64 ConvertF64ToLE(f64 value) { return SDL_SwapFloatLE(value); }

	inline u16 ConvertU16ToBE(u16 value) { return SDL_Swap16BE(value); }
	inline u32 ConvertU32ToBE(u32 value) { return SDL_Swap32BE(value); }
	inline u64 ConvertU64ToBE(u64 value) { return SDL_Swap64BE(value); }
						   								  
	inline i16 ConvertI16ToBE(i16 value) { return SDL_Swap16BE(value); }
	inline i32 ConvertI32ToBE(i32 value) { return SDL_Swap32BE(value); }
	inline i64 ConvertI64ToBE(i64 value) { return SDL_Swap64BE(value); }

	inline f32 ConvertF32ToBE(f32 value) { return SDL_SwapFloatBE(value); }
	inline f64 ConvertF64ToBE(f64 value) { return SDL_SwapFloatBE(value); }
}
