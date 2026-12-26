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
# include "ThirdParty/nanobench/nanobench.h"

TEST_CASE("Hash.rapidhash")
{
	{
		const int32 n = 123456789;
		CHECK((rapidhash::BitwiseHash(&n, sizeof(n))) == (rapidhash::BitwiseHash(&n, sizeof(n), rapidhash::DefaultSeed)));
		CHECK((rapidhash::BitwiseHash(&n, sizeof(n))) == (rapidhash::BitwiseHash(&n, sizeof(n), rapidhash::DefaultSeed, rapidhash::DefaultHashSecret)));
		CHECK((rapidhash::BitwiseHash(&n, sizeof(n))) == (rapidhash::Hash(n)));
	}

	{
		const std::string s = "Hello, Siv3D!";
		CHECK((rapidhash::BitwiseHash(s.data(), s.size())) == (rapidhash::BitwiseHash(s.data(), s.size(), rapidhash::DefaultSeed)));
		CHECK((rapidhash::BitwiseHash(s.data(), s.size())) == (rapidhash::BitwiseHash(s.data(), s.size(), rapidhash::DefaultSeed, rapidhash::DefaultHashSecret)));
	}
}

TEST_CASE("Hash.xxHash")
{
	{
		const int32 n = 123456789;
		CHECK((xxHash3::BitwiseHash(&n, sizeof(n))) == (xxHash3::BitwiseHash(&n, sizeof(n), xxHash3::DefaultSeed)));
		CHECK((xxHash3::BitwiseHash(&n, sizeof(n))) == (xxHash3::Hash(n)));
	}

	{
		const std::string s = "Hello, Siv3D!";
		CHECK((xxHash3::BitwiseHash(s.data(), s.size())) == (xxHash3::BitwiseHash(s.data(), s.size(), xxHash3::DefaultSeed)));
	}
}

TEST_CASE("MixHash")
{
	constexpr uint64 a = 1234567890123456789ull;
	constexpr uint64 b = 9876543210987654321ull;

	CHECK((MixHash(a, 0)) != (a));
	CHECK((MixHash(0, a)) != (a));

	CHECK((MixHash(a, b)) != (a));
	CHECK((MixHash(b, a)) != (a));
	
	CHECK((MixHash(a, b)) != (b));
	CHECK((MixHash(b, a)) != (b));

	CHECK((MixHash(a, 0)) != (MixHash(0, a)));
	CHECK((MixHash(a, 0)) != (MixHash(0, b)));
	CHECK((MixHash(a, 0)) != (MixHash(a, b)));
	CHECK((MixHash(a, 0)) != (MixHash(b, a)));
	CHECK((MixHash(a, b)) != (MixHash(b, a)));
}

