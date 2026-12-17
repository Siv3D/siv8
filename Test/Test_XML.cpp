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

# include "CodecIOTest.hpp"
# include <bit>

namespace
{
	void CheckError(const Result<XML, Array<XMLParseErrorReason>>& result, const XMLParseErrorCode expected)
	{
		REQUIRE_FALSE(result);
		REQUIRE_FALSE(result.error().isEmpty());
		const auto& error = result.error().front();
		INFO(error.format().toUTF8());
		CHECK(error.code == expected);
		CHECK_FALSE(error.message.isEmpty());
	}
}

TEST_CASE("XML.invalid")
{
	const XML xml;
	CHECK_FALSE(xml);
	CHECK(xml.nodes().isEmpty());
	CHECK(xml.format().isEmpty());
	CHECK(xml.formatUTF8().empty());
	CHECK_FALSE(XML::Parse("<broken>"));
	CHECK(XMLNode{}.type() == XMLNodeType::Invalid);

	const auto missing = xml.root()[U"Window"].child("width");
	CHECK_FALSE(missing);
	CHECK_FALSE(missing.parent());
	CHECK_FALSE(missing.firstChild().nextSibling());
	CHECK(missing.children("item").isEmpty());
	CHECK(missing.attributes().isEmpty());
	CHECK_FALSE(missing.getOpt<String>());
	CHECK(missing.getOr<int32>(800) == 800);
	CHECK_THROWS_AS((void)missing.get<int32>(), Error);
	CHECK_THROWS_AS((void)missing.at("width"), Error);

	const auto attr = missing.attribute(U"id");
	CHECK_FALSE(attr);
	CHECK_FALSE(attr.getOpt<String>());
	CHECK(attr.getOr<String>(U"default") == U"default");
	CHECK_THROWS_AS((void)attr.get<String>(), Error);
}

TEST_CASE("XML.elementsAndAttributes")
{
	const XMLElement root = XML::Parse(
		U"<Stage xmlns:m='urn:monster'>\n"
		U"  <m:敵 id='1' 名前='氷 🐉'><X>42</X></m:敵>"
		U"  <!-- gap --><Item/><?cue next?><m:敵 id='2'/>"
		U"</Stage>").root();
	REQUIRE(root);
	CHECK(root.name() == U"Stage");
	CHECK_FALSE(root.parent());
	CHECK_FALSE(root.child("敵"));
	CHECK(root.children("敵").isEmpty());
	CHECK_FALSE(root.child("X"));
	CHECK_FALSE(root["item"]);
	CHECK_THROWS_AS((void)root.at(U"missing"), Error);
	CHECK(root[U"m:敵"]["X"].get<int32>() == 42);
	CHECK(root.at("m:敵").at(U"X").parent().name() == U"m:敵");

	const XMLElement first = root.firstChild();
	CHECK(first.name() == U"m:敵");
	CHECK(first.nextSibling().name() == U"Item");
	CHECK_FALSE(first.nextSibling().nextSibling().nextSibling());
	CHECK(first.attribute("名前").value() == U"氷 🐉");
	CHECK(first.attribute(U"名前").get<String>() == U"氷 🐉");
	CHECK(first.attribute(U"名前").get<std::string>() == "氷 🐉");

	Array<String> names;
	for (const auto element : root.children())
	{
		names << element.name();
	}
	CHECK(names == Array<String>{ U"m:敵", U"Item", U"m:敵" });
	names.clear();
	for (const auto attr : first.attributes())
	{
		names << attr.name();
	}
	CHECK(names == Array<String>{ U"id", U"名前" });

	Array<int32> ids;
	for (const auto enemy : root.children(U"m:敵"))
	{
		ids << enemy.attribute("id").get<int32>();
	}
	CHECK(ids == Array<int32>{ 1, 2 });
}

