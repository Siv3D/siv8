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

# include <Siv3D/JSONSchema.hpp>
# include <Siv3D/Unicode.hpp>
# include <jsoncons/json.hpp>
# include <jsoncons_ext/jsonschema/jsonschema.hpp>
# include <algorithm>
# include <cmath>

namespace s3d
{
	namespace
	{
		namespace js = jsoncons::jsonschema;
		using Value = jsoncons::json;
		using Schema = js::json_schema<Value>;
		using Version = js::schema_version;

		// Build the JSON Pointer only on the way out of a failed conversion.
		struct InvalidValue
		{
			const char32* reason;
			std::string location;
		};

		[[nodiscard]]
		static Value Convert(const JSON::json_base& input)
		{
			using Type = JSON::json_base::value_t;
			switch (input.type())
			{
			case Type::null:
				return Value::null();
			case Type::boolean:
				return Value(input.get<bool>());
			case Type::number_integer:
				return Value(input.get<int64>());
			case Type::number_unsigned:
				return Value(input.get<uint64>());
			case Type::number_float:
				{
					const double value = input.get<double>();
					if (not std::isfinite(value))
					{
						throw InvalidValue{ U"Non-finite numbers are not JSON values", {} };
					}
					return Value(value);
				}
			case Type::string:
				{
					const auto& s = input.get_ref<const std::string&>();
					if (not Unicode::ValidateUTF8(s))
					{
						throw InvalidValue{ U"Invalid UTF-8 string", {} };
					}
					return Value(s);
				}
			case Type::array:
				{
					Value array(jsoncons::json_array_arg);
					array.reserve(input.size());
					try
					{
						for (const auto& item : input)
						{
							array.push_back(Convert(item));
						}
					}
					catch (InvalidValue& e)
					{
						e.location.insert(0, ("/" + std::to_string(array.size())));
						throw;
					}
					return array;
				}
			case Type::object:
				{
					using Object = JSON::json_base::object_t;
					using Member = Object::value_type;
					const auto& members = input.get_ref<const Object&>();
					Value object(jsoncons::json_object_arg);
					object.reserve(members.size());
					const auto insert = [&](const Member& member)
					{
						if (not Unicode::ValidateUTF8(member.first))
						{
							throw InvalidValue{ U"Invalid UTF-8 property name", {} };
						}
						try
						{
							object.try_emplace(member.first, Convert(member.second));
						}
						catch (InvalidValue& e)
						{
							e.location.insert(0, ("/" + jsoncons::jsonpointer::escape_string(member.first)));
							throw;
						}
					};

					// jsoncons stores sorted keys in a vector. Avoid quadratic shifts on wide objects.
					if ((members.size() > 64) && (not std::ranges::is_sorted(members, {}, &Member::first)))
					{
						Array<const Member*> order;
						order.reserve(members.size());
						for (const auto& member : members)
						{
							order.push_back(&member);
						}
						std::ranges::sort(order, {}, &Member::first);
						for (const auto* member : order)
						{
							insert(*member);
						}
					}
					else
					{
						for (const auto& member : members)
						{
							insert(member);
						}
					}
					return object;
				}
			case Type::binary:
				throw InvalidValue{ U"Binary data is not a JSON value", {} };
			default:
				throw InvalidValue{ U"Invalid JSON value", {} };
			}
		}

		[[nodiscard]]
		static const Schema& MetaSchema(const std::string& version)
		{
			if (version == Version::draft202012())
			{
				static const auto modern = js::make_json_schema(js::draft202012::schema_draft202012<Value>::get_schema());
				return modern;
			}

			static const auto draft7 = js::make_json_schema(js::draft7::schema_draft7<Value>::get_schema());
			return draft7;
		}

		[[nodiscard]]
		static JSONValidationError MakeError(const js::validation_message& message)
		{
			JSONValidationError error;
			error.instanceLocation = Unicode::FromUTF8(message.instance_location().string());
			error.keyword = Unicode::FromUTF8(message.keyword());
			error.description = Unicode::FromUTF8(message.message());
			error.evaluationPath = Unicode::FromUTF8(message.eval_path().string());
			error.schemaLocation = Unicode::FromUTF8(message.schema_location().string());
			error.details.reserve(message.details().size());
			for (const auto& detail : message.details())
			{
				error.details.push_back(MakeError(detail));
			}
			return error;
		}

		static void AppendLocation(String& dst, const String& location)
		{
			if (location.isEmpty())
			{
				dst += U"(root)";
			}
			else
			{
				dst += location;
			}
		}
	}

	struct JSONSchema::Impl
	{
		Schema schema;

		template <class Reporter>
		Optional<JSONValidationError> evaluate(const JSON& data, Reporter&& reporter) const
		{
			try
			{
				schema.validate(Convert(data.base()), std::forward<Reporter>(reporter));
				return none;
			}
			catch (const InvalidValue& e)
			{
				return JSONValidationError{ .code = JSONValidationErrorCode::InvalidInput,
					.instanceLocation = Unicode::FromUTF8(e.location), .description = e.reason };
			}
			catch (const std::exception& e)
			{
				return JSONValidationError{ .code = JSONValidationErrorCode::ValidationFailed,
					.description = Unicode::FromUTF8(e.what()) };
			}
		}
	};

	String JSONSchemaError::message() const
	{
		FormatData data;
		Formatter(data, *this);
		return std::move(data.string);
	}

	void Formatter(FormatData& formatData, const JSONSchemaError& error)
	{
		if (not error.path.isEmpty())
		{
			formatData.string += error.path;
			formatData.string += U" ";
		}
		if (error.schemaLocation)
		{
			AppendLocation(formatData.string, *error.schemaLocation);
			formatData.string += U" ";
		}
		formatData.string += error.description;
	}

