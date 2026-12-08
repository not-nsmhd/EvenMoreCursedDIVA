#pragma once
#include "Common/Types.h"
#include "Common/MathExt.h"
#include "Common/Color.h"
#include "IO/FileSystem/FileSystem.h"
#include <SDL3/SDL_stdinc.h>
#include <tinyxml2.h>
#include "XmlStreamPrinter.h"
#include "IO/Path/File.h"

namespace Starshine::Xml
{
	constexpr std::string_view Extension = "xml";

	using Document = tinyxml2::XMLDocument;
	using Printer = tinyxml2::XMLPrinter;
	using Element = tinyxml2::XMLElement;
	using Attribute = tinyxml2::XMLAttribute;
	using Node = tinyxml2::XMLNode;
	using Text = tinyxml2::XMLText;
	using Error = tinyxml2::XMLError;

	inline bool Parse(Document& doc, const char* text, size_t textSize) { return doc.Parse(text, textSize) == Error::XML_SUCCESS; }
	inline bool ParseFromFile(Document& doc, std::string_view filePath)
	{
		auto fs = IO::FileSystem::GetInstance();
		std::string fullPath = fs->GetFullFilePath(filePath);

		if (!fullPath.empty())
			return doc.LoadFile(fullPath.c_str()) == Error::XML_SUCCESS;

		return false;
	}

	inline void Write(Document& doc, IO::IStream& stream)
	{
		assert(stream.IsWritable());
		StreamPrinter streamPrinter(stream);
		doc.Print(&streamPrinter);
	}

	inline void WriteToFile(Document& doc, std::string_view filePath)
	{
		IO::FileStream fileStream = IO::File::CreateWrite(filePath);
		Write(doc, fileStream);
		fileStream.Close();
	}

	inline Element* GetRootElement(Document& doc) { return doc.RootElement(); }
	inline const Element* GetRootElement(const Document& doc) { return doc.RootElement(); }

	inline Element* FindElement(Element* element, std::string_view name)
	{
		if (SDL_strncmp(element->Name(), name.data(), name.size()) == 0) { return element; }
		return element->FirstChildElement(name.data());
	}

	inline const Element* FindElement(const Element* element, std::string_view name)
	{
		if (SDL_strncmp(element->Name(), name.data(), name.size()) == 0) { return element; }
		return element->FirstChildElement(name.data());
	}

	inline const Attribute* FindAttribute(Element* element, std::string_view name) { return element->FindAttribute(name.data()); }
	inline const Attribute* FindAttribute(const Element* element, std::string_view name) { return element->FindAttribute(name.data()); }

	inline size_t GetNameLength(Element* element) { size_t len = SDL_strlen(element->Name()); return MathExtensions::Min(len, 256ULL); }
	inline size_t GetNameLength(const Element* element) { size_t len = SDL_strlen(element->Name()); return MathExtensions::Min(len, 256ULL); }

	inline size_t GetNameLength(Attribute* attrib) { size_t len = SDL_strlen(attrib->Name()); return MathExtensions::Min(len, 256ULL); }
	inline size_t GetNameLength(const Attribute* attrib) { size_t len = SDL_strlen(attrib->Name()); return MathExtensions::Min(len, 256ULL); }

	inline size_t GetValueLength(Element* element) { return SDL_strlen(element->Value()); }
	inline size_t GetValueLength(const Element* element) { return SDL_strlen(element->Value()); }

	inline size_t GetValueLength(Attribute* attrib) { return SDL_strlen(attrib->Value()); }
	inline size_t GetValueLength(const Attribute* attrib) { return SDL_strlen(attrib->Value()); }

	static constexpr const char* DefaultColorFormat = "%02x%02x%02x%02x";
	static constexpr const char* DefaultVec2Format = "%f %f";
	static constexpr const char* DefaultIVec2Format = "%d %d";

	inline bool TryGetValue(Color& value, const Attribute* attrib)
	{
		if (attrib != nullptr && GetValueLength(attrib) > 1)
		{
			const char* attribText = attrib->Value();

			u32 r = 0, g = 0, b = 0, a = 0;
			sscanf_s(attribText, DefaultColorFormat, &r, &g, &b, &a);
			value = Color{ static_cast<u8>(r), static_cast<u8>(g), static_cast<u8>(b), static_cast<u8>(a) };
			return true;
		}

		return false;
	}

	inline bool TryGetValue(vec2& value, const Attribute* attrib)
	{
		if (attrib != nullptr && GetValueLength(attrib) > 1)
		{
			const char* attribText = attrib->Value();
			vec2 temp{};

			sscanf_s(attribText, DefaultVec2Format, &temp.x, &temp.y);
			value = temp;
			return true;
		}

		return false;
	}

	inline bool TryGetValue(ivec2& value, const Attribute* attrib)
	{
		if (attrib != nullptr && GetValueLength(attrib) > 1)
		{
			const char* attribText = attrib->Value();
			ivec2 temp{};

			sscanf_s(attribText, DefaultIVec2Format, &temp.x, &temp.y);
			value = temp;
			return true;
		}

		return false;
	}

	inline bool TryGetValue(i32& value, const Attribute* attrib)
	{
		if (attrib != nullptr && GetValueLength(attrib) > 1)
		{
			const char* attribText = attrib->Value();
			i32 temp{};

			sscanf_s(attribText, "%d", &temp);
			value = temp;
			return true;
		}

		return false;
	}

	inline bool TryGetValue(u32& value, const Attribute* attrib)
	{
		if (attrib != nullptr && GetValueLength(attrib) > 1)
		{
			const char* attribText = attrib->Value();
			u32 temp{};

			sscanf_s(attribText, "%u", &temp);
			value = temp;
			return true;
		}

		return false;
	}

	inline bool TryGetValue(bool& value, const Attribute* attrib)
	{
		if (attrib != nullptr && GetValueLength(attrib) > 1)
		{
			const char* attribText = attrib->Value();
			if (SDL_strncmp(attribText, "true", 5) == 0)
				return true;
		}

		return false;
	}

	inline Color TryGetHexColor(const Attribute* attrib)
	{
		Color color{};
		if (TryGetValue(color, attrib))
			return color;

		return {};
	}

	inline vec2 TryGetVec2(const Attribute* attrib)
	{
		vec2 vector{};
		if (TryGetValue(vector, attrib))
			return vector;

		return {};
	}

	inline void SetAttribute(Element* element, std::string_view name, const vec2& value)
	{
		if (!name.empty())
		{
			char valueString[32]{};
			SDL_snprintf(valueString, sizeof(valueString) - 1, DefaultVec2Format, value.x, value.y);
			element->SetAttribute(name.data(), valueString);
		}
	}

	inline void SetAttribute(Element* element, std::string_view name, const ivec2& value)
	{
		if (!name.empty())
		{
			char valueString[32]{};
			SDL_snprintf(valueString, sizeof(valueString) - 1, DefaultIVec2Format, value.x, value.y);
			element->SetAttribute(name.data(), valueString);
		}
	}

	inline void SetAttribute(Element* element, std::string_view name, bool value)
	{
		if (!name.empty())
			element->SetAttribute(name.data(), value ? "true" : "false");
	}

	inline void SetAttribute(Element* element, std::string_view name, const Color& value)
	{
		if (!name.empty())
		{
			char hexColorString[32]{};
			SDL_snprintf(hexColorString, sizeof(hexColorString) - 1, DefaultColorFormat, value.R, value.G, value.B, value.A);
			element->SetAttribute(name.data(), hexColorString);
		}
	}
}
