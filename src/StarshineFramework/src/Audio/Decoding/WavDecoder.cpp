#include "WavDecoder.h"
#include <SDL3/SDL_iostream.h>
#include <array>

namespace Starshine::Audio
{
	using WavFileID = std::array<char, 4>;
	using ID3FrameID = std::array<char, 4>;

	static constexpr WavFileID RiffHeaderID { 'R', 'I', 'F', 'F' };
	static constexpr WavFileID WaveTypeID { 'W', 'A', 'V', 'E' };
	static constexpr WavFileID FormatSegmentID { 'f', 'm', 't', ' ' };
	static constexpr WavFileID DataSegmentID { 'd', 'a', 't', 'a' };
	static constexpr WavFileID ID3MetadataSegmentID { 'i', 'd', '3', ' ' };

	static constexpr ID3FrameID ID3LoopFrameID { 'T', 'X', 'X', 'X' };

	struct WavSegment
	{
		WavFileID Name{};
		i32 Size{};
	};

	// NOTE: no way we're doing compiler-specific hacks already
#ifdef _MSC_VER
__pragma (pack(push, 1))
#endif // _MSC_VER
	struct ID3Frame
	{
		ID3FrameID Name{};
		i32 Size{};
		i16 Flags{};
	};
#ifdef _MSC_VER
__pragma (pack(pop))
#endif // _MSC_VER

	// NOTE: https://learn.microsoft.com/en-us/windows/win32/api/mmreg/ns-mmreg-waveformatex
	struct WavFormat
	{
		i16 DataFormat{}; // NOTE: Must be 1 (WAVE_FORMAT_PCM)
		u16 Channels{};
		u32 SamplesPerSecond{};
		u32 AvgBytesPerSec{};
		u16 BlockAlign{};
		u16 BitsPerSample{};
	};

	void ReadID3Frame(SDL_IOStream* stream, ID3Frame& frame)
	{
		SDL_ReadIO(stream, &frame.Name, sizeof(ID3FrameID));
		SDL_ReadS32BE(stream, &frame.Size);
		SDL_ReadS16BE(stream, &frame.Flags);
	}

	std::string ReadNullTerminatedString(SDL_IOStream* stream, size_t maxLength)
	{
		size_t readLength = 0;
		size_t readPos = SDL_TellIO(stream);

		while (SDL_TellIO(stream) < SDL_GetIOSize(stream))
		{
			char c = 0;
			SDL_ReadS8(stream, (i8*)&c);

			if (c == 0 || readLength + 1 > maxLength)
			{
				break;
			}

			readLength++;
		}

		if (readLength == 0)
		{
			return "";
		}

		std::string result = std::string(readLength, '\0');

		SDL_SeekIO(stream, readPos, SDL_IO_SEEK_SET);
		SDL_ReadIO(stream, result.data(), readLength);
		
		if (readLength < maxLength)
		{
			SDL_SeekIO(stream, 1, SDL_IO_SEEK_CUR);
		}

		return result;
	}

	const char* WavDecoder::GetFileExtension() const
	{
		return ".wav";
	}

	bool WavDecoder::ParseEncodedData(const void* encodedData, size_t encodedDataSize, DecoderOutput& output)
	{
		if (encodedData != nullptr && encodedDataSize > 0)
		{
			SDL_IOStream* memStream = SDL_IOFromConstMem(encodedData, static_cast<int>(encodedDataSize));

			// --- Initial RIFF Header

			WavSegment riffHeader{};
			SDL_ReadIO(memStream, &riffHeader, sizeof(WavSegment));

			if (riffHeader.Name != RiffHeaderID)
			{
				SDL_CloseIO(memStream);
				return false;
			}

			WavFileID riffDataType{};
			SDL_ReadIO(memStream, &riffDataType, sizeof(WavFileID));

			if (riffDataType != WaveTypeID)
			{
				SDL_CloseIO(memStream);
				return false;
			}

			// --- Format Segment
			WavSegment formatSegment{};
			SDL_ReadIO(memStream, &formatSegment, sizeof(WavSegment));

			if (formatSegment.Name != FormatSegmentID)
			{
				SDL_CloseIO(memStream);
				return false;
			}

			WavFormat audioFormat{};
			SDL_ReadIO(memStream, &audioFormat, sizeof(WavFormat));

			// --- Data Segment

			WavSegment dataSegment{};
			SDL_ReadIO(memStream, &dataSegment, sizeof(WavSegment));

			if (dataSegment.Name != DataSegmentID)
			{
				SDL_CloseIO(memStream);
				return false;
			}

			output.ChannelCount = audioFormat.Channels;
			output.SampleRate = audioFormat.SamplesPerSecond;
			output.SampleCount = static_cast<size_t>(dataSegment.Size) / sizeof(i16);
			output.SampleData = std::make_unique<i16[]>(output.SampleCount);

			SDL_ReadIO(memStream, output.SampleData.get(), output.SampleCount * sizeof(i16));

			// --- ID3 Metadata (used for looping, optional)

			size_t remainingFileSize = encodedDataSize - (44ULL + dataSegment.Size);
			size_t metadataStartPos = SDL_TellIO(memStream) + sizeof(WavSegment);

			if (remainingFileSize > 0)
			{
				WavSegment metadataSegment{};
				SDL_ReadIO(memStream, &metadataSegment, sizeof(WavSegment));
				SDL_CloseIO(memStream);

				// NOTE: https://id3.org/id3v2.3.0
				if (metadataSegment.Name == ID3MetadataSegmentID)
				{
					SDL_IOStream* id3Stream = SDL_IOFromConstMem(&((u8*)encodedData)[metadataStartPos], metadataSegment.Size);

					u32 id3Signature = 0;
					SDL_ReadU32BE(id3Stream, &id3Signature);
					if (id3Signature != 0x49443303) // 'I', 'D', '3', 0x03
					{
						// Oh well, no custom looping position for us
						SDL_CloseIO(id3Stream);
						return true;
					}

					SDL_SeekIO(id3Stream, 5, SDL_IO_SEEK_CUR); // Second version byte + flags (unused)
					u8 metadataSize = 0;
					SDL_ReadU8(id3Stream, &metadataSize);

					if (metadataSegment.Size - SDL_TellIO(id3Stream) < metadataSize)
					{
						SDL_CloseIO(id3Stream);
						return true;
					}

					// --- Loop Start
					ID3Frame id3Frame{};
					ReadID3Frame(id3Stream, id3Frame);

					u8 encoding = 0;
					SDL_ReadU8(id3Stream, &encoding);

					std::string frameName = ReadNullTerminatedString(id3Stream, id3Frame.Size);
					if (frameName != "LoopStart")
					{
						SDL_CloseIO(id3Stream);
						return true;
					}

					std::string frameValue = ReadNullTerminatedString(id3Stream, id3Frame.Size - (frameName.length() + 2));
					output.LoopStart = std::stoull(frameValue);

					// --- Loop End
					ReadID3Frame(id3Stream, id3Frame);

					SDL_ReadU8(id3Stream, &encoding); // Encoding

					frameName = ReadNullTerminatedString(id3Stream, id3Frame.Size);
					if (frameName != "LoopEnd")
					{
						output.LoopStart = 0;
						SDL_CloseIO(id3Stream);
						return true;
					}

					frameValue = ReadNullTerminatedString(id3Stream, id3Frame.Size - (frameName.length() + 2));
					output.LoopEnd = std::stoull(frameValue);
					output.IsLooped = true;
				}
			}

			return true;
		}

		return false;
	}
}
