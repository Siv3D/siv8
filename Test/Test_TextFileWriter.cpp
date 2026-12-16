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

# include "Siv3DTest.hpp"

namespace
{
	constexpr TextEncoding Encodings[] = { TextEncoding::UTF8_NO_BOM, TextEncoding::UTF8_WITH_BOM, TextEncoding::UTF16LE, TextEncoding::UTF16BE };

	std::string EncodedBytes(const StringView text, const TextEncoding encoding)
	{
		if (encoding == TextEncoding::UTF8_NO_BOM)
		{
			return Unicode::ToUTF8(text);
		}
		if (encoding == TextEncoding::UTF8_WITH_BOM)
		{
			return ("\xEF\xBB\xBF" + Unicode::ToUTF8(text));
		}

		const bool bigEndian = (encoding == TextEncoding::UTF16BE);
		std::string bytes = (bigEndian ? "\xFE\xFF" : "\xFF\xFE");
		for (const char16 unit : Unicode::ToUTF16(text))
		{
			const char low = static_cast<char>(unit & 0xFF);
			const char high = static_cast<char>(unit >> 8);
			bytes.push_back(bigEndian ? high : low);
			bytes.push_back(bigEndian ? low : high);
		}
		return bytes;
	}

	void CheckBytes(const FilePathView path, const std::string_view expected)
	{
		BinaryFileReader reader{ path };
		REQUIRE(reader.isOpen());
		REQUIRE(reader.size() == static_cast<int64>(expected.size()));
		std::string actual(expected.size(), '\0');
		REQUIRE(reader.readExact(actual.data(), reader.size()));
		CHECK(actual == expected);
	}
}

TEST_CASE("TextFileWriter.unicodeConverter")
{
	const String input{ U'A', U'\u00A2', U'あ', U'\U0001F600', char32{ 0xD800 }, char32{ 0x110000 }, U'B' };
	const String expected = U"A\u00A2あ\U0001F600\uFFFD\uFFFDB";
	const auto path = Test::OutputPath(U"textwriter/unicode.txt");

	for (const auto encoding : Encodings)
	{
		CAPTURE(static_cast<int32>(encoding));
		TextFileWriter writer{ path, encoding };
		REQUIRE(writer.write(input));
		REQUIRE(writer.close());
		CheckBytes(path, EncodedBytes(expected, encoding));
	}
}

TEST_CASE("TextFileWriter.utf8_malformed_input")
{
	const auto path = Test::OutputPath(U"textwriter/malformed.txt");
	for (const auto encoding : Encodings)
	{
		CAPTURE(static_cast<int32>(encoding));
		TextFileWriter writer{ path, encoding };
		REQUIRE(writer.writelnUTF8("A\xFF" "B"));
		REQUIRE(writer.close());
		if ((encoding == TextEncoding::UTF8_NO_BOM) || (encoding == TextEncoding::UTF8_WITH_BOM))
		{
			CheckBytes(path, EncodedBytes(U"A", encoding) + "\xFF" "B\r\n");
		}
		else
		{
			CheckBytes(path, EncodedBytes(U"A\uFFFDB\r\n", encoding));
		}
	}
}

TEST_CASE("TextFileWriter.chunk_boundaries_and_newlines")
{
	const auto path = Test::OutputPath(U"textwriter/chunks.txt");
	String text(32767, U'a');
	text += U'\U0001F600';
	text += U'\0';
	text += U'あ';
	const std::string utf8 = Unicode::ToUTF8(text);
	const String expected = (text + U"\r\nab\r\n" + text + U"\r\ncd\r\n\r\n");
	const String normalized = (text + U"\nab\n" + text + U"\ncd\n\n");
	for (const auto encoding : Encodings)
	{
		CAPTURE(static_cast<int32>(encoding));
		TextFileWriter writer{ path, encoding };
		REQUIRE(writer.write(text));
		REQUIRE(writer.write(U"\r\na\rb\n"));
		REQUIRE(writer.writeUTF8(utf8));
		REQUIRE(writer.write(U'\r'));
		REQUIRE(writer.writelnUTF8("\nc\rd\r\n"));
		REQUIRE(writer.close());
		CheckBytes(path, EncodedBytes(expected, encoding));

		TextFileReader reader{ path };
		REQUIRE(reader.isOpen());
		CHECK(reader.encoding() == encoding);
		CHECK(reader.readAll() == normalized);
		CHECK(reader.isEOF());
		CHECK_FALSE(reader.hasError());
	}
}

