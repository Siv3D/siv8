//-----------------------------------------------
//
//	This file is part of the Siv3D Engine.
//
//	Copyright (c) 2008-2026 Ryo Suzuki
//	Copyright (c) 2016-2026 OpenSiv3D Project
//
//	Licensed under the MIT License.
//
//-----------------------------------------------

# include <array>
# include <Siv3D/TextEncoding.hpp>
# include <Siv3D/BinaryFileReader.hpp>
# include <Siv3D/FormatData.hpp>

namespace s3d
{
	namespace
	{
		static constexpr std::array TextEncodingStrings =
		{
			U"UTF8_NO_BOM"_sv,
			U"UTF8_WITH_BOM"_sv,
			U"UTF16LE"_sv,
			U"UTF16BE"_sv,
		};
	}

	////////////////////////////////////////////////////////////////
	//
	//	Formatter
	//
	////////////////////////////////////////////////////////////////

	void Formatter(FormatData& formatData, const TextEncoding value)
	{
		formatData.string.append(TextEncodingStrings[FromEnum(value)]);
	}

	namespace Unicode
	{
		////////////////////////////////////////////////////////////////
		//
		//	GetTextEncoding
		//
		////////////////////////////////////////////////////////////////

		bool GetTextEncoding(const IReader& reader, TextEncoding& encoding)
		{
			if (not reader.isOpen())
			{
				return false;
			}

			const int64 pos = reader.getPos();
			const int64 size = reader.size();
			if ((pos < 0) || (size < pos))
			{
				return false;
			}

			const int64 remaining = (size - pos);
			uint8 bom[3]{};
			if ((2 <= remaining) && (not reader.lookaheadFully(bom, pos, (remaining < 3) ? 2 : 3)))
			{
				return false;
			}

			if ((bom[0] == 0xEF) && (bom[1] == 0xBB) && (bom[2] == 0xBF))
			{
				encoding = TextEncoding::UTF8_WITH_BOM;
			}
			else if ((bom[0] == 0xFF) && (bom[1] == 0xFE))
			{
				encoding = TextEncoding::UTF16LE;
			}
			else if ((bom[0] == 0xFE) && (bom[1] == 0xFF))
			{
				encoding = TextEncoding::UTF16BE;
			}
			else
			{
				encoding = TextEncoding::UTF8_NO_BOM;
			}

			return true;
		}

		TextEncoding GetTextEncoding(const IReader& reader)
		{
			TextEncoding encoding;
			return (GetTextEncoding(reader, encoding) ? encoding : TextEncoding::UTF8_NO_BOM);
		}

		TextEncoding GetTextEncoding(const FilePathView path)
		{
			return GetTextEncoding(BinaryFileReader{ path });
		}
	}
}