TEST_CASE("XML.handlesAndRangesKeepDocumentAlive")
{
	static_assert(std::ranges::forward_range<XMLView<XMLElement>>);
	static_assert(std::ranges::forward_range<XMLView<XMLAttribute>>);
	static_assert(std::ranges::forward_range<XMLView<XMLNode>>);
	static_assert(std::ranges::borrowed_range<XMLView<XMLElement>>);

	XML xml = XML::Parse("<r><a id='12'/></r>");
	const XMLElement original = xml.root()["a"];
	xml = XML::Parse("<r><a id='42'/></r>");
	CHECK(xml.root()["a"].attribute("id").get<int32>() == 42);
	CHECK(original.attribute("id").get<int32>() == 12);

	const auto it = std::ranges::find_if(xml.root().children("a"), [](const XMLElement& e) { return e.attribute("id").isValid(); });
	REQUIRE(it != xml.root().children("a").end());
	xml = XML{};
	CHECK((*it).attribute("id").get<int32>() == 42);

	const XMLAttribute attr = XML::Parse("<r id='7'/>").root().attribute("id");
	CHECK(attr.get<int32>() == 7);

	const auto children = XML::Parse("<r><a>1</a><b/><a>2</a></r>").root().children(std::string{ "a" });
	Array<int32> values;
	for (const auto child : children)
	{
		values << child.get<int32>();
	}
	CHECK(values == Array<int32>{ 1, 2 });

	XMLNode text;
	for (const auto node : XML::Parse("<r>data</r>").root().nodes())
	{
		text = node;
	}
	CHECK(text.value() == U"data");
	CHECK(text.parent().name() == U"r");
}

TEST_CASE("XML.scalarConversions")
{
	const auto root = XML::Parse(
		"<r enabled='true' empty='' bad='20px' gain='0.25'>"
		"<n> -1<![CDATA[2]]><!-- gap -->3 </n><pos>(20, -10) </pos><bad>(20, -10)px</bad>"
		"<large>256</large><empty/><mixed>1<b/>2</mixed><speed> +1.25e1\n</speed></r>").root();
	REQUIRE(root);
	CHECK(root.attribute("enabled").get<bool>());
	CHECK(root.attribute("gain").get<double>() == 0.25);
	CHECK(root.attribute("empty").get<String>().isEmpty());
	CHECK_FALSE(root.attribute("missing").getOpt<String>());
	CHECK_FALSE(root.attribute("bad").getOpt<int32>());
	CHECK_FALSE(root.attribute("bad").getOpt<double>());
	CHECK(root["speed"].get<float>() == 12.5f);
	CHECK(root.attribute("bad").getOr<int32>(8) == 8);
	CHECK_THROWS_AS((void)root.attribute("bad").get<int32>(), Error);

	CHECK(root["n"].get<int32>() == -123);
	CHECK(root["n"].get<std::string>() == " -123 ");
	CHECK(root["pos"].get<Point>() == Point{ 20, -10 });
	CHECK_FALSE(root["bad"].getOpt<Point>());
	CHECK_FALSE(root["large"].getOpt<uint8>());
	CHECK(root["large"].get<size_t>() == 256u);
	CHECK_FALSE(root["n"].getOpt<size_t>());
	CHECK(root["n"].get<long>() == -123L);
	CHECK(root["empty"].get<String>().isEmpty());
	CHECK_FALSE(root["empty"].getOpt<int32>());
	CHECK_FALSE(root["missing"].getOpt<String>());
	CHECK_FALSE(root["mixed"].getOpt<String>());
	CHECK(root["mixed"].getOr<int32>(8) == 8);
	CHECK_THROWS_AS((void)root["mixed"].get<int32>(), Error);
}

TEST_CASE("XML.mixedContentRoundTrip")
{
	const XML xml = XML::Parse(
		U"<?xml version='1.0'?>\n<!--before--><?scene day?>"
		U"<p title='&quot;&apos;&amp;&lt;&gt;' lines='a&#9;b&#10;c&#13;d'>"
		U"  水&amp;&#x1F409;<b><i>氷</i>]]&gt;</b> \r\n<![CDATA[<x>&]]><![CDATA[]]><!--note--><?cue next?>&#13; "
		U"</p>\n<!--after-->");
	REQUIRE(xml);
	CHECK(xml.format().toUTF8() == xml.formatUTF8());
	for (const XML& document : { xml, XML::Parse(xml.formatUTF8()) })
	{
		REQUIRE(document);
		Array<XMLNode> nodes;
		for (const auto node : document.nodes())
		{
			nodes << node;
			CHECK_FALSE(node.parent());
		}
		REQUIRE(nodes.size() == 4u);
		CHECK(nodes[0].type() == XMLNodeType::Comment);
		CHECK(nodes[0].value() == U"before");
		CHECK(nodes[1].type() == XMLNodeType::ProcessingInstruction);
		CHECK(nodes[1].name() == U"scene");
		CHECK(nodes[1].value() == U"day");
		CHECK(nodes[2].type() == XMLNodeType::Element);
		CHECK(nodes[2].asElement().name() == U"p");
		CHECK(nodes[3].value() == U"after");

		const XMLElement p = document.root();
		CHECK(p.attribute("title").value() == U"\"'&<>");
		CHECK(p.attribute("lines").value() == U"a\tb\nc\rd");
		CHECK(p.text() == U"  水&🐉 \n<x>&\r ");
		CHECK(p.textContent() == U"  水&🐉氷]]> \n<x>&\r ");
		CHECK(p["b"].textContent() == U"氷]]>");
		nodes.clear();
		for (const auto node : p.nodes())
		{
			nodes << node;
			CHECK(node.parent().name() == U"p");
		}
		REQUIRE(nodes.size() == 8u);
		CHECK(nodes[0].type() == XMLNodeType::Text);
		CHECK_FALSE(nodes[0].asElement());
		CHECK(nodes[1].name() == U"b");
		CHECK(nodes[2].value() == U" \n");
		CHECK(nodes[3].type() == XMLNodeType::CData);
		CHECK(nodes[3].value() == U"<x>&");
		CHECK(nodes[4].type() == XMLNodeType::CData);
		CHECK(nodes[4].value().isEmpty());
		CHECK(nodes[5].type() == XMLNodeType::Comment);
		CHECK(nodes[6].type() == XMLNodeType::ProcessingInstruction);
		CHECK(nodes[7].value() == U"\r ");
	}
}

