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

# include <Siv3D/JSON.hpp>
# include <Siv3D/JSONIterator.hpp>
# include <Siv3D/Unicode.hpp>
# include <Siv3D/FormatLiteral.hpp>
# include <Siv3D/Demangle.hpp>
# include <Siv3D/Error.hpp>
# include <Siv3D/TextFileWriter.hpp>
# include <Siv3D/BinaryFileReader.hpp>
# include <algorithm>
# include "JSONValidation.hpp"

namespace s3d
{
	namespace
	{
		[[nodiscard]]
		static JSON JSONErrorResult(const AllowExceptions allowExceptions, const char* message)
		{
			if (allowExceptions)
			{
				throw Error{ message };
			}
			return JSON::Invalid();
		}

		[[nodiscard]]
		static JSON ReadJSON(IReader& reader, const AllowExceptions allowExceptions)
		{
			if (not reader.isOpen())
			{
				return JSONErrorResult(allowExceptions, "JSON::Load(): reader is not open");
			}

			const int64 size = reader.size();
			const int64 pos = reader.getPos();
			if ((pos < 0) || (size < pos))
			{
				return JSONErrorResult(allowExceptions, "JSON::Load(): invalid reader position");
			}

			const int64 remaining = (size - pos);
			const auto buffer = std::make_unique_for_overwrite<char[]>(static_cast<size_t>(remaining));
			if (not reader.readFully(buffer.get(), remaining))
			{
				return JSONErrorResult(allowExceptions, "JSON::Load(): incomplete read");
			}

			const std::string_view bytes{ buffer.get(), static_cast<size_t>(remaining) };
			// Preserve CR and NUL: text-reader normalization can change JSON tokens.
			const bool littleEndian = bytes.starts_with("\xFF\xFE");
			if (littleEndian || bytes.starts_with("\xFE\xFF"))
			{
				if (bytes.size() % 2)
				{
					return JSONErrorResult(allowExceptions, "JSON::Load(): incomplete UTF-16 code unit");
				}
				std::u16string utf16((bytes.size() / 2 - 1), u'\0');
				for (size_t i = 0; i < utf16.size(); ++i)
				{
					const uint16 first = static_cast<uint8>(bytes[2 + i * 2]);
					const uint16 second = static_cast<uint8>(bytes[3 + i * 2]);
					utf16[i] = static_cast<char16>(littleEndian ? (first | (second << 8)) : ((first << 8) | second));
				}
				return JSON::Parse(Unicode::UTF16ToUTF8(utf16), allowExceptions);
			}
			return JSON::Parse(bytes, allowExceptions);
		}

		// dump() prints discarded values as the non-JSON token <discarded>.
		[[nodiscard]]
		static bool ContainsInvalid(const JSON::json_base& value)
		{
			if (not value.is_structured())
			{
				return value.is_discarded();
			}

			return std::any_of(value.begin(), value.end(), ContainsInvalid);
		}

		[[nodiscard]]
		static bool SaveJSON(const FilePathView path, const std::string_view text)
		{
			TextFileWriter writer{ path };

			if (not writer)
			{
				return false;
			}

			const bool written = writer.writeUTF8(text);
			const bool closed = writer.close();
			return (written && closed);
		}

		static bool LoadInto(JSON& dst, auto&& source, const AllowExceptions allowExceptions)
		{
			try
			{
				dst = JSON::Load(std::forward<decltype(source)>(source), allowExceptions);
			}
			catch (const Error&)
			{
				dst = JSON::Invalid();
				throw;
			}

			return (not dst.isInvalid());
		}

		[[nodiscard]]
		static constexpr JSON::json_base::value_t ToValueType(const JSONValueType valueType) noexcept
		{
			return static_cast<JSON::json_base::value_t>(valueType);
		}

		[[nodiscard]]
		static constexpr JSONValueType ToJSONValueType(const JSON::json_base::value_t valueType) noexcept
		{
			return static_cast<JSONValueType>(valueType);
		}

