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

# include <random>
# include "Siv3DTest.hpp"

enum EnumT {};
enum class ScopedEnumT {};
struct StructT {};

namespace
{
	template <class Reader, class Type>
	concept AcceptsBinaryRead = requires(Reader& reader, Type& dst) { reader.read(dst); }
		|| requires(const Reader& reader, Type& dst) { reader.lookahead(dst); };

	template <class Writer, class Type>
	concept AcceptsBinaryWrite = requires(Writer& writer, const Type& src) { writer.write(src); };

	template <class Type>
	concept AcceptsAnyBinaryValueOperation = AcceptsBinaryRead<IReader, Type>
		|| AcceptsBinaryRead<MemoryReader, Type>
		|| AcceptsBinaryRead<MemoryViewReader, Type>
		|| AcceptsBinaryRead<BinaryFileReader, Type>
		|| requires(BinaryFileReader& reader, Type& dst) { reader.readExact(dst); }
		|| requires(BinaryFileReader& reader) { reader.read<Type>(); }
		|| requires(BinaryFileReader& reader) { reader.readExact<Type>(); }
		|| requires(const BinaryFileReader& reader) { reader.lookahead<Type>(); }
		|| AcceptsBinaryWrite<IWriter, Type>
		|| AcceptsBinaryWrite<MemoryWriter, Type>
		|| AcceptsBinaryWrite<BinaryFileWriter, Type>;

	template <class Type>
	concept AcceptsReadValue = requires(IReader& reader) { reader.read<Type>(); }
		|| requires(const IReader& reader) { reader.lookahead<Type>(); }
		|| requires(BinaryFileReader& reader) { reader.readExact<Type>(); };

	struct NoDefault
	{
		NoDefault() = delete;
		uint32 x;
	};

	static_assert(not AcceptsBinaryRead<IReader, const uint32>);
	static_assert(not AcceptsBinaryRead<MemoryReader, volatile uint32>);
	static_assert(not AcceptsBinaryRead<MemoryViewReader, const uint8[4]>);
	static_assert(not AcceptsBinaryRead<BinaryFileReader, const uint32>);
	static_assert(AcceptsBinaryWrite<IWriter, const uint32>);
	static_assert(not AcceptsBinaryWrite<IWriter, volatile uint32>);
	static_assert(not AcceptsBinaryWrite<MemoryWriter, volatile uint32>);
	static_assert(not AcceptsBinaryWrite<BinaryFileWriter, volatile uint32>);
	static_assert(AcceptsBinaryRead<IReader, NoDefault>);
	static_assert(not AcceptsReadValue<NoDefault>);
	static_assert(not AcceptsReadValue<const uint32>);
	static_assert(not AcceptsReadValue<volatile uint32>);
	static_assert(not AcceptsReadValue<uint8[4]>);
	static_assert(AcceptsReadValue<uint32>);

	static_assert(s3d::Concept::BinaryIOValue<uint32>);
	static_assert(Concept::BinaryIOValue<StructT>);
	static_assert(Concept::BinaryIOValue<Byte[4]>);
	static_assert(Concept::BinaryIOValue<std::array<Byte, 4>>);
	static_assert(not Concept::BinaryIOValue<std::string>);
	static_assert(not Concept::BinaryIOValue<Byte*>);
	static_assert(not Concept::BinaryIOValue<const std::span<Byte>>);
	static_assert(not Concept::BinaryIOValue<MutableMappedMemoryView>);
	static_assert(not Concept::BinaryIOValue<const MappedMemoryView>);

	static_assert(not AcceptsAnyBinaryValueOperation<Byte*>);
	static_assert(not AcceptsAnyBinaryValueOperation<const Byte*>);
	static_assert(not AcceptsAnyBinaryValueOperation<int32 StructT::*>);
	static_assert(not AcceptsAnyBinaryValueOperation<std::nullptr_t>);
	static_assert(not AcceptsAnyBinaryValueOperation<std::span<Byte>>);
	static_assert(not AcceptsAnyBinaryValueOperation<std::string_view>);
	static_assert(not AcceptsAnyBinaryValueOperation<StringView>);
	static_assert(not AcceptsAnyBinaryValueOperation<MutableMappedMemoryView>);
	static_assert(not AcceptsAnyBinaryValueOperation<MappedMemoryView>);

	static_assert(requires(BinaryFileReader& reader, BinaryFileWriter& writer, Byte (&bytes)[4], std::array<Byte, 4>& block)
	{
		reader.read<uint32>();
		reader.readExact<StructT>();
		reader.lookahead(block);
		reader.read(bytes);
		writer.write(block);
		writer.write(bytes);
		reader.read(bytes + 1, 3);
		writer.write(bytes + 1, 3);
	});
}

