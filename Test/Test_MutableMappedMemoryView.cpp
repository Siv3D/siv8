//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------
# include "Siv3DTest.hpp"
# include <type_traits>

TEMPLATE_TEST_CASE("MutableMappedMemoryView.non_owning_range", "", MutableMappedMemoryView, MappedMemoryView)
{
	STATIC_REQUIRE(std::is_aggregate_v<TestType>);
	STATIC_REQUIRE(std::is_trivially_copyable_v<TestType>);
	STATIC_REQUIRE(std::is_trivially_destructible_v<TestType>);
	STATIC_REQUIRE(std::same_as<decltype(MutableMappedMemoryView{}.data), void*>);
	STATIC_REQUIRE(std::same_as<decltype(MappedMemoryView{}.data), const void*>);
	using Element = std::conditional_t<std::same_as<TestType, MutableMappedMemoryView>, Byte, const Byte>;
	STATIC_REQUIRE(std::same_as<decltype(std::declval<const TestType&>().asSpan()), std::span<Element>>);
	constexpr TestType empty;
	STATIC_REQUIRE(empty.data == nullptr);
	STATIC_REQUIRE(empty.size == 0);
	STATIC_REQUIRE(not static_cast<bool>(empty));
	STATIC_REQUIRE(noexcept(static_cast<bool>(empty)));
	STATIC_REQUIRE(noexcept(empty.asSpan()));
	CHECK(empty.asSpan().empty());
	CHECK(empty.asSpan().data() == nullptr);
	uint8 bytes[]{ 1, 2, 3 };
	const TestType mapped{ .data = bytes, .size = sizeof(bytes) };
	CHECK(static_cast<bool>(mapped));
	CHECK(mapped.data == bytes);
	CHECK(mapped.size == sizeof(bytes));
	const TestType copy = mapped;
	CHECK(copy.data == mapped.data);
	CHECK(copy.size == mapped.size);
	const auto span = copy.asSpan();
	REQUIRE(span.data() == copy.data);
	REQUIRE(span.size() == copy.size);
	bytes[1] = 42;
	CHECK(span[1] == Byte{ 42 });
	if constexpr (std::same_as<TestType, MutableMappedMemoryView>)
	{
		span[2] = Byte{ 99 };
		CHECK(bytes[2] == 99);
	}
	// The predicate only checks the pointer, not size or the owner's lifetime.
	CHECK(static_cast<bool>(TestType{ .data = bytes, .size = 0 }));
	CHECK_FALSE(static_cast<bool>(TestType{ .data = nullptr, .size = 1 }));
}

TEST_CASE("MutableMappedMemoryView.byte_transfers")
{
	std::array<Byte, 4> bytes{ Byte{ 3 }, Byte{ 10 }, Byte{ 16 }, Byte{ 99 } };
	const MappedMemoryView src{ bytes.data(), bytes.size() };
	MemoryWriter writer;
	REQUIRE(writer.writeBytes(src.asSpan()) == 4);
	REQUIRE(writer.size() == 4);

	std::array<Byte, 4> output{};
	const MutableMappedMemoryView dst{ output.data(), output.size() };
	MemoryViewReader reader{ writer.getBlob().subspan(0) };
	REQUIRE(reader.readBytes(dst.asSpan()) == 4);
	CHECK(output == bytes);
}