		[[noreturn]]
		static void ThrowNotString()
		{
			throw Error{ "JSON::getString(): This JSON value is not a string" };
		}

		[[noreturn]]
		static void ThrowNotStringUTF8()
		{
			throw Error{ "JSON::getUTF8(): This JSON value is not a string" };
		}

		[[noreturn]]
		static void ThrowNotBinary()
		{
			throw Error{ "JSON::getBinary(): This JSON value is not a binary" };
		}

		[[noreturn]]
		static void ThrowOpSubscriptNotArray()
		{
			throw Error{ "JSON::operator [](size_t): This JSON value is not an array" };
		}

		[[noreturn]]
		static void ThrowOpSubscriptIndexOutOfRange()
		{
			throw Error{ "JSON::operator [](size_t): Index out of range" };
		}

		[[noreturn]]
		static void ThrowEraseNotArray()
		{
			throw Error{ "JSON::erase(size_t): This JSON value is not an array" };
		}

		[[noreturn]]
		static void ThrowEraseIndexOutOfRange()
		{
			throw Error{ "JSON::erase(size_t): Index out of range" };
		}
	}

	namespace detail
	{
		Optional<std::string> SerializeJSON(const JSON& value)
		{
			if (ContainsInvalid(value.base()))
			{
				return none;
			}

			try
			{
				return value.formatUTF8Minified();
			}
			catch (const JSON::json_base::exception&)
			{
				// Invalid UTF-8 in a string or object key.
				return none;
			}
		}

