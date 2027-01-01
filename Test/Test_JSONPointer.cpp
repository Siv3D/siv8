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
# include <algorithm>
# include <array>
# include <chrono>
# include <iostream>
# include <limits>

namespace
{
	template <class Input>
	concept CanFindPointer = requires(Input&& data, const JSONPointer& pointer)
	{
		{ std::forward<Input>(data).find(pointer) } -> std::same_as<Optional<JSON>>;
	};

	template <class Input>
	concept CanAccessPointer = requires(Input&& data, const JSONPointer& pointer)
	{
		std::forward<Input>(data).at(pointer);
	};

	static_assert(not std::is_convertible_v<StringView, JSONPointer>);
	static_assert(CanFindPointer<JSON&> && CanFindPointer<const JSON&>);
	static_assert(not CanFindPointer<JSON> && not CanFindPointer<const JSON>);
	static_assert(not CanAccessPointer<JSON> && not CanAccessPointer<const JSON>);
	static_assert(std::same_as<decltype(std::declval<JSON&>().at(JSONPointer{})), JSON>);
	static_assert(std::same_as<decltype(std::declval<const JSON&>().at(JSONPointer{})), const JSON>);
}

TEST_CASE("JSONPointer.rootAndEmptyTokens")
{
	const JSONPointer root;
	CHECK(root.isRoot());
	CHECK(root.size() == 0);
	CHECK(root.format().isEmpty());
	CHECK(root == U""_jsonPointer);
	CHECK_THROWS_AS(root.parent(), Error);
	CHECK_THROWS_AS(root.back(), Error);

	const auto empty = U"/"_jsonPointer;
	CHECK_FALSE(empty.isRoot());
	CHECK(empty.size() == 1);
	CHECK(empty.parent() == root);
	CHECK(empty.back().isEmpty());
	CHECK(empty == (root / U""));

	const JSON data = R"({"":{"a":{"":null}}})"_json;
	CHECK(&data.at(root).base() == &data.base());
	CHECK(data.at(empty).isObject());
	const auto nested = U"//a/"_jsonPointer;
	CHECK(nested.size() == 3);
	CHECK(nested.format() == U"//a/");
	CHECK(data.contains(nested));
	const auto found = data.find(nested);
	REQUIRE(found);
	CHECK(found->isNull());
	CHECK(data.at(nested).isNull());
}

TEST_CASE("JSONPointer.parseErrors")
{
	using Code = JSONPointerErrorCode;
	const char32 surrogate[] = { U'/', static_cast<char32>(0xD800), U'\0' };
	const struct
	{
		StringView path;
		Code code;
		size_t position;
	} invalid[] = {
		{ U"name", Code::ExpectedSlash, 0 }, { U"#/a", Code::ExpectedSlash, 0 },
		{ U"/~", Code::InvalidEscape, 1 }, { U"/~/", Code::InvalidEscape, 1 },
		{ U"/a/~2", Code::InvalidEscape, 3 }, { U"/~0~", Code::InvalidEscape, 3 },
		{ U"/😀/敵~x", Code::InvalidEscape, 4 }, { U"/a\0b/~"_sv, Code::InvalidEscape, 5 },
		{ surrogate, Code::InvalidUnicode, 1 },
	};
	for (const auto& [path, code, position] : invalid)
	{
		const auto result = JSONPointer::Parse(path);
		REQUIRE_FALSE(result);
		CHECK(result.error().code == code);
		CHECK(result.error().position == position);
		CHECK_FALSE(result.error().message().isEmpty());
		CHECK(Format(result.error()) == result.error().message());
		CHECK_THROWS_AS(JSONPointer{ path }, Error);
	}
	CHECK_THROWS_AS(U"/~3"_jsonPointer, Error);
	auto path = U"/a"_jsonPointer;
	CHECK_THROWS_AS(path /= surrogate, Error);
	CHECK(path == U"/a"_jsonPointer);
}