TEST_CASE("Hash.Benchmark", "[.benchmark]")
{
	using ankerl::nanobench::Bench;
	using ankerl::nanobench::doNotOptimizeAway;
	const ScopedLogSilencer logSilencer;
	
	{
		Bench{}.title("Hash uint8").run("std::hash", [&]() { doNotOptimizeAway(std::hash<uint8>{}(uint8(123))); });
		Bench{}.title("Hash uint8").run("rapidhash::Hash", [&]() { doNotOptimizeAway(rapidhash::Hash(uint8(123))); });
		Bench{}.title("Hash uint8").run("xxHash3::Hash", [&]() { doNotOptimizeAway(xxHash3::Hash(uint8(123))); });

		Bench{}.title("Hash uint32").run("std::hash", [&]() { doNotOptimizeAway(std::hash<uint32>{}(uint32(123456789))); });
		Bench{}.title("Hash uint32").run("rapidhash::Hash", [&]() { doNotOptimizeAway(rapidhash::Hash(uint32(123456789))); });
		Bench{}.title("Hash uint32").run("xxHash3::Hash", [&]() { doNotOptimizeAway(xxHash3::Hash(uint32(123456789))); });

		Bench{}.title("Hash uint64").run("std::hash", [&]() { doNotOptimizeAway(std::hash<uint64>{}(uint64(1234567890123456789))); });
		Bench{}.title("Hash uint64").run("rapidhash::Hash", [&]() { doNotOptimizeAway(rapidhash::Hash(uint64(1234567890123456789))); });
		Bench{}.title("Hash uint64").run("xxHash3::Hash", [&]() { doNotOptimizeAway(xxHash3::Hash(uint64(1234567890123456789))); });
	}

	{
		const std::string s5 = "Siv3D";
		const std::string s20 = "Abcdefghijklmnopqrst";
		const std::string s445 = "Lorem ipsum dolor sit amet, consectetur adipiscing elit, sed do eiusmod tempor incididunt ut labore et dolore magna aliqua. Ut enim ad minim veniam, quis nostrud exercitation ullamco laboris nisi ut aliquip ex ea commodo consequat. Duis aute irure dolor in reprehenderit in voluptate velit esse cillum dolore eu fugiat nulla pariatur. Excepteur sint occaecat cupidatat non proident, sunt in culpa qui officia deserunt mollit anim id est laborum.";

		Bench{}.title("Hash std::string(5)").run("std::hash", [&]() { doNotOptimizeAway(std::hash<std::string>{}(s5)); });
		Bench{}.title("Hash std::string(5)").run("rapidhash::BitwiseHash", [&]() { doNotOptimizeAway(rapidhash::BitwiseHash(s5.data(), s5.size())); });
		Bench{}.title("Hash std::string(5)").run("xxHash3::BitwiseHash", [&]() { doNotOptimizeAway(xxHash3::BitwiseHash(s5.data(), s5.size())); });

		Bench{}.title("Hash std::string(20)").run("std::hash", [&]() { doNotOptimizeAway(std::hash<std::string>{}(s20)); });
		Bench{}.title("Hash std::string(20)").run("rapidhash::BitwiseHash", [&]() { doNotOptimizeAway(rapidhash::BitwiseHash(s20.data(), s20.size())); });
		Bench{}.title("Hash std::string(20)").run("xxHash3::BitwiseHash", [&]() { doNotOptimizeAway(xxHash3::BitwiseHash(s20.data(), s20.size())); });

		Bench{}.title("Hash std::string(445)").run("std::hash", [&]() { doNotOptimizeAway(std::hash<std::string>{}(s445)); });
		Bench{}.title("Hash std::string(445)").run("rapidhash::BitwiseHash", [&]() { doNotOptimizeAway(rapidhash::BitwiseHash(s445.data(), s445.size())); });
		Bench{}.title("Hash std::string(445)").run("xxHash3::BitwiseHash", [&]() { doNotOptimizeAway(xxHash3::BitwiseHash(s445.data(), s445.size())); });
	}

	{
		const std::u32string s5 = U"Siv3D";
		const std::u32string s20 = U"Abcdefghijklmnopqrst";
		const std::u32string s445 = U"Lorem ipsum dolor sit amet, consectetur adipiscing elit, sed do eiusmod tempor incididunt ut labore et dolore magna aliqua. Ut enim ad minim veniam, quis nostrud exercitation ullamco laboris nisi ut aliquip ex ea commodo consequat. Duis aute irure dolor in reprehenderit in voluptate velit esse cillum dolore eu fugiat nulla pariatur. Excepteur sint occaecat cupidatat non proident, sunt in culpa qui officia deserunt mollit anim id est laborum.";

		Bench{}.title("Hash std::u32string(5)").run("std::hash", [&]() { doNotOptimizeAway(std::hash<std::u32string>{}(s5)); });
		Bench{}.title("Hash std::u32string(5)").run("rapidhash::BitwiseHash", [&]() { doNotOptimizeAway(rapidhash::BitwiseHash(s5.data(), (sizeof(char32) * s5.size()))); });
		Bench{}.title("Hash std::u32string(5)").run("xxHash3::BitwiseHash", [&]() { doNotOptimizeAway(xxHash3::BitwiseHash(s5.data(), (sizeof(char32) * s5.size()))); });

		Bench{}.title("Hash std::u32string(20)").run("std::hash", [&]() { doNotOptimizeAway(std::hash<std::u32string>{}(s20)); });
		Bench{}.title("Hash std::u32string(20)").run("rapidhash::BitwiseHash", [&]() { doNotOptimizeAway(rapidhash::BitwiseHash(s20.data(), (sizeof(char32) * s20.size()))); });
		Bench{}.title("Hash std::u32string(20)").run("xxHash3::BitwiseHash", [&]() { doNotOptimizeAway(xxHash3::BitwiseHash(s20.data(), (sizeof(char32) * s20.size()))); });

		Bench{}.title("Hash std::u32string(445)").run("std::hash", [&]() { doNotOptimizeAway(std::hash<std::u32string>{}(s445)); });
		Bench{}.title("Hash std::u32string(445)").run("rapidhash::BitwiseHash", [&]() { doNotOptimizeAway(rapidhash::BitwiseHash(s445.data(), (sizeof(char32) * s445.size()))); });
		Bench{}.title("Hash std::u32string(445)").run("xxHash3::BitwiseHash", [&]() { doNotOptimizeAway(xxHash3::BitwiseHash(s445.data(), (sizeof(char32) * s445.size()))); });
	}

	{
		const std::vector<uint8> v1K(1024);
		const std::vector<uint8> v4K(4096);
		const std::vector<uint8> v16K(16384);

		Bench{}.title("Hash std::vector<uint8>(1K)").run("rapidhash::BitwiseHash", [&]() { doNotOptimizeAway(rapidhash::BitwiseHash(v1K.data(), v1K.size())); });
		Bench{}.title("Hash std::vector<uint8>(1K)").run("xxHash3::BitwiseHash", [&]() { doNotOptimizeAway(xxHash3::BitwiseHash(v1K.data(), v1K.size())); });

		Bench{}.title("Hash std::vector<uint8>(4K)").run("rapidhash::BitwiseHash", [&]() { doNotOptimizeAway(rapidhash::BitwiseHash(v4K.data(), v4K.size())); });
		Bench{}.title("Hash std::vector<uint8>(4K)").run("xxHash3::BitwiseHash", [&]() { doNotOptimizeAway(xxHash3::BitwiseHash(v4K.data(), v4K.size())); });

		Bench{}.title("Hash std::vector<uint8>(16K)").run("rapidhash::BitwiseHash", [&]() { doNotOptimizeAway(rapidhash::BitwiseHash(v16K.data(), v16K.size())); });
		Bench{}.title("Hash std::vector<uint8>(16K)").run("xxHash3::BitwiseHash", [&]() { doNotOptimizeAway(xxHash3::BitwiseHash(v16K.data(), v16K.size())); });
	}
}