		void ThrowJSONGetError(const char* type, const std::string_view s)
		{
			if (s.size() <= 64)
			{
				throw Error{ fmt::format("JSON::get<{}>(\"{}\") failed", DemangleUTF8(type), s) };
			}
			else
			{
				throw Error{ fmt::format("JSON::get<{}>(\"{}\"...) failed", DemangleUTF8(type), s.substr(0, 64)) };
			}
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	JSON::JSON(const std::nullptr_t)
		: m_json(std::in_place_type<JSON::json_base>, nullptr) {}

	JSON::JSON(const JSONValueType valueType)
		: m_json(std::in_place_type<JSON::json_base>, ToValueType(valueType)) {}

	JSON::JSON(JSON::json_base::initializer_list_t init, const bool typeDeduction, const JSONValueType manualType)
		: m_json(std::in_place_type<JSON::json_base>, init, typeDeduction, ToValueType(manualType)) {}

	////////////////////////////////////////////////////////////////
	//
	//	load
	//
	////////////////////////////////////////////////////////////////

	bool JSON::load(const FilePathView path, const AllowExceptions allowExceptions)
	{
		return LoadInto(*this, path, allowExceptions);
	}

	bool JSON::load(IReader& reader, const AllowExceptions allowExceptions)
	{
		return LoadInto(*this, reader, allowExceptions);
	}

	bool JSON::load(std::unique_ptr<IReader> reader, const AllowExceptions allowExceptions)
	{
		return LoadInto(*this, std::move(reader), allowExceptions);
	}

	////////////////////////////////////////////////////////////////
	//
	//	parse
	//
	////////////////////////////////////////////////////////////////

	bool JSON::parse(const std::string_view s, const AllowExceptions allowExceptions)
	{
		try
		{
			*this = Parse(s, allowExceptions);
		}
		catch (const Error&)
		{
			*this = Invalid();
			throw;
		}

		return (not isInvalid());
	}

	bool JSON::parse(const StringView s, const AllowExceptions allowExceptions)
	{
		return parse(Unicode::ToUTF8(s), allowExceptions);
	}

	////////////////////////////////////////////////////////////////
	//
	//	operator = 
	//
	////////////////////////////////////////////////////////////////

	JSON& JSON::operator =(const char32* value)
	{
		return operator =(Unicode::ToUTF8(value));
	}

	JSON& JSON::operator =(const std::u32string_view value)
	{
		return operator =(Unicode::ToUTF8(value));
	}

	JSON& JSON::operator =(const StringView value)
	{
		return operator =(Unicode::ToUTF8(value));
	}

	JSON& JSON::operator =(const JSON& value)
	{
		return operator =(value.getConstRef());
	}

	JSON& JSON::operator =(JSON&& value)
	{
		if (std::holds_alternative<json_base>(m_json)
			&& std::holds_alternative<json_base>(value.m_json))
		{
			std::get<json_base>(m_json) = std::move(std::get<json_base>(value.m_json));
			return *this;
		}

		// Borrowed source/destination values can overlap their owning root.
		return operator =(value.getConstRef());
	}

	JSON& JSON::operator =(JSON& value)
	{
		return operator =(value.getConstRef());
	}

	////////////////////////////////////////////////////////////////
	//
	//	clone
	//
	////////////////////////////////////////////////////////////////

	JSON JSON::clone() const
	{
		return JSON(json_base(getConstRef()));
	}

	////////////////////////////////////////////////////////////////
	//
	//	getType
	//
	////////////////////////////////////////////////////////////////

	JSONValueType JSON::getType() const noexcept
	{
		return ToJSONValueType(getConstRef().type());
	}

	////////////////////////////////////////////////////////////////
	//
	//	isNull
	//
	////////////////////////////////////////////////////////////////

	bool JSON::isNull() const noexcept
	{
		return getConstRef().is_null();
	}

	////////////////////////////////////////////////////////////////
	//
	//	isBool
	//
	////////////////////////////////////////////////////////////////

	bool JSON::isBool() const noexcept
	{
		return getConstRef().is_boolean();
	}

	////////////////////////////////////////////////////////////////
	//
	//	isNumber
	//
	////////////////////////////////////////////////////////////////

	bool JSON::isNumber() const noexcept
	{
		return getConstRef().is_number();
	}

	////////////////////////////////////////////////////////////////
	//
	//	isInt
	//
	////////////////////////////////////////////////////////////////

	bool JSON::isInt() const noexcept
	{
		return getConstRef().is_number_integer();
	}

	////////////////////////////////////////////////////////////////
	//
	//	isUint
	//
	////////////////////////////////////////////////////////////////

	bool JSON::isUint() const noexcept
	{
		return getConstRef().is_number_unsigned();
	}

	////////////////////////////////////////////////////////////////
	//
	//	isFloat
	//
	////////////////////////////////////////////////////////////////

	bool JSON::isFloat() const noexcept
	{
		return getConstRef().is_number_float();
	}

	////////////////////////////////////////////////////////////////
	//
	//	isString
	//
	////////////////////////////////////////////////////////////////

	bool JSON::isString() const noexcept
	{
		return getConstRef().is_string();
	}

	////////////////////////////////////////////////////////////////
	//
	//	isPrimitive
	//
	////////////////////////////////////////////////////////////////

	bool JSON::isPrimitive() const noexcept
	{
		return getConstRef().is_primitive();
	}

	////////////////////////////////////////////////////////////////
	//
	//	isArray
	//
	////////////////////////////////////////////////////////////////

	bool JSON::isArray() const noexcept
	{
		return getConstRef().is_array();
	}

	////////////////////////////////////////////////////////////////
	//
	//	isObject
	//
	////////////////////////////////////////////////////////////////

	bool JSON::isObject() const noexcept
	{
		return getConstRef().is_object();
	}

	////////////////////////////////////////////////////////////////
	//
	//	isBinary
	//
	////////////////////////////////////////////////////////////////

	bool JSON::isBinary() const noexcept
	{
		return getConstRef().is_binary();
	}

	////////////////////////////////////////////////////////////////
	//
	//	isInvalid
	//
	////////////////////////////////////////////////////////////////

	bool JSON::isInvalid() const noexcept
	{
		return getConstRef().is_discarded();
	}

	////////////////////////////////////////////////////////////////
	//
	//	operator bool
	//
	////////////////////////////////////////////////////////////////

	JSON::operator bool() const noexcept
	{
		const auto& j = getConstRef();
		return ((not j.is_null())
			&&  (not j.is_discarded()));
	}

	////////////////////////////////////////////////////////////////
	//
	//	hasElement
	//
	////////////////////////////////////////////////////////////////

	bool JSON::hasElement(const std::string_view key) const
	{
		return getConstRef().contains(key);
	}

	bool JSON::hasElement(const StringView key) const
	{
		return getConstRef().contains(Unicode::ToUTF8(key));
	}

	////////////////////////////////////////////////////////////////
	//
	//	contains
	//
	////////////////////////////////////////////////////////////////

	bool JSON::contains(const std::string_view key) const
	{
		return getConstRef().contains(key);
	}

	bool JSON::contains(const StringView key) const
	{
		return getConstRef().contains(Unicode::ToUTF8(key));
	}

	////////////////////////////////////////////////////////////////
	//
	//	size
	//
	////////////////////////////////////////////////////////////////

	size_t JSON::size() const noexcept
	{
		return getConstRef().size();
	}

	////////////////////////////////////////////////////////////////
	//
	//	getString
	//
	////////////////////////////////////////////////////////////////

	String JSON::getString() const
	{
		if (not isString())
		{
			ThrowNotString();
		}

		return Unicode::FromUTF8(getConstRef().get<std::string_view>());
	}

	////////////////////////////////////////////////////////////////
	//
	//	getUTF8
	//
	////////////////////////////////////////////////////////////////

	std::string JSON::getUTF8() const
	{
		if (not isString())
		{
			ThrowNotStringUTF8();
		}

		return getConstRef().get<std::string>();
	}

	////////////////////////////////////////////////////////////////
	//
	//	getBinary
	//
	////////////////////////////////////////////////////////////////

	Blob JSON::getBinary() const
	{
		if (not isBinary())
		{
			ThrowNotBinary();
		}

		const auto& binary = getConstRef().get_binary();

		return Blob{ binary.data(), binary.size() };
	}

	////////////////////////////////////////////////////////////////
	//
	//	operator []
	//
	////////////////////////////////////////////////////////////////

	JSON JSON::operator [](const std::string_view key)
	{
		return JSON(std::ref(getRef()[key]));
	}

	const JSON JSON::operator [](const std::string_view key) const
	{
		try
		{
			return JSON(std::cref(getConstRef().at(key)));
		}
		catch (const json_base::exception& e)
		{
			throw Error{ fmt::format("JSON::operator []: {}", e.what()) };
		}
	}

	JSON JSON::operator [](const StringView key)
	{
		return operator[](Unicode::ToUTF8(key));
	}

	const JSON JSON::operator [](const StringView key) const
	{
		return operator[](Unicode::ToUTF8(key));
	}

	JSON JSON::operator [](const size_t index)
	{
		auto& j = getRef();

		if (not j.is_array())
		{
			ThrowOpSubscriptNotArray();
		}

		if (j.size() <= index)
		{
			ThrowOpSubscriptIndexOutOfRange();
		}

		return JSON(std::ref(j[index]));
	}

	const JSON JSON::operator [](const size_t index) const
	{
		auto& j = getConstRef();

		if (not j.is_array())
		{
			ThrowOpSubscriptNotArray();
		}

		if (j.size() <= index)
		{
			ThrowOpSubscriptIndexOutOfRange();
		}

		return JSON(std::ref(j[index]));
	}

	////////////////////////////////////////////////////////////////
	//
	//	push_back
	//
	////////////////////////////////////////////////////////////////

	void JSON::push_back(const JSON& value)
	{
		// The source can be this value or an ancestor of the destination.
		getRef().push_back(json_base(value.getConstRef()));
	}

	////////////////////////////////////////////////////////////////
	//
	//	pop_back
	//
	////////////////////////////////////////////////////////////////

	void JSON::pop_back()
	{
		erase(size() - 1);
	}

	////////////////////////////////////////////////////////////////
	//
	//	clear
	//
	////////////////////////////////////////////////////////////////

	void JSON::clear()
	{
		getRef().clear();
	}

	////////////////////////////////////////////////////////////////
	//
	//	erase
	//
	////////////////////////////////////////////////////////////////

	void JSON::erase(const std::string_view key)
	{
		getRef().erase(key);
	}

	void JSON::erase(const StringView key)
	{
		getRef().erase(Unicode::ToUTF8(key));
	}

	void JSON::erase(const size_t index)
	{
		auto& j = getRef();

		if (not j.is_array())
		{
			ThrowEraseNotArray();
		}

		if (j.size() <= index)
		{
			ThrowEraseIndexOutOfRange();
		}

		j.erase(j.begin() + index);
	}

	////////////////////////////////////////////////////////////////
	//
	//	arrayView
	//
	////////////////////////////////////////////////////////////////

	template <bool Const>
	JSON::BasicArrayView<Const>::BasicArrayView(Element& value, const bool takeOwnership)
	{
		auto* array = value.template get_ptr<ArrayType*>();
		if (not array)
		{
			throw Error{ U"JSON::arrayView(): Expected an array, got {}"_fmt(ToJSONValueType(value.type())) };
		}

		if (takeOwnership)
		{
			m_array = std::make_shared<json_base::array_t>(std::move(*array));
		}
		else
		{
			// Alias an empty owner so borrowing needs no allocation or reference count.
			m_array = std::shared_ptr<ArrayType>{ std::shared_ptr<ArrayType>{}, array };
		}
	}

	JSON::ArrayView JSON::arrayView() &
	{
		return ArrayView{ getRef(), false };
	}

	JSON::ConstArrayView JSON::arrayView() const&
	{
		return ConstArrayView{ getConstRef(), false };
	}

	JSON::ArrayView JSON::arrayView() &&
	{
		return ArrayView{ getRef(), std::holds_alternative<json_base>(m_json) };
	}

	JSON::ConstArrayView JSON::arrayView() const&&
	{
		return ConstArrayView{ getConstRef(), std::holds_alternative<json_base>(m_json) };
	}

	////////////////////////////////////////////////////////////////
	//
	//	begin, end
	//
	////////////////////////////////////////////////////////////////

	JSON::iterator JSON::begin()
	{
		auto& j = getRef();

		if (j.is_array())
		{
			return iterator{ j.begin(), 0 };
		}
		else
		{
			return iterator{ j.begin() };
		}
	}

	JSON::iterator JSON::end()
	{
		auto& j = getRef();

		if (j.is_array())
		{
			return iterator{ j.end(), j.size() };
		}
		else
		{
			return iterator{ j.end() };
		}
	}

	JSON::const_iterator JSON::begin() const noexcept
	{
		return cbegin();
	}

	JSON::const_iterator JSON::end() const noexcept
	{
		return cend();
	}

	////////////////////////////////////////////////////////////////
	//
	//	cbegin, cend
	//
	////////////////////////////////////////////////////////////////

	JSON::const_iterator JSON::cbegin() const noexcept
	{
		const auto& j = getConstRef();

		if (j.is_array())
		{
			return const_iterator{ j.cbegin(), 0 };
		}
		else
		{
			return const_iterator{ j.cbegin() };
		}
	}

	JSON::const_iterator JSON::cend() const noexcept
	{
		const auto& j = getConstRef();

		if (j.is_array())
		{
			return const_iterator{ j.cend(), j.size() };
		}
		else
		{
			return const_iterator{ j.cend() };
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	flatten
	//
	////////////////////////////////////////////////////////////////

	[[nodiscard]]
	JSON JSON::flatten() const
	{
		return JSON(getConstRef().flatten());
	}

	////////////////////////////////////////////////////////////////
	//
	//	unflatten
	//
	////////////////////////////////////////////////////////////////

	JSON JSON::unflatten() const
	{
		return JSON(getConstRef().unflatten());
	}

	////////////////////////////////////////////////////////////////
	//
	//	format
	//
	////////////////////////////////////////////////////////////////

	String JSON::format(const char32 indent, const size_t spaceCount, const EnsureAscii ensureAscii) const
	{
		return Unicode::FromUTF8(formatUTF8(indent, spaceCount, ensureAscii));
	}

	////////////////////////////////////////////////////////////////
	//
	//	formatUTF8
	//
	////////////////////////////////////////////////////////////////

	std::string JSON::formatUTF8(const char32 indent, const size_t spaceCount, const EnsureAscii ensureAscii) const
	{
		return getConstRef().dump(static_cast<int32>(spaceCount), static_cast<char>(indent), ensureAscii.getBool());
	}

	////////////////////////////////////////////////////////////////
	//
	//	formatMinified
	//
	////////////////////////////////////////////////////////////////

	String JSON::formatMinified(const EnsureAscii ensureAscii) const
	{
		return Unicode::FromUTF8(formatUTF8Minified(ensureAscii));
	}

	////////////////////////////////////////////////////////////////
	//
	//	formatUTF8Minified
	//
	////////////////////////////////////////////////////////////////

	std::string JSON::formatUTF8Minified(const EnsureAscii ensureAscii) const
	{
		return getConstRef().dump(-1, ' ', ensureAscii.getBool());
	}

	////////////////////////////////////////////////////////////////
	//
	//	save
	//
	////////////////////////////////////////////////////////////////

	bool JSON::save(const FilePathView path, const char32 indent, const size_t spaceCount, const EnsureAscii ensureAscii) const
	{
		return ((not ContainsInvalid(getConstRef())) && SaveJSON(path, formatUTF8(indent, spaceCount, ensureAscii)));
	}

	////////////////////////////////////////////////////////////////
	//
	//	saveMinified
	//
	////////////////////////////////////////////////////////////////

	bool JSON::saveMinified(const FilePathView path, const EnsureAscii ensureAscii) const
	{
		return ((not ContainsInvalid(getConstRef())) && SaveJSON(path, formatUTF8Minified(ensureAscii)));
	}

	////////////////////////////////////////////////////////////////
	//
	//	base
	//
	////////////////////////////////////////////////////////////////

	[[nodiscard]]
	const JSON::json_base& JSON::base() const
	{
		return getConstRef();
	}

	////////////////////////////////////////////////////////////////
	//
	//	toBSON
	//
	////////////////////////////////////////////////////////////////

	Blob JSON::toBSON() const
	{
		std::vector<uint8> result;
		JSON::json_base::to_bson(getConstRef(), result);
		return Blob{ result.data(), result.size() };
	}

	////////////////////////////////////////////////////////////////
	//
	//	toCBOR
	//
	////////////////////////////////////////////////////////////////

	Blob JSON::toCBOR() const
	{
		std::vector<uint8> result;
		JSON::json_base::to_cbor(getConstRef(), result);
		return Blob{ result.data(), result.size() };
	}

	////////////////////////////////////////////////////////////////
	//
	//	toMessagePack
	//
	////////////////////////////////////////////////////////////////

	Blob JSON::toMessagePack() const
	{
		std::vector<uint8> result;
		JSON::json_base::to_msgpack(getConstRef(), result);
		return Blob{ result.data(), result.size() };
	}

	////////////////////////////////////////////////////////////////
	//
	//	swap
	//
	////////////////////////////////////////////////////////////////

	void JSON::swap(JSON& other) noexcept
	{
		m_json.swap(other.m_json);
	}

	////////////////////////////////////////////////////////////////
	//
	//	operator ==
	//
	////////////////////////////////////////////////////////////////

	bool operator ==(const JSON& lhs, const JSON& rhs) noexcept
	{
		return (lhs.getConstRef() == rhs.getConstRef());
	}

	////////////////////////////////////////////////////////////////
	//
	//	Load
	//
	////////////////////////////////////////////////////////////////

	JSON JSON::Load(const FilePathView path, const AllowExceptions allowExceptions)
	{
		BinaryFileReader reader{ path };
		return ReadJSON(reader, allowExceptions);
	}

	JSON JSON::Load(IReader& reader, const AllowExceptions allowExceptions)
	{
		return ReadJSON(reader, allowExceptions);
	}

	JSON JSON::Load(std::unique_ptr<IReader> reader, const AllowExceptions allowExceptions)
	{
		if (not reader)
		{
			return JSONErrorResult(allowExceptions, "JSON::Load(): null reader");
		}
		return ReadJSON(*reader, allowExceptions);
	}

	////////////////////////////////////////////////////////////////
	//
	//	Parse
	//
	////////////////////////////////////////////////////////////////

	JSON JSON::Parse(const std::string_view s, const AllowExceptions allowExceptions)
	{
		if (s.find('\0') != std::string_view::npos)
		{
			return JSONErrorResult(allowExceptions, "JSON::Parse(): unescaped NUL in input");
		}

		JSON json;

		try
		{
			json.m_json = JSON::json_base::parse(s, nullptr, allowExceptions.getBool(), true);
		}
		catch (const JSON::json_base::exception& e)
		{
			throw Error{ fmt::format("JSON::Parse(): {}", e.what()) };
		}

		return json;
	}

	JSON JSON::Parse(const StringView s, const AllowExceptions allowExceptions)
	{
		return Parse(Unicode::ToUTF8(s), allowExceptions);
	}

	////////////////////////////////////////////////////////////////
	//
	//	FromBSON
	//
	////////////////////////////////////////////////////////////////

	JSON JSON::FromBSON(const Blob& bson, const AllowExceptions allowExceptions)
	{
		JSON json;

		try
		{
			json.m_json = JSON::json_base::from_bson(bson.begin(), bson.end(), true, allowExceptions.getBool());
		}
		catch (const std::exception& e)
		{
			throw Error{ fmt::format("JSON::FromBSON(): {}", e.what()) };
		}

		return json;
	}

	////////////////////////////////////////////////////////////////
	//
	//	FromCBOR
	//
	////////////////////////////////////////////////////////////////

	JSON JSON::FromCBOR(const Blob& cbor, const AllowExceptions allowExceptions)
	{
		JSON json;

		try
		{
			json.m_json = JSON::json_base::from_cbor(cbor.begin(), cbor.end(), true, allowExceptions.getBool());
		}
		catch (const std::exception& e)
		{
			throw Error{ fmt::format("JSON::FromCBOR(): {}", e.what()) };
		}

		return json;
	}

	////////////////////////////////////////////////////////////////
	//
	//	FromMessagePack
	//
	////////////////////////////////////////////////////////////////

	JSON JSON::FromMessagePack(const Blob& msgpack, const AllowExceptions allowExceptions)
	{
		JSON json;

		try
		{
			json.m_json = JSON::json_base::from_msgpack(msgpack.begin(), msgpack.end(), true, allowExceptions.getBool());
		}
		catch (const std::exception& e)
		{
			throw Error{ fmt::format("JSON::FromMessagePack(): {}", e.what()) };
		}

		return json;
	}

	////////////////////////////////////////////////////////////////
	//
	//	EmptyArray
	//
	////////////////////////////////////////////////////////////////

	JSON JSON::EmptyArray()
	{
		return JSON(JSONValueType::Array);
	}

	////////////////////////////////////////////////////////////////
	//
	//	EmptyObject
	//
	////////////////////////////////////////////////////////////////

	JSON JSON::EmptyObject()
	{
		return JSON(JSONValueType::Object);
	}

	////////////////////////////////////////////////////////////////
	//
	//	EmptyBinary
	//
	////////////////////////////////////////////////////////////////

	JSON JSON::EmptyBinary()
	{
		return JSON(JSONValueType::Binary);
	}

	////////////////////////////////////////////////////////////////
	//
	//	Invalid
	//
	////////////////////////////////////////////////////////////////

	JSON JSON::Invalid()
	{
		return JSON(JSONValueType::Invalid);
	}

	////////////////////////////////////////////////////////////////
	//
	//	Formatter
	//
	////////////////////////////////////////////////////////////////

	void Formatter(FormatData& formatData, const JSON& value)
	{
		formatData.string.append(value.format());
	}

	////////////////////////////////////////////////////////////////
	//
	//	(private function)
	//
	////////////////////////////////////////////////////////////////

	JSON::json_base& JSON::getRef()
	{
		if (std::holds_alternative<json_base>(m_json))
		{
			return std::get<json_base>(m_json);
		}
		else if (std::holds_alternative<std::reference_wrapper<json_base>>(m_json))
		{
			return std::get<std::reference_wrapper<json_base>>(m_json).get();
		}
		else
		{
			m_json = json_base(std::get<std::reference_wrapper<const json_base>>(m_json).get());
			return std::get<json_base>(m_json);
		}
	}

	const JSON::json_base& JSON::getConstRef() const
	{
		if (std::holds_alternative<json_base>(m_json))
		{
			return std::get<json_base>(m_json);
		}
		else if (std::holds_alternative<std::reference_wrapper<json_base>>(m_json))
		{
			return std::get<std::reference_wrapper<json_base>>(m_json).get();
		}
		else
		{
			return std::get<std::reference_wrapper<const json_base>>(m_json).get();
		}
	}

	inline namespace Literals
	{
		inline namespace JSONLiterals
		{
			////////////////////////////////////////////////////////////////
			//
			//	_json
			//
			////////////////////////////////////////////////////////////////

			[[nodiscard]]
			JSON operator ""_json(const char* str, size_t length)
			{
				return JSON::Parse(std::string_view{ str, length });
			}

			[[nodiscard]]
			JSON operator ""_json(const char32_t* str, size_t length)
			{
				return JSON::Parse(StringView{ str, length });
			}
		}
	}
}

void JSONSerializer<s3d::StringView>::to_json(s3d::JSON::json_base& j, const s3d::StringView& value)
{
	j = s3d::Unicode::ToUTF8(value);
}

void JSONSerializer<s3d::String>::to_json(s3d::JSON::json_base& j, const s3d::String& value)
{
	j = s3d::Unicode::ToUTF8(value);
}

void JSONSerializer<s3d::String>::from_json(const s3d::JSON::json_base& j, s3d::String& value)
{
	value = s3d::Unicode::FromUTF8(j.get<std::string>());
}

void JSONSerializer<std::u32string_view>::to_json(s3d::JSON::json_base& j, const std::u32string_view value)
{
	j = s3d::Unicode::ToUTF8(value);
}

void JSONSerializer<std::u32string>::to_json(s3d::JSON::json_base& j, const std::u32string& value)
{
	j = s3d::Unicode::ToUTF8(value);
}

void JSONSerializer<std::u32string>::from_json(const s3d::JSON::json_base& j, std::u32string& value)
{
	value = s3d::Unicode::UTF8ToUTF32(j.get<std::string_view>());
}

void JSONSerializer<const s3d::char32*>::to_json(s3d::JSON::json_base& j, const s3d::char32* value)
{
	j = s3d::Unicode::ToUTF8(value);
}
