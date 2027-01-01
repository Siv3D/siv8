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

# include <bit>
# include <random>
# include <Siv3D/UUIDValue.hpp>
# include <Siv3D/Unicode.hpp>

# define UUID_SYSTEM_GENERATOR
# include <ThirdParty/stduuid/uuid.h>

namespace s3d
{
	namespace
	{
		[[nodiscard]]
		static UUIDValue ToUUIDValue(const uuids::uuid& id) noexcept
		{
			std::array<uint8, 16> data;
			std::memcpy(data.data(), id.as_bytes().data(), sizeof(data));
			return UUIDValue{ data };
		}

		template <class CharType>
		void ToHex(CharType* dst, const uint8 value) noexcept
		{
			constexpr char s[16] =
			{
				'0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f'
			};

			dst[0] = static_cast<CharType>(s[value >> 4]);
			dst[1] = static_cast<CharType>(s[value & 0xF]);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	variant
	//
	////////////////////////////////////////////////////////////////

	UUIDValue::Variant UUIDValue::variant() const noexcept
	{
		return UUIDValue::Variant{ static_cast<uint8>(FromEnum(uuids::uuid{ m_bytes }.variant())) };
	}

	////////////////////////////////////////////////////////////////
	//
	//	version
	//
	////////////////////////////////////////////////////////////////

	UUIDValue::Version UUIDValue::version() const noexcept
	{
		return UUIDValue::Version{ static_cast<uint8>(FromEnum(uuids::uuid{ m_bytes }.version())) };
	}

	////////////////////////////////////////////////////////////////
	//
	//	to_string
	//
	////////////////////////////////////////////////////////////////

	std::string UUIDValue::to_string() const
	{
		std::string s(36, '-');
		ToHex(&s[0], m_bytes[0]);
		ToHex(&s[2], m_bytes[1]);
		ToHex(&s[4], m_bytes[2]);
		ToHex(&s[6], m_bytes[3]);

		ToHex(&s[9], m_bytes[4]);
		ToHex(&s[11], m_bytes[5]);

		ToHex(&s[14], m_bytes[6]);
		ToHex(&s[16], m_bytes[7]);

		ToHex(&s[19], m_bytes[8]);
		ToHex(&s[21], m_bytes[9]);

		ToHex(&s[24], m_bytes[10]);
		ToHex(&s[26], m_bytes[11]);
		ToHex(&s[28], m_bytes[12]);
		ToHex(&s[30], m_bytes[13]);
		ToHex(&s[32], m_bytes[14]);
		ToHex(&s[34], m_bytes[15]);

		return s;
	}

	////////////////////////////////////////////////////////////////
	//
	//	str
	//
	////////////////////////////////////////////////////////////////

	String UUIDValue::str() const
	{
		String s(36, U'-');
		ToHex(&s[0], m_bytes[0]);
		ToHex(&s[2], m_bytes[1]);
		ToHex(&s[4], m_bytes[2]);
		ToHex(&s[6], m_bytes[3]);

		ToHex(&s[9], m_bytes[4]);
		ToHex(&s[11], m_bytes[5]);

		ToHex(&s[14], m_bytes[6]);
		ToHex(&s[16], m_bytes[7]);

		ToHex(&s[19], m_bytes[8]);
		ToHex(&s[21], m_bytes[9]);

		ToHex(&s[24], m_bytes[10]);
		ToHex(&s[26], m_bytes[11]);
		ToHex(&s[28], m_bytes[12]);
		ToHex(&s[30], m_bytes[13]);
		ToHex(&s[32], m_bytes[14]);
		ToHex(&s[34], m_bytes[15]);

		return s;
	}

	////////////////////////////////////////////////////////////////
	//
	//	Generate
	//
	////////////////////////////////////////////////////////////////

	UUIDValue UUIDValue::Generate()
	{
		return ToUUIDValue(uuids::uuid_system_generator{}());
	}

	////////////////////////////////////////////////////////////////
	//
	//	GenerateFromRNG
	//
	////////////////////////////////////////////////////////////////

	UUIDValue UUIDValue::GenerateFromRNG(DefaultRNG& rng)
	{
		// Preserve stduuid's draws and native byte order without allocating its shared_ptr control block.
		std::uniform_int_distribution<uint32> distribution;
		std::array<uint32, 4> words;

		for (auto& word : words)
		{
			word = distribution(rng);
		}

		auto bytes = std::bit_cast<std::array<uint8, 16>>(words);
		bytes[6] = ((bytes[6] & 0x0F) | 0x40); // Version 4
		bytes[8] = ((bytes[8] & 0x3F) | 0x80); // RFC variant
		return UUIDValue{ bytes };
	}

	////////////////////////////////////////////////////////////////
	//
	//	GenerateFromName
	//
	////////////////////////////////////////////////////////////////

	UUIDValue UUIDValue::GenerateFromName(const UUIDValue& namespaceUUID, const std::string_view name)
	{
		return ToUUIDValue(uuids::uuid_name_generator{ namespaceUUID.m_bytes }(name));
	}

	UUIDValue UUIDValue::GenerateFromName(const UUIDValue& namespaceUUID, const StringView name)
	{
		return GenerateFromName(namespaceUUID, Unicode::ToUTF8(name));
	}

	////////////////////////////////////////////////////////////////
	//
	//	Nil
	//
	////////////////////////////////////////////////////////////////

	UUIDValue UUIDValue::Nil()
	{
		return{};
	}

	////////////////////////////////////////////////////////////////
	//
	//	NamespaceDNS
	//
	////////////////////////////////////////////////////////////////

	UUIDValue UUIDValue::NamespaceDNS() noexcept
	{
		return ToUUIDValue(uuids::uuid_namespace_dns);
	}

	////////////////////////////////////////////////////////////////
	//
	//	NamespaceURL
	//
	////////////////////////////////////////////////////////////////

	UUIDValue UUIDValue::NamespaceURL() noexcept
	{
		return ToUUIDValue(uuids::uuid_namespace_url);
	}

	////////////////////////////////////////////////////////////////
	//
	//	NamespaceOID
	//
	////////////////////////////////////////////////////////////////

	UUIDValue UUIDValue::NamespaceOID() noexcept
	{
		return ToUUIDValue(uuids::uuid_namespace_oid);
	}

	////////////////////////////////////////////////////////////////
	//
	//	NamespaceX500
	//
	////////////////////////////////////////////////////////////////

	UUIDValue UUIDValue::NamespaceX500() noexcept
	{
		return ToUUIDValue(uuids::uuid_namespace_x500);
	}

	////////////////////////////////////////////////////////////////
	//
	//	IsValid
	//
	////////////////////////////////////////////////////////////////

	bool UUIDValue::IsValid(const std::string_view uuid)
	{
		return uuids::uuid::is_valid_uuid(uuid);
	}

	bool UUIDValue::IsValid(const StringView uuid)
	{
		return uuids::uuid::is_valid_uuid(uuid.view());
	}

	////////////////////////////////////////////////////////////////
	//
	//	Parse
	//
	////////////////////////////////////////////////////////////////

	Optional<UUIDValue> UUIDValue::Parse(const std::string_view uuid)
	{
		if (auto result = uuids::uuid::from_string(uuid))
		{
			return ToUUIDValue(*result);
		}
		else
		{
			return none;
		}
	}

	Optional<UUIDValue> UUIDValue::Parse(const StringView uuid)
	{
		if (auto result = uuids::uuid::from_string(uuid))
		{
			return ToUUIDValue(*result);
		}
		else
		{
			return none;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	Formatter
	//
	////////////////////////////////////////////////////////////////

	void Formatter(FormatData& formatData, const UUIDValue& value)
	{
		formatData.string.append(value.str());
	}
}