	String JSONValidationError::message() const
	{
		FormatData data;
		Formatter(data, *this);
		return std::move(data.string);
	}

	void Formatter(FormatData& formatData, const JSONValidationError& error)
	{
		AppendLocation(formatData.string, error.instanceLocation);
		if (not error.keyword.isEmpty())
		{
			formatData.string += U" [";
			formatData.string += error.keyword;
			formatData.string += U"]";
		}
		formatData.string += U" ";
		formatData.string += error.description;
	}

	Optional<JSON> JSONValidationError::findInstance(const JSON& data) const
	{
		if (const auto path = JSONPointer::Parse(instanceLocation))
		{
			return data.find(*path);
		}
		return none;
	}

	bool JSONValidationReport::isValid() const noexcept
	{
		return errors.isEmpty();
	}

	JSONSchema::JSONSchema(std::shared_ptr<const Impl> impl) noexcept
		: m_impl{ std::move(impl) } {}

	Result<JSONSchema, JSONSchemaError> JSONSchema::Load(const FilePathView path)
	{
		try
		{
			auto result = Compile(JSON::Load(path, AllowExceptions::Yes));
			if (not result)
			{
				result.error().path = path;
			}
			return result;
		}
		catch (const Error& e)
		{
			return Err{ JSONSchemaError{ .code = JSONSchemaErrorCode::LoadFailed, .description = e.message(), .path = FilePath{ path } } };
		}
	}

	Result<JSONSchema, JSONSchemaError> JSONSchema::Compile(const JSON& schema)
	{
		try
		{
			Value source = Convert(schema.base());
			std::string version = Version::draft7();
			if (source.is_object() && source.contains("$schema"))
			{
				const auto& dialect = source.at("$schema");
				if (not dialect.is_string())
				{
					return Err{ JSONSchemaError{ .code = JSONSchemaErrorCode::InvalidSchema,
						.description = U"Expected a schema URI string", .schemaLocation = U"/$schema" } };
				}
				version = dialect.as<std::string>();
				if ((version != Version::draft7()) && (version != Version::draft202012()))
				{
					return Err{ JSONSchemaError{ .code = JSONSchemaErrorCode::UnsupportedVersion,
						.description = (U"Unsupported JSON Schema version " + Unicode::FromUTF8(version)), .schemaLocation = U"/$schema" } };
				}
			}

			// jsoncons can compile invalid constraints such as "multipleOf": 0.
			// Validate against the meta-schema first to report their location.
			Optional<JSONSchemaError> invalid;
			MetaSchema(version).validate(source, [&](const js::validation_message& message)
			{
				if (not invalid)
				{
					// A meta-schema can wrap the actual error in allOf / additionalProperties.
					const auto* cause = &message;
					while (cause->details().size() == 1)
					{
						cause = &cause->details().front();
					}
					invalid = JSONSchemaError{ .code = JSONSchemaErrorCode::InvalidSchema,
						.description = Unicode::FromUTF8(cause->message()), .schemaLocation = Unicode::FromUTF8(cause->instance_location().string()) };
				}
				return js::walk_state::abort;
			});
			if (invalid)
			{
				return Err{ std::move(*invalid) };
			}

			// jsoncons resolves local references and its built-in meta-schemas first.
			const auto unresolved = [](const jsoncons::uri& uri) -> Value
			{
				throw JSONSchemaError{ .code = JSONSchemaErrorCode::UnresolvedReference,
					.description = U"Unresolved schema reference", .schemaLocation = Unicode::FromUTF8(uri.string()) };
			};
			js::evaluation_options options;
			options.default_version(version).default_base_uri("siv3d://schema/document");
			return JSONSchema{ std::make_shared<Impl>(js::make_json_schema(std::move(source), unresolved, options)) };
		}
		catch (const InvalidValue& e)
		{
			return Err{ JSONSchemaError{ .code = JSONSchemaErrorCode::InvalidSchema,
				.description = e.reason, .schemaLocation = Unicode::FromUTF8(e.location) } };
		}
		catch (JSONSchemaError& e)
		{
			return Err{ std::move(e) };
		}
		catch (const std::exception& e)
		{
			return Err{ JSONSchemaError{ .code = JSONSchemaErrorCode::CompilationFailed, .description = Unicode::FromUTF8(e.what()) } };
		}
	}

	Result<void, JSONValidationError> JSONSchema::validate(const JSON& data) const
	{
		Result<void, JSONValidationError> result;
		auto failure = m_impl->evaluate(data, [&](const js::validation_message& message)
		{
			if (result)
			{
				result = Err{ MakeError(message) };
			}
			return js::walk_state::abort;
		});
		if (failure)
		{
			return Err{ std::move(*failure) };
		}
		return result;
	}

	JSONValidationReport JSONSchema::validateAll(const JSON& data, const JSONValidationOptions& options) const
	{
		JSONValidationReport report;
		validateAll(data, report, options);
		return report;
	}

	void JSONSchema::validateAll(const JSON& data, JSONValidationReport& report, const JSONValidationOptions& options) const
	{
		report.errors.clear();
		report.truncated = false;
		auto failure = m_impl->evaluate(data, [&](const js::validation_message& message)
		{
			if (options.maxErrors && (report.errors.size() >= options.maxErrors))
			{
				report.truncated = true;
				return js::walk_state::abort;
			}
			report.errors.push_back(MakeError(message));
			return js::walk_state::advance;
		});
		if (failure)
		{
			if (options.maxErrors && (report.errors.size() >= options.maxErrors))
			{
				report.errors.pop_back();
				report.truncated = true;
			}
			report.errors.push_back(std::move(*failure));
		}
	}
}