TEST_CASE("XML.parseErrors")
{
	using Code = XMLParseErrorCode;
	CheckError(XML::ParseResult(""), Code::NoRootElement);
	CheckError(XML::ParseResult("<!--only-->"), Code::NoRootElement);
	CheckError(XML::ParseResult("<a/><b/>"), Code::MultipleRootElements);
	CheckError(XML::ParseResult("<a id='1' id='2'/>"), Code::DuplicateAttribute);
	CheckError(XML::ParseResult("<a>&unknown;</a>"), Code::UndefinedEntity);
	CheckError(XML::ParseResult("<!DOCTYPE r><r/>"), Code::DoctypeNotAllowed);
	CheckError(XML::ParseResult("<!DOCTYPE r [<!ENTITY x 'value'>]><r>&x;</r>"), Code::DoctypeNotAllowed);
	CheckError(XML::ParseResult("<r a=1/>"), Code::InvalidSyntax);
	CHECK_FALSE(XML::Parse(std::string_view{ "<r/>\0<s/>", 9 }));
	CHECK_FALSE(XML::Parse("<r>&#0;</r>"));

	const auto result = XML::ParseResult(U"<root>\nあ</other>", {}, U"設定.xml");
	CheckError(result, Code::MismatchedTag);
	const auto& error = result.error().front();
	CHECK(error.path == U"設定.xml");
	CHECK(error.line == 2u);
	CHECK(error.character == 4u);
	CHECK(error.format().contains(U"設定.xml"));
}

TEST_CASE("XML.readLimits")
{
	using Code = XMLParseErrorCode;
	constexpr std::string_view source = "<?xml version='1.0'?>\n<!--c--><r a='1'>a&amp;b<![CDATA[x]]><?p?><n/></r>\n";
	XMLReadOptions options;
	options.maxInputBytes = source.size();
	options.maxDepth = 2;
	options.maxNodes = 6; // comment, root, text, CDATA, PI, child
	CHECK(XML::Parse(source, options));
	--options.maxInputBytes;
	CheckError(XML::ParseResult(source, options), Code::SizeLimitExceeded);
	CheckError(XML::LoadResult(Test::ChunkedReader{ source }, options), Code::SizeLimitExceeded);
	options.maxInputBytes = 0;
	options.maxDepth = 1;
	CheckError(XML::ParseResult(source, options), Code::DepthLimitExceeded);
	options.maxDepth = 0;
	options.maxNodes = 5;
	CheckError(XML::ParseResult(source, options), Code::NodeLimitExceeded);
	options.maxNodes = 0;
	CHECK(XML::Parse(source, options));
	options.maxInputBytes = std::string_view{ "<r>水</r>" }.size();
	CHECK(XML::Parse(U"<r>水</r>", options));
	--options.maxInputBytes;
	CheckError(XML::ParseResult(U"<r>水</r>", options), Code::SizeLimitExceeded);
}

