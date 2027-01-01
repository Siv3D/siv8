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
	concept CanFindInstance = requires(const JSONValidationError& error, Input&& input)
	{
		{ error.findInstance(std::forward<Input>(input)) } -> std::same_as<Optional<JSON>>;
	};

	static_assert(not std::is_default_constructible_v<JSONSchema>);
	static_assert(CanFindInstance<JSON&> && CanFindInstance<const JSON&>);
	static_assert(not CanFindInstance<JSON> && not CanFindInstance<const JSON>);

	JSONSchema CompileSchema(const JSON& source)
	{
		const auto result = JSONSchema::Compile(source);
		if (not result)
		{
			FAIL(result.error().message().toUTF8());
		}
		return *result;
	}
}

TEST_CASE("JSONSchema.Load")
{
	const FilePath path = Test::OutputPath(U"json-schema/ステージ.schema.json");
	const FilePath malformed = U"../../Test/data/json/invalid-truncated.json";
	for (const auto& file : { Test::OutputPath(U"json-schema/missing.json"), malformed })
	{
		const auto failed = JSONSchema::Load(file);
		REQUIRE_FALSE(failed);
		CHECK(failed.error().code == JSONSchemaErrorCode::LoadFailed);
		CHECK(failed.error().path == file);
		CHECK_FALSE(failed.error().description.isEmpty());
	}

	REQUIRE(R"({"type":"typo"})"_json.save(path));
	const auto invalid = JSONSchema::Load(path);
	REQUIRE_FALSE(invalid);
	CHECK(invalid.error().code == JSONSchemaErrorCode::InvalidSchema);
	CHECK(invalid.error().path == path);
	REQUIRE(invalid.error().schemaLocation);
	CHECK(*invalid.error().schemaLocation == U"/type");
	CHECK(Format(invalid.error()) == invalid.error().message());

	REQUIRE(R"({"type":"object"})"_json.save(path));
	const auto loaded = JSONSchema::Load(path);
	REQUIRE(loaded);
	CHECK(loaded->validate(JSON::EmptyObject()));
	CHECK_FALSE(loaded->validate(JSON::EmptyArray()));
}