TEST_CASE("TextFileWriter.format_and_stream")
{
	const auto path = Test::OutputPath(U"textwriter/format.txt");
	TextFileWriter writer{ path };
	CHECK(writer.encoding() == TextEncoding::UTF8_WITH_BOM);
	REQUIRE(writer.write(U"x=", 12));
	REQUIRE(writer.writeln(U", y=", 34));
	REQUIRE(writer.writeln());
	REQUIRE(writer.writeln(U'!'));
	writer << U"score=" << 56;
	REQUIRE(writer.flush());
	CHECK_FALSE(writer.hasError());
	REQUIRE(writer.close());
	CHECK(writer.encoding() == TextEncoding::UTF8_NO_BOM);
	CheckBytes(path, EncodedBytes(U"x=12, y=34\r\n\r\n!\r\nscore=56\r\n", TextEncoding::UTF8_WITH_BOM));
}

TEST_CASE("TextFileWriter.append_and_clear")
{
	const auto path = Test::OutputPath(U"textwriter/append.txt");
	TextFileWriter writer{ path, FileWriteMode::Append };
	REQUIRE(writer.write(U'A'));
	REQUIRE(writer.close());
	CheckBytes(path, EncodedBytes(U"A", TextEncoding::UTF8_WITH_BOM));

	for (const auto encoding : Encodings)
	{
		CAPTURE(static_cast<int32>(encoding));
		REQUIRE(Blob{}.save(path));
		REQUIRE(writer.open(path, FileWriteMode::Append, encoding));
		CHECK(writer.encoding() == encoding);
		REQUIRE(writer.write(U'A'));
		REQUIRE(writer.open(writer.path(), FileWriteMode::Append,
			(encoding == TextEncoding::UTF16LE) ? TextEncoding::UTF16BE : TextEncoding::UTF16LE));
		CHECK(writer.encoding() == encoding);
		REQUIRE(writer.writeUTF8("B"));
		REQUIRE(writer.close());
		CheckBytes(path, EncodedBytes(U"AB", encoding));

		REQUIRE(writer.open(path, FileWriteMode::Append));
		REQUIRE(writer.write(U"discard"));
		REQUIRE(writer.clear());
		CHECK(writer.encoding() == encoding);
		REQUIRE(writer.write(U"残"));
		REQUIRE(writer.close());
		CheckBytes(path, EncodedBytes(U"残", encoding));
	}

	for (const auto encoding : { TextEncoding::UTF16LE, TextEncoding::UTF16BE })
	{
		auto truncated = EncodedBytes(U"A", encoding);
		truncated.pop_back();
		REQUIRE((Blob{ truncated.data(), truncated.size() }.save(path)));
		CHECK_FALSE(writer.open(path, FileWriteMode::Append));
		CHECK_FALSE(writer.isOpen());
		CheckBytes(path, truncated);
	}
}

TEST_CASE("TextFileWriter.reopen_move_and_invalid_path")
{
	const auto path = Test::OutputPath(U"textwriter/lifetime.txt");
	const auto other = Test::OutputPath(U"textwriter/other.txt");
	TextFileWriter writer;
	CHECK_FALSE(writer.isOpen());
	CHECK_FALSE(writer.hasError());
	CHECK(writer.flush());
	CHECK(writer.close());
	CHECK_FALSE(writer.write(U"closed"));
	CHECK_FALSE(writer.clear());
	REQUIRE(writer.open(path, TextEncoding::UTF16BE));
	REQUIRE(writer.write(U'A'));
	TextFileWriter moved{ std::move(writer) };
	CHECK_FALSE(writer);
	CHECK_FALSE(writer.hasError());
	CHECK(writer.path().isEmpty());
	CHECK(writer.encoding() == TextEncoding::UTF8_NO_BOM);
	CHECK(writer.flush());
	CHECK(writer.close());
	CHECK_FALSE(writer.writelnUTF8("closed"));
	REQUIRE(writer.open(other, TextEncoding::UTF8_NO_BOM));
	REQUIRE(writer.writeUTF8("other"));
	writer = std::move(moved);
	CHECK_FALSE(moved.isOpen());
	CheckBytes(other, "other");
	CHECK(writer.encoding() == TextEncoding::UTF16BE);
	REQUIRE(writer.write(U'B'));
	CHECK_FALSE(writer.open(U""));
	CHECK_FALSE(writer.hasError());
	CHECK_FALSE(writer.isOpen());
	CHECK(writer.path().isEmpty());
	CHECK(writer.encoding() == TextEncoding::UTF8_NO_BOM);
	CheckBytes(path, EncodedBytes(U"AB", TextEncoding::UTF16BE));
}
