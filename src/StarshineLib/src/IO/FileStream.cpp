#include "FileStream.h"
#include "Common/Logging/Logging.h"

namespace Starshine::IO
{
	namespace
	{
		static constexpr const char* LogName = "Starshine::IO";

		void LogStreamOpenError(std::string_view filePath)
		{
			LogError(LogName, "(SDL3) Failed to open/create file stream\"%s\". Error: %s", filePath.data(), SDL_GetError());
		}
	}

	FileStream::FileStream(FileStream&& other) : FileStream()
	{
		readable = other.readable;
		writable = other.writable;
		position = other.position;
		size = other.size;
		sdlStream = other.sdlStream;

		other.readable = false;
		other.writable = false;
		other.position = {};
		other.size = {};
		other.sdlStream = nullptr;
	}

	FileStream::~FileStream()
	{
		Close();
	}

	bool FileStream::IsOpen() const
	{
		return sdlStream != nullptr;
	}

	bool FileStream::IsReadable() const
	{
		return readable;
	}

	bool FileStream::IsWritable() const
	{
		return writable;
	}

	size_t FileStream::GetPosition() const
	{
		return position;
	}

	size_t FileStream::GetSize() const
	{
		return size;
	}

	size_t FileStream::Seek(size_t position)
	{
		if (sdlStream != nullptr)
		{
			i64 resultPos = SDL_SeekIO(sdlStream, static_cast<Sint64>(position), SDL_IO_SEEK_SET);
			if (resultPos != -1)
			{
				this->position = static_cast<size_t>(resultPos);
				return this->position;
			}
			else
			{
				LogError(LogName, "(SDL3) Failed to seek file stream \"%s\". Error: %s", filePath.data(), SDL_GetError());
			}
		}
		return 0;
	}

	size_t FileStream::ReadBuffer(void* dest, size_t size)
	{
		if (sdlStream != nullptr)
		{
			size_t readDataSize = SDL_ReadIO(sdlStream, dest, size);
			position += readDataSize;
			return readDataSize;
		}
		return 0;
	}

	size_t FileStream::WriteBuffer(const void* src, size_t size)
	{
		if (sdlStream != nullptr)
		{
			size_t writtenDataSize = SDL_WriteIO(sdlStream, src, size);
			position += writtenDataSize;

			if (position > (GetSize() - writtenDataSize))
			{
				this->size += writtenDataSize;
			}

			return writtenDataSize;
		}
		return 0;
	}

	void FileStream::OpenRead(std::string_view filePath)
	{
		sdlStream = SDL_IOFromFile(filePath.data(), "rb");

		if (sdlStream != nullptr)
		{
			readable = true;
			size = SDL_GetIOSize(sdlStream);
			this->filePath = filePath;
		}
		else
		{
			LogStreamOpenError(filePath);
		}
	}

	void FileStream::OpenReadWrite(std::string_view filePath)
	{
		sdlStream = SDL_IOFromFile(filePath.data(), "r+b");

		if (sdlStream != nullptr)
		{
			readable = true;
			writable = true;
			size = SDL_GetIOSize(sdlStream);
			this->filePath = filePath;
		}
		else
		{
			LogStreamOpenError(filePath);
		}
	}

	void FileStream::CreateWrite(std::string_view filePath)
	{
		sdlStream = SDL_IOFromFile(filePath.data(), "wb");

		if (sdlStream != nullptr)
		{
			writable = true;
			size = SDL_GetIOSize(sdlStream);
			this->filePath = filePath;
		}
		else
		{
			LogStreamOpenError(filePath);
		}
	}

	void FileStream::Close()
	{
		if (sdlStream != nullptr)
		{
			SDL_CloseIO(sdlStream);
			sdlStream = nullptr;
		}
	}
}