TEST_CASE("JSONPointer.rfc6901")
{
	const JSON data = R"({
		"foo":["bar","baz"],"":0,"a/b":1,"c%d":2,"e^f":3,"g|h":4,
		"i\\j":5,"k\"l":6," ":7,"m~n":8,"~1":9,"%2F":10
	})"_json;
	CHECK(data.at(U"/foo/0"_jsonPointer) == "bar");
	const StringView paths[] = {
		U"/", U"/a~1b", U"/c%d", U"/e^f", U"/g|h", U"/i\\j", U"/k\"l", U"/ ", U"/m~0n", U"/~01", U"/%2F",
	};
	for (size_t i = 0; i < std::size(paths); ++i)
	{
		const auto parsed = JSONPointer::Parse(paths[i]);
		REQUIRE(parsed);
		CHECK(parsed->format() == paths[i]);
		CHECK(Format(*parsed) == paths[i]);
		CHECK(data.contains(*parsed));
		const auto found = data.find(*parsed);
		REQUIRE(found);
		CHECK(found->get<size_t>() == i);
		CHECK(data.at(*parsed) == data[parsed->back()]);
	}
}

TEST_CASE("JSONPointer.compose")
{
	String source = U"/enemies";
	const JSONPointer base{ source };
	source.clear();
	const auto hp = (base / 0 / U"hp/最大~");
	CHECK(base == U"/enemies"_jsonPointer);
	CHECK(hp == U"/enemies/0/hp~1最大~0"_jsonPointer);
	CHECK(hp.back() == U"hp/最大~");
	CHECK(hp.parent().back() == U"0");
	CHECK((hp / JSONPointer{}) == hp);
	CHECK((base / U"/hp"_jsonPointer) != (base / U"/hp"));

	auto path = base;
	path /= 0;
	path /= U"hp/最大~";
	CHECK(path == hp);
	path /= path;
	CHECK(path == (hp / hp));
	CHECK(path.size() == 6);
	const auto maxIndex = std::numeric_limits<size_t>::max();
	CHECK((base / maxIndex).back() == ToString(maxIndex));
}

TEST_CASE("JSONPointer.unicodeAndEmbeddedNull")
{
	const JSON data = UR"({"鍵":0,"鍵\u0000😀~/":1,"\u00e9":2,"e\u0301":3})"_json;
	const auto path = U"/鍵\0😀~0~1"_jsonPointer;
	CHECK(path == (JSONPointer{} / U"鍵\0😀~/"_sv));
	CHECK(path.back() == U"鍵\0😀~/"_sv);
	CHECK(path.format() == U"/鍵\0😀~0~1"_sv);
	CHECK(data.at(path) == 1);
	CHECK(data.at(U"/\u00e9"_jsonPointer) == 2);
	CHECK(data.at(U"/e\u0301"_jsonPointer) == 3);
}

TEST_CASE("JSONPointer.objectKeysAndArrayIndices")
{
	JSON data = R"({"array":[0,1],"object":{},"empty":null})"_json;
	const auto array = U"/array"_jsonPointer;
	const auto object = U"/object"_jsonPointer;
	const StringView keys[] = {
		U"", U"2", U"01", U"00", U"-", U"-1", U"+1", U"1.0", U"1 ", U" 1", U"１", U"1\0"_sv,
		U"18446744073709551615", U"18446744073709551616", U"99999999999999999999999999999",
	};
	for (const auto key : keys)
	{
		data["object"][key] = true;
	}

	const JSON before = data.clone();
	const auto checkMissing = [&](const JSONPointer& pointer)
	{
		INFO(pointer.format().toUTF8());
		CHECK_FALSE(data.contains(pointer));
		CHECK_FALSE(data.find(pointer));
		CHECK_FALSE(before.find(pointer));
		CHECK_THROWS_AS(data.at(pointer), Error);
		CHECK_THROWS_AS(before.at(pointer), Error);
	};
	CHECK(data.at(array / 0) == 0);
	CHECK(data.at(array / 1) == 1);
	for (const auto key : keys)
	{
		CHECK(data.contains(object / key));
		CHECK(data.at(object / key).get<bool>());
		checkMissing(array / key);
	}
	checkMissing(U"/array/0/missing"_jsonPointer);
	checkMissing(U"/empty/0"_jsonPointer);
	checkMissing(U"/missing/child"_jsonPointer);
	CHECK(data == before);
}