TEST_CASE("XML.readers")
{
	Test::ChunkedReader reader{ "skip<r>42</r>" };
	reader.skip(4);
	CHECK(XML::Load(reader).root().get<int32>() == 42);
	CHECK(reader.getPos() == reader.size());
	CHECK(XML::Load(std::make_unique<Test::ChunkedReader>("<r/>")));
	CheckError(XML::LoadResult(std::unique_ptr<IReader>{}), XMLParseErrorCode::InvalidReader);
	CheckError(XML::LoadResult(MemoryViewReader{}), XMLParseErrorCode::InvalidReader);
	const Blob data{ "<r/> ", 5 };
	CheckError(XML::LoadResult(Test::ChunkedReader{ data, 4 }), XMLParseErrorCode::ReadFailed);

	// Split a UTF-8 character across the first 64 KiB boundary, then split CDATA.
	const std::string longText((64 * 1024 - 4), 'x');
	const std::string prefix = "<r>" + longText;
	const std::string source = prefix + "🎮&amp;<![CDATA[" + longText + "]]></r>";
	XMLReadOptions options;
	options.maxNodes = 3;
	const auto xml = XML::LoadResult(Test::ChunkedReader{ source }, options);
	REQUIRE(xml);
	CHECK(xml->root().text().toUTF8() == (longText + "🎮&" + longText));

	const std::string malformed = prefix + "\xE3!</r>";
	CheckError(XML::ParseResult(malformed), XMLParseErrorCode::InvalidEncoding);
	CheckError(XML::LoadResult(Test::ChunkedReader{ malformed }), XMLParseErrorCode::InvalidEncoding);
}

TEST_CASE("XML.encodings")
{
	using Code = XMLParseErrorCode;
	CHECK(XML::Load(Test::ChunkedReader{ "\xEF\xBB\xBF<r>🎮</r>" }).root().text() == U"🎮");
	const std::u16string native = u"\uFEFF<?xml version='1.0' encoding='UTF-16'?><r>🎮</r>";
	std::u16string swapped = native;
	for (char16& unit : swapped)
	{
		unit = static_cast<char16>(std::byteswap(static_cast<uint16>(unit)));
	}

	for (const auto& units : { native, swapped })
	{
		const std::string_view bytes{ reinterpret_cast<const char*>(units.data()), (units.size() * sizeof(char16)) };
		const XML xml = XML::Load(Test::ChunkedReader{ bytes });
		REQUIRE(xml);
		CHECK(xml.root().text() == U"🎮");
		CHECK(XML::Parse(xml.formatUTF8()).root().text() == U"🎮");
		CheckError(XML::LoadResult(Test::ChunkedReader{ bytes.substr(2) }), Code::InvalidEncoding);
		CHECK_FALSE(XML::Load(Test::ChunkedReader{ bytes.substr(0, bytes.size() - 1) }));
	}
	CheckError(XML::ParseResult("<r>\xFF</r>"), Code::InvalidEncoding);
	CheckError(XML::ParseResult("<?xml version='1.0' encoding='ISO-8859-1'?><r/>"), Code::InvalidEncoding);
	for (const char32 invalid : { char32{ 0xD800 }, char32{ 0x110000 } })
	{
		const char32 units[] = { U'<', U'r', U'>', invalid, U'<', U'/', U'r', U'>' };
		CheckError(XML::ParseResult(StringView{ units, std::size(units) }), Code::InvalidEncoding);
	}
}

TEST_CASE("XML.saveAndLoad")
{
	const FilePath path = Test::OutputPath(U"xml/設定.xml");
	const XML xml = XML::Parse(U"<Window title='氷 &amp; 炎'><width>1280</width></Window>");
	REQUIRE(xml.save(path));
	const std::string bytes = xml.formatUTF8();
	CHECK_FALSE(bytes.starts_with("\xEF\xBB\xBF"));
	CHECK(Blob{ path } == Blob{ bytes.data(), bytes.size() });
	CHECK(XML::Load(path).root()["width"].get<int32>() == 1280);
	CHECK_FALSE(xml.save(Test::OutputPath(U"xml/")));
	CHECK_FALSE(XML{}.save(path));
	const auto loaded = XML::LoadResult(path);
	REQUIRE(loaded);
	CHECK(loaded->root().attribute("title").value() == U"氷 & 炎");

	const FilePath missing = Test::OutputPath(U"xml/missing.xml");
	const auto result = XML::LoadResult(missing);
	CheckError(result, XMLParseErrorCode::InvalidReader);
	const auto& error = result.error().front();
	CHECK(error.path == missing);
	CHECK(error.line == 0u);
	CHECK(error.character == 0u);
}