TEST_CASE("JSONSchema.Compile.errors")
{
	for (const JSON& invalid : { JSON::Invalid(), JSON(nullptr), R"({"multipleOf":0})"_json, R"({"$schema":42})"_json,
		R"({"properties":{"hp":{"minimum":"0"}}})"_json,
		R"({"$schema":"https://json-schema.org/draft/2020-12/schema","prefixItems":true})"_json })
	{
		const auto failed = JSONSchema::Compile(invalid);
		REQUIRE_FALSE(failed);
		CHECK(failed.error().code == JSONSchemaErrorCode::InvalidSchema);
		CHECK_FALSE(failed.error().description.isEmpty());
		CHECK(failed.error().path.isEmpty());
	}

	const auto unknown = JSONSchema::Compile(R"({"$schema":"https://example.org/unknown"})"_json);
	REQUIRE_FALSE(unknown);
	CHECK(unknown.error().code == JSONSchemaErrorCode::UnsupportedVersion);

	const auto pattern = JSONSchema::Compile(R"({"pattern":"["})"_json);
	REQUIRE_FALSE(pattern);
	CHECK(pattern.error().code == JSONSchemaErrorCode::CompilationFailed);

	for (const JSON& ref : { R"({"$ref":"#/definitions/missing"})"_json,
		R"({"$ref":"https://example.invalid/external.json"})"_json })
	{
		const auto failed = JSONSchema::Compile(ref);
		REQUIRE_FALSE(failed);
		CHECK(failed.error().code == JSONSchemaErrorCode::UnresolvedReference);
		CHECK_FALSE(failed.error().message().isEmpty());
	}
}

TEST_CASE("JSONSchema.dialectsAndReuse")
{
	JSON source = R"({"type":"array","items":[{"type":"integer"}],"additionalItems":false})"_json;
	const JSONSchema draft7 = CompileSchema(source);
	source["items"][0]["type"] = "string";
	const JSONSchema copy = draft7;
	CHECK(copy.validate("[1.0]"_json));
	CHECK_FALSE(copy.validate("[1.5]"_json));
	CHECK_FALSE(draft7.validate("[1,2]"_json));
	CHECK(CompileSchema(source).validate(R"(["hp"])"_json));

	const auto modern = CompileSchema(R"({
		"$schema":"https://json-schema.org/draft/2020-12/schema",
		"$defs":{"hp":{"type":"integer","minimum":1}},
		"prefixItems":[{"$ref":"#/$defs/hp"}],"items":false
	})"_json);
	CHECK(modern.validate("[1]"_json));
	CHECK_FALSE(modern.validate("[0]"_json));
	CHECK_FALSE(modern.validate("[1,2]"_json));

	const auto annotations = CompileSchema(R"({
		"properties":{"mail":{"format":"email"},"hp":{"default":10}}
	})"_json);
	const JSON data = R"({"mail":"invalid","$schema":"unknown"})"_json;
	const JSON before = data.clone();
	CHECK(annotations.validate(data));
	CHECK(annotations.validateAll(data).isValid());
	CHECK(data == before);

	for (const auto& content : { R"({"contentEncoding":"custom","contentMediaType":"application/json"})"_json,
		R"({"$schema":"https://json-schema.org/draft/2020-12/schema","contentEncoding":"custom","contentMediaType":"application/json"})"_json })
	{
		CHECK(CompileSchema(content).validate("example"));
	}
}

TEST_CASE("JSONSchema.booleanSchemasAndInvalidInput")
{
	const auto accept = CompileSchema(true);
	const auto reject = CompileSchema(false);
	const JSON null = nullptr;
	CHECK(accept.validate(null));
	const auto rejected = reject.validate(null);
	REQUIRE_FALSE(rejected);
	const auto& error = rejected.error();
	CHECK(error.code == JSONValidationErrorCode::ConstraintViolation);
	CHECK(error.instanceLocation.isEmpty());
	CHECK(error.message().contains(U"(root)"));
	const auto found = error.findInstance(null);
	REQUIRE(found);
	CHECK(found->isNull());
	CHECK(&found->base() == &null.base());

	for (const auto& value : { JSON::Invalid(), JSON::EmptyBinary(), JSON(std::string("\xFF", 1)),
		JSON(std::numeric_limits<double>::infinity()), JSON(std::numeric_limits<double>::quiet_NaN()) })
	{
		const auto invalid = accept.validate(value);
		REQUIRE_FALSE(invalid);
		CHECK(invalid.error().code == JSONValidationErrorCode::InvalidInput);
		CHECK(invalid.error().instanceLocation.isEmpty());
		CHECK_FALSE(invalid.error().evaluationPath);
		CHECK_FALSE(invalid.error().schemaLocation);

		JSON nested = UR"({"敵/~":[0,null]})"_json;
		nested[U"敵/~"][1] = value;
		const auto report = accept.validateAll(nested);
		CHECK_FALSE(report.isValid());
		REQUIRE(report.errors.size() == 1);
		CHECK(report.errors[0].code == JSONValidationErrorCode::InvalidInput);
		CHECK(report.errors[0].instanceLocation == U"/敵~1~0/1");
	}
}

TEST_CASE("JSONSchema.validationLocations")
{
	const auto schema = CompileSchema(R"({
		"$schema":"http://json-schema.org/draft-07/schema#",
		"$id":"https://example.org/stage",
		"definitions":{"enemy":{"required":["~hp"],"properties":{"~hp":{"minimum":1}}}},
		"properties":{"a/b":{"items":{"$ref":"#/definitions/enemy"}}}
	})"_json);
	JSON data = R"({"a/b":[{"~hp":1},{"~hp":0}]})"_json;
	const auto result = schema.validate(data);
	REQUIRE_FALSE(result);
	const auto& error = result.error();
	CHECK(error.instanceLocation == U"/a~1b/1/~0hp");
	CHECK(error.keyword == U"minimum");
	REQUIRE(error.evaluationPath);
	CHECK(error.evaluationPath->contains(U"/$ref/"));
	REQUIRE(error.schemaLocation);
	CHECK(*error.schemaLocation == U"https://example.org/stage#/definitions/enemy/properties/~0hp/minimum");
	const JSONPointer location{ error.instanceLocation };
	CHECK(location == (JSONPointer{} / U"a/b" / 1 / U"~hp"));
	CHECK(data.at(location.parent()).isObject());
	CHECK_FALSE(error.description.isEmpty());
	CHECK(Format(error) == error.message());
	CHECK(error.message().contains(U"/a~1b/1/~0hp [minimum]"));

	{
		auto found = error.findInstance(data);
		REQUIRE(found);
		CHECK(&found->base() == &data.at(location).base());
		*found = 2;
		CHECK(data["a/b"][1]["~hp"] == 0);
	}
	data.at(location.parent()) = JSON::EmptyObject();
	CHECK_FALSE(error.findInstance(data));
	CHECK_FALSE(data.contains(location));
	const auto missing = schema.validate(data);
	REQUIRE_FALSE(missing);
	CHECK(missing.error().keyword == U"required");
	CHECK(missing.error().instanceLocation == U"/a~1b/1");
	data.at(location.parent())[location.back()] = 1;
	CHECK(schema.validate(data));
	CHECK(data.at(location) == 1);
}

TEST_CASE("JSONSchema.invalidInstanceLocation")
{
	const JSON data = R"({"a":[0]})"_json;
	JSONValidationError error;
	for (const auto path : { U"#/a", U"/a/~2", U"/a/01", U"/a/-", U"/a/18446744073709551616" })
	{
		error.instanceLocation = path;
		CHECK_FALSE(error.findInstance(data));
	}
}

TEST_CASE("JSONSchema.reportLimitsAndReuse")
{
	const auto schema = CompileSchema(R"({"properties":{"a":false,"b":false}})"_json);
	const JSON input = R"({"a":1,"b":2})"_json;
	const auto first = schema.validate(input);
	REQUIRE_FALSE(first);
	const auto all = schema.validateAll(input);
	CHECK_FALSE(all.isValid());
	REQUIRE(all.errors.size() == 2);
	CHECK_FALSE(all.truncated);
	CHECK(first.error().instanceLocation == all.errors[0].instanceLocation);
	CHECK(all.errors[0].instanceLocation != all.errors[1].instanceLocation);

	JSONValidationReport report;
	schema.validateAll(input, report, { .maxErrors = 1 });
	REQUIRE(report.errors.size() == 1);
	CHECK(report.errors[0].message() == first.error().message());
	CHECK(report.truncated);
	schema.validateAll(input, report, { .maxErrors = 2 });
	CHECK(report.errors.size() == 2);
	CHECK_FALSE(report.truncated);
	const auto capacity = report.errors.capacity();
	schema.validateAll(JSON::EmptyObject(), report);
	CHECK(report.isValid());
	CHECK(report.errors.isEmpty());
	CHECK(report.errors.capacity() == capacity);
	CHECK_FALSE(report.truncated);
}

TEST_CASE("JSONSchema.recursiveReference")
{
	const auto schema = CompileSchema(R"({"required":["child"],"properties":{"child":{"$ref":"#"}}})"_json);
	CHECK(schema.validate(R"({"child":{"child":null}})"_json));
	const auto result = schema.validate(R"({"child":{"child":{}}})"_json);
	REQUIRE_FALSE(result);
	CHECK(result.error().keyword == U"required");
	CHECK(result.error().instanceLocation == U"/child/child");

	// A cycle at the same instance must not be treated as an ordinary failed alternative.
	for (const auto& source : { R"({"$ref":"#"})"_json,
		R"({"definitions":{"loop":{"not":{"$ref":"#/definitions/loop"}}},"$ref":"#/definitions/loop"})"_json,
		R"({"$schema":"https://json-schema.org/draft/2020-12/schema","$dynamicAnchor":"loop","$dynamicRef":"#loop"})"_json })
	{
		const auto loop = CompileSchema(source);
		const auto failed = loop.validate(1);
		REQUIRE_FALSE(failed);
		CHECK(failed.error().code == JSONValidationErrorCode::ValidationFailed);
		const auto report = loop.validateAll(1);
		REQUIRE(report.errors.size() == 1);
		CHECK(report.errors[0].code == JSONValidationErrorCode::ValidationFailed);
	}
}

TEST_CASE("JSONSchema.partialReport")
{
	const auto schema = CompileSchema(R"({
		"definitions":{"loop":{"$ref":"#/definitions/loop"}},
		"properties":{"a":false,"b":{"$ref":"#/definitions/loop"}}
	})"_json);
	const JSON input = R"({"a":1,"b":1})"_json;
	const auto all = schema.validateAll(input);
	REQUIRE(all.errors.size() == 2);
	CHECK(all.errors.front().instanceLocation == U"/a");
	CHECK(all.errors.back().code == JSONValidationErrorCode::ValidationFailed);
	CHECK_FALSE(all.truncated);
	const auto limited = schema.validateAll(input, { .maxErrors = 1 });
	REQUIRE(limited.errors.size() == 1);
	CHECK(limited.errors.front().code == JSONValidationErrorCode::ValidationFailed);
	CHECK(limited.truncated);
}

TEST_CASE("JSONSchema.compoundDiagnostics")
{
	const auto schema = CompileSchema(R"({"anyOf":[{"type":"string"},{"minimum":1}]})"_json);
	const auto first = schema.validate(0);
	REQUIRE_FALSE(first);
	CHECK(first.error().keyword == U"anyOf");
	REQUIRE(first.error().details.size() == 2);
	CHECK(first.error().details[0].keyword == U"type");
	CHECK(first.error().details[1].keyword == U"minimum");

	// Both the document and the compiled schema have gone away before inspecting the report.
	const auto report = CompileSchema(R"({"items":{"oneOf":[{"type":"string"},{"type":"boolean"}]}})"_json)
		.validateAll("[0,1]"_json, { .maxErrors = 1 });
	REQUIRE(report.errors.size() == 1);
	CHECK(report.truncated);
	const auto& parent = report.errors[0];
	CHECK(parent.keyword == U"oneOf");
	REQUIRE(parent.details.size() == 2);
	for (const auto& child : parent.details)
	{
		CHECK(child.instanceLocation == parent.instanceLocation);
		CHECK(child.keyword == U"type");
		CHECK_FALSE(child.description.isEmpty());
		REQUIRE(child.schemaLocation);
		CHECK_FALSE(child.schemaLocation->contains(U"jsoncons.com"));
	}

	const auto ambiguous = CompileSchema(R"({"oneOf":[false,true,true]})"_json).validate(true);
	REQUIRE_FALSE(ambiguous);
	CHECK(ambiguous.error().description.contains(U"1,2"));
}

TEST_CASE("JSONSchema.propertyNames")
{
	const auto schema = CompileSchema(R"({"properties":{"a\u0000b":{"type":"string"}},"additionalProperties":false})"_json);
	CHECK(schema.validate(R"({"a\u0000b":"ok"})"_json));
	const JSON input = R"({"a\u0000b":1})"_json;
	const auto mismatch = schema.validate(input);
	REQUIRE_FALSE(mismatch);
	CHECK(mismatch.error().keyword == U"type");
	CHECK(mismatch.error().instanceLocation == String{ U"/a\0b", 4 });
	REQUIRE(mismatch.error().schemaLocation);
	CHECK(mismatch.error().schemaLocation->ends_with(U"/properties/a%00b/type"));
	const auto found = mismatch.error().findInstance(input);
	REQUIRE(found);
	CHECK(*found == 1);
	CHECK(CompileSchema(R"({"properties":{"a":false}})"_json).validate(input));
	CHECK_FALSE(CompileSchema(R"({"properties":{"a":true},"additionalProperties":false})"_json).validate(input));

	const auto extra = CompileSchema(R"({"properties":{"stats":{"additionalProperties":{"type":"integer"}}}})"_json)
		.validate(UR"({"stats":{"敵/~":false}})"_json);
	REQUIRE_FALSE(extra);
	CHECK(extra.error().instanceLocation == U"/stats/敵~1~0");
	REQUIRE(extra.error().details.size() == 1);
	CHECK(extra.error().details[0].instanceLocation == extra.error().instanceLocation);
	CHECK(extra.error().details[0].keyword == U"type");
}

TEST_CASE("JSONSchema.multipleOf")
{
	for (const auto& source : { R"({"multipleOf":2})"_json, R"({"multipleOf":2.0})"_json })
	{
		const auto even = CompileSchema(source);
		CHECK(even.validate(std::numeric_limits<int64>::min()));
		CHECK(even.validate(9'007'199'254'740'994LL));
		CHECK_FALSE(even.validate(9'007'199'254'740'993LL));
		CHECK_FALSE(even.validate(-9'007'199'254'740'993LL));
		CHECK_FALSE(even.validate(std::numeric_limits<uint64>::max()));
	}
	const auto thirds = CompileSchema(R"({"multipleOf":3})"_json);
	CHECK(thirds.validate(std::numeric_limits<uint64>::max()));
	CHECK_FALSE(thirds.validate(std::numeric_limits<int64>::min()));
	const auto large = CompileSchema(R"({"multipleOf":9007199254740993})"_json);
	CHECK(large.validate(-9'007'199'254'740'993LL));
	CHECK_FALSE(large.validate(9'007'199'254'740'992LL));
	const auto fraction = CompileSchema(R"({"multipleOf":0.25})"_json);
	CHECK(fraction.validate(0.75));
	CHECK_FALSE(fraction.validate(0.8));
}

TEST_CASE("JSONSchema.valueSemantics")
{
	const auto schema = CompileSchema(R"({"const":{"a":[],"b":{}}})"_json);
	CHECK(schema.validate(R"({"b":{},"a":[]})"_json));
	CHECK_FALSE(schema.validate(R"({"a":{},"b":[]})"_json));
	const auto unique = CompileSchema(R"({"uniqueItems":true})"_json);
	CHECK_FALSE(unique.validate(R"([{"a":0,"b":1},{"b":1,"a":0}])"_json));
	CHECK(unique.validate("[-1,18446744073709551615]"_json));

	const auto length = CompileSchema(R"({"minLength":3,"maxLength":3})"_json);
	CHECK(length.validate(UR"("a\u0000😀")"_json));
	CHECK_FALSE(length.validate(UR"("敵😀")"_json));
	const auto suffix = CompileSchema(R"({"pattern":"b$"})"_json);
	CHECK(suffix.validate(R"("a\u0000b")"_json));
	CHECK_FALSE(suffix.validate(R"("b\u0000a")"_json));
}

TEST_CASE("JSONSchema.wideObject")
{
	JSON data = JSON::EmptyObject();
	for (int32 i = 199; i >= 100; --i)
	{
		data[std::to_string(i)] = i;
	}

	const JSON original = data.clone();
	const auto schema = CompileSchema(R"({"additionalProperties":{"minimum":100}})"_json);
	CHECK(schema.validate(data));
	CHECK(data == original);
	data["123"] = 0;
	const auto result = schema.validate(data);
	REQUIRE_FALSE(result);
	CHECK(result.error().instanceLocation == U"/123");
	const auto found = result.error().findInstance(data);
	REQUIRE(found);
	CHECK(*found == 0);
}

TEST_CASE("JSONSchema.benchmark", "[.benchmark]")
{
	using Clock = std::chrono::steady_clock;
	const auto measure = [](const char* name, auto operation)
	{
		const auto expected = operation();
		std::array<double, 31> times;
		for (double& us : times)
		{
			const auto start = Clock::now();
			const auto result = operation();
			us = std::chrono::duration<double, std::micro>(Clock::now() - start).count();
			REQUIRE(result == expected);
		}
		std::ranges::sort(times);
		std::cout << name << " median_us=" << times[times.size() / 2] << '\n';
	};

	const auto rules = R"({
		"type":"array","items":{"type":"object","required":["id","hp","name","enabled"],
		"properties":{"id":{"type":"integer"},"hp":{"type":"integer","minimum":1},
			"name":{"type":"string"},"enabled":{"type":"boolean"}}}
	})"_json;
	const auto schema = CompileSchema(rules);
	measure("Compile", [&] { return JSONSchema::Compile(rules).has_value(); });
	JSON data = JSON::EmptyArray();
	for (int32 i = 0; i < 1'000; ++i)
	{
		data.push_back(JSON{ { "id", i }, { "hp", 20 }, { "name", "slime" }, { "enabled", true } });
	}

	REQUIRE(schema.validate(data));
	measure("Valid", [&] { return schema.validate(data).has_value(); });
	data[0]["hp"] = 0;
	measure("First invalid", [&] { return schema.validate(data).has_value(); });
	data[0]["hp"] = 20;
	data[999]["hp"] = 0;
	measure("Last invalid", [&] { return schema.validate(data).has_value(); });
	for (auto item : data.arrayView())
	{
		item["hp"] = 0;
	}
	REQUIRE(schema.validateAll(data).errors.size() == data.size());
	measure("All invalid, limit 16", [&] { return schema.validateAll(data, { .maxErrors = 16 }).errors.size(); });
	measure("All invalid", [&] { return schema.validateAll(data).errors.size(); });
	JSONValidationReport report;
	measure("All invalid, reused", [&] { schema.validateAll(data, report); return report.errors.size(); });

	JSON wide = JSON::EmptyObject();
	for (int32 i = 4'096; i > 0; --i)
	{
		wide[std::to_string(10'000 + i)] = i;
	}
	const auto any = CompileSchema(true);
	measure("Descending keys", [&] { return any.validate(wide).has_value(); });
}