static constexpr int32 F1(Concept::Integral auto) { return 0; }
static constexpr int32 F1(Concept::SignedIntegral auto) { return 1; }
static constexpr int32 F1(Concept::UnsignedIntegral auto) { return 2; }
static constexpr int32 F1(Concept::FloatingPoint auto) { return 3; }
static constexpr int32 F1(Concept::Scalar auto) { return 4; }
static constexpr int32 F1(Concept::Arithmetic auto) { return 5; }
static constexpr int32 F1(Concept::Enum auto) { return 6; }
static constexpr int32 F1(Concept::ScopedEnum auto) { return 7; }
static constexpr int32 F1(Concept::Pointer auto) { return 8; }
static constexpr int32 F1(auto) { return 9; }

TEST_CASE("Concepts.overload")
{
	constexpr int32* p = nullptr;
	static_assert(F1(bool{}) == 2);
	static_assert(F1(uint8{}) == 2);
	static_assert(F1(int32{}) == 1);
	static_assert(F1(float{}) == 3);
	static_assert(F1(EnumT{}) == 6);
	static_assert(F1(ScopedEnumT{}) == 7);
	static_assert(F1(p) == 8);
	static_assert(F1(StructT{}) == 9);
	static_assert(F1(nullptr) == 4);
}

TEST_CASE("Concepts")
{
	static_assert(Concept::Integral<bool> == true);
	static_assert(Concept::Integral<uint8> == true);
	static_assert(Concept::Integral<int32> == true);
	static_assert(Concept::Integral<float> == false);
	static_assert(Concept::Integral<std::string> == false);
	static_assert(Concept::Integral<EnumT> == false);
	static_assert(Concept::Integral<ScopedEnumT> == false);
	static_assert(Concept::Integral<StructT> == false);

	static_assert(Concept::SignedIntegral<bool> == false);
	static_assert(Concept::SignedIntegral<uint8> == false);
	static_assert(Concept::SignedIntegral<int32> == true);
	static_assert(Concept::SignedIntegral<float> == false);
	static_assert(Concept::SignedIntegral<std::string> == false);
	static_assert(Concept::SignedIntegral<EnumT> == false);
	static_assert(Concept::SignedIntegral<ScopedEnumT> == false);
	static_assert(Concept::SignedIntegral<StructT> == false);

	static_assert(Concept::UnsignedIntegral<bool> == true);
	static_assert(Concept::UnsignedIntegral<uint8> == true);
	static_assert(Concept::UnsignedIntegral<int32> == false);
	static_assert(Concept::UnsignedIntegral<float> == false);
	static_assert(Concept::UnsignedIntegral<std::string> == false);
	static_assert(Concept::UnsignedIntegral<EnumT> == false);
	static_assert(Concept::UnsignedIntegral<ScopedEnumT> == false);
	static_assert(Concept::UnsignedIntegral<StructT> == false);

	static_assert(Concept::FloatingPoint<bool> == false);
	static_assert(Concept::FloatingPoint<uint8> == false);
	static_assert(Concept::FloatingPoint<int32> == false);
	static_assert(Concept::FloatingPoint<float> == true);
	static_assert(Concept::FloatingPoint<std::string> == false);
	static_assert(Concept::FloatingPoint<EnumT> == false);
	static_assert(Concept::FloatingPoint<ScopedEnumT> == false);
	static_assert(Concept::FloatingPoint<StructT> == false);

	static_assert(Concept::Signed<bool> == false);
	static_assert(Concept::Signed<uint8> == false);
	static_assert(Concept::Signed<int32> == true);
	static_assert(Concept::Signed<float> == true);
	static_assert(Concept::Signed<std::string> == false);
	static_assert(Concept::Signed<EnumT> == false);
	static_assert(Concept::Signed<ScopedEnumT> == false);
	static_assert(Concept::Signed<StructT> == false);

	static_assert(Concept::Arithmetic<bool> == true);
	static_assert(Concept::Arithmetic<uint8> == true);
	static_assert(Concept::Arithmetic<int32> == true);
	static_assert(Concept::Arithmetic<float> == true);
	static_assert(Concept::Arithmetic<std::string> == false);
	static_assert(Concept::Arithmetic<EnumT> == false);
	static_assert(Concept::Arithmetic<ScopedEnumT> == false);
	static_assert(Concept::Arithmetic<StructT> == false);

	static_assert(Concept::Number<bool> == false);
	static_assert(Concept::Number<const volatile bool> == false);
	static_assert(Concept::Number<uint8> == true);
	static_assert(Concept::Number<const int32> == true);
	static_assert(Concept::Number<char32> == true);
	static_assert(Concept::Number<double> == true);
	static_assert(Concept::Number<int32&> == false);
	static_assert(Concept::Number<EnumT> == false);

	static_assert(Concept::Scalar<bool> == true);
	static_assert(Concept::Scalar<uint8> == true);
	static_assert(Concept::Scalar<int32> == true);
	static_assert(Concept::Scalar<float> == true);
	static_assert(Concept::Scalar<std::string> == false);
	static_assert(Concept::Scalar<EnumT> == true);
	static_assert(Concept::Scalar<ScopedEnumT> == true);
	static_assert(Concept::Scalar<StructT> == false);

	static_assert(Concept::Enum<bool> == false);
	static_assert(Concept::Enum<uint8> == false);
	static_assert(Concept::Enum<int32> == false);
	static_assert(Concept::Enum<float> == false);
	static_assert(Concept::Enum<std::string> == false);
	static_assert(Concept::Enum<EnumT> == true);
	static_assert(Concept::Enum<ScopedEnumT> == true);
	static_assert(Concept::Enum<StructT> == false);

	static_assert(Concept::ScopedEnum<bool> == false);
	static_assert(Concept::ScopedEnum<uint8> == false);
	static_assert(Concept::ScopedEnum<int32> == false);
	static_assert(Concept::ScopedEnum<float> == false);
	static_assert(Concept::ScopedEnum<std::string> == false);
	static_assert(Concept::ScopedEnum<EnumT> == false);
	static_assert(Concept::ScopedEnum<ScopedEnumT> == true);
	static_assert(Concept::ScopedEnum<StructT> == false);

	static_assert(Concept::TriviallyCopyable<bool> == true);
	static_assert(Concept::TriviallyCopyable<uint8> == true);
	static_assert(Concept::TriviallyCopyable<int32> == true);
	static_assert(Concept::TriviallyCopyable<float> == true);
	static_assert(Concept::TriviallyCopyable<std::string> == false);
	static_assert(Concept::TriviallyCopyable<EnumT> == true);
	static_assert(Concept::TriviallyCopyable<ScopedEnumT> == true);
	static_assert(Concept::TriviallyCopyable<StructT> == true);

	static_assert(Concept::UniformRandomBitGenerator<bool> == false);
	static_assert(Concept::UniformRandomBitGenerator<uint8> == false);
	static_assert(Concept::UniformRandomBitGenerator<int32> == false);
	static_assert(Concept::UniformRandomBitGenerator<float> == false);
	static_assert(Concept::UniformRandomBitGenerator<std::string> == false);
	static_assert(Concept::UniformRandomBitGenerator<EnumT> == false);
	static_assert(Concept::UniformRandomBitGenerator<ScopedEnumT> == false);
	static_assert(Concept::UniformRandomBitGenerator<StructT> == false);
	static_assert(Concept::UniformRandomBitGenerator<std::mt19937> == true);
	static_assert(Concept::UniformRandomBitGenerator<std::random_device> == true);

	static_assert(Concept::LessThanComparable<bool> == true);
	static_assert(Concept::LessThanComparable<uint8> == true);
	static_assert(Concept::LessThanComparable<int32> == true);
	static_assert(Concept::LessThanComparable<float> == true);
	static_assert(Concept::LessThanComparable<std::string> == true);
	static_assert(Concept::LessThanComparable<EnumT> == true);
	static_assert(Concept::LessThanComparable<ScopedEnumT> == true);
	static_assert(Concept::LessThanComparable<StructT> == false);

	static_assert(Concept::Addable<bool> == true);
	static_assert(Concept::Addable<uint8> == true);
	static_assert(Concept::Addable<int32> == true);
	static_assert(Concept::Addable<float> == true);
	static_assert(Concept::Addable<std::string> == true);
	static_assert(Concept::Addable<EnumT> == false);
	static_assert(Concept::Addable<ScopedEnumT> == false);
	static_assert(Concept::Addable<StructT> == false);

	static_assert(Concept::ContainerCompatibleRange<bool, bool> == false);
	static_assert(Concept::ContainerCompatibleRange<uint8, uint8> == false);
	static_assert(Concept::ContainerCompatibleRange<int32, int32> == false);
	static_assert(Concept::ContainerCompatibleRange<float, float> == false);
	static_assert(Concept::ContainerCompatibleRange<std::string, std::string> == false);
	static_assert(Concept::ContainerCompatibleRange<EnumT, EnumT> == false);
	static_assert(Concept::ContainerCompatibleRange<ScopedEnumT, ScopedEnumT> == false);
	static_assert(Concept::ContainerCompatibleRange<StructT, StructT> == false);
	static_assert(Concept::ContainerCompatibleRange<std::vector<int32>, int32> == true);
	static_assert(Concept::ContainerCompatibleRange<Array<int32>, int32> == true);
	static_assert(Concept::ContainerCompatibleRange<std::string_view, char> == true);
	static_assert(Concept::ContainerCompatibleRange<String, char32> == true);
	static_assert(Concept::ContainerCompatibleRange<StringView, char32> == true);
	static_assert(Concept::ContainerCompatibleRange<std::array<int32, 3>, int32> == true);
}