TEST_CASE("JSONPointer.borrowedValues")
{
	JSON data = R"({"a":[{"hp":2}],"/a/0/hp":99})"_json;
	const JSON& view = data;
	const auto hp = U"/a/0/hp"_jsonPointer;
	const JSON snapshot = data.at(hp).clone();
	auto found = data.find(hp);
	REQUIRE(found);
	CHECK(&found->base() == &view["a"][0]["hp"].base());
	*found = 3;
	CHECK(view.at(hp) == 3);
	data.at(hp) = 4;
	CHECK(*found == 4);
	CHECK(snapshot == 2);
	CHECK(view[U"/a/0/hp"] == 99);

	auto readOnly = view.find(hp);
	REQUIRE(readOnly);
	CHECK(&readOnly->base() == &found->base());
	*readOnly = 5;
	CHECK(*readOnly == 5);
	auto detached = view.at(hp.parent());
	const auto* original = &detached.base();
	CHECK_FALSE(detached.find(U"/missing"_jsonPointer));
	CHECK(&detached.base() == original);
	CHECK_THROWS_AS(detached.at(U"/missing"_jsonPointer), Error);
	CHECK(&detached.base() == original);
	detached.at(U"/hp"_jsonPointer) = 6;
	CHECK(detached["hp"] == 6);
	CHECK(view.at(hp) == 4);
}

TEST_CASE("JSONPointer.rootValue")
{
	const JSONPointer root;
	for (const auto& value : { JSON(nullptr), JSON(42), JSON::EmptyBinary(), JSON::Invalid() })
	{
		CHECK(value.contains(root));
		const auto found = value.find(root);
		REQUIRE(found);
		CHECK(&found->base() == &value.base());
		CHECK(&value.at(root).base() == &value.base());
		CHECK_FALSE(value.find(U"/"_jsonPointer));
	}
	JSON data = nullptr;
	data.at(root) = 7;
	CHECK(data == 7);
}

TEST_CASE("JSONPointer.benchmark", "[.benchmark]")
{
	using Clock = std::chrono::steady_clock;
	const auto measure = [](const char* name, auto operation)
	{
		constexpr size_t Batch = 5'000;
		const size_t expected = operation();
		std::array<double, 31> times;
		for (double& ns : times)
		{
			size_t sum = 0;
			const auto start = Clock::now();
			for (size_t i = 0; i < Batch; ++i)
			{
				sum += operation();
			}
			ns = (std::chrono::duration<double, std::nano>(Clock::now() - start).count() / Batch);
			REQUIRE(sum == (expected * Batch));
		}
		std::ranges::sort(times);
		std::cout << name << " median_ns=" << times[times.size() / 2] << '\n';
	};

	const JSON data = R"({"enemies":[{},{},{},{"id":3,"name":"slime","hp":10}]})"_json;
	const auto hp = U"/enemies/3/hp"_jsonPointer;
	const auto missing = hp.parent() / U"missing";
	JSONValidationError error;
	error.instanceLocation = hp.format();
	REQUIRE(data.contains(hp));
	REQUIRE_FALSE(data.contains(missing));
	measure("Parse", [&] { return JSONPointer::Parse(error.instanceLocation)->size(); });
	measure("Subscripts", [&] { return data[U"enemies"][3][U"hp"].get<size_t>(); });
	measure("at", [&] { return data.at(hp).get<size_t>(); });
	measure("find hit", [&] { return data.find(hp)->get<size_t>(); });
	measure("find miss", [&] { return data.find(missing).has_value(); });
	measure("contains hit", [&] { return data.contains(hp); });
	measure("contains miss", [&] { return data.contains(missing); });
	measure("findInstance hit", [&] { return error.findInstance(data)->get<size_t>(); });
	error.instanceLocation = missing.format();
	measure("findInstance miss", [&] { return error.findInstance(data).has_value(); });
}
