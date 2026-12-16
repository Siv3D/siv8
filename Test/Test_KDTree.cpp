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
# include <chrono>
# include <iostream>
# include <limits>

namespace
{
	struct Vec2KDAdapter : KDTreeVec2Adapter<Array<Vec2>>
	{
		static double GetElement(const dataset_type& points, const uint32 index, const size_t dim)
		{
			return points[index].getPointer()[dim];
		}

		static const double* GetPointer(const Vec2& point)
		{
			return point.getPointer();
		}
	};

	template <class Index>
	struct Float3Adapter : KDTreeFloat3Adapter<Array<Float3>, Index>
	{
		static float GetElement(const Array<Float3>& points, const Index index, const size_t dim)
		{
			return points[index].getPointer()[dim];
		}

		static const float* GetPointer(const Float3& point)
		{
			return point.getPointer();
		}
	};

	struct CountingKDAdapter : Vec2KDAdapter
	{
		inline static size_t reads = 0;

		static double GetElement(const dataset_type& points, const uint32 index, const size_t dim)
		{
			++reads;
			return Vec2KDAdapter::GetElement(points, index, dim);
		}
	};

	using Vec2Matches = Array<std::pair<uint32, double>>;

	Array<Vec2> MakeKDPoints()
	{
		Array<Vec2> points;
		for (uint32 i = 0; i < 24; ++i)
		{
			points.emplace_back((2.0 * i), (0.25 * (i % 5)));
		}
		return points;
	}

	Vec2Matches ExpectedKDMatches(const Array<Vec2>& points, const Vec2 query,
		const size_t k, const double radiusSq = std::numeric_limits<double>::max())
	{
		Vec2Matches results;
		for (uint32 i = 0; i < points.size(); ++i)
		{
			const double distanceSq = points[i].distanceFromSq(query);
			if (distanceSq < radiusSq)
			{
				results.emplace_back(i, distanceSq);
			}
		}
		std::ranges::sort(results, {}, &Vec2Matches::value_type::second);
		results.resize(std::min(k, results.size()));
		return results;
	}

	Array<uint32> KDIndices(const Vec2Matches& matches)
	{
		Array<uint32> indices;
		for (const auto& [index, distanceSq] : matches)
		{
			indices.push_back(index);
		}
		return indices;
	}
}

TEST_CASE("KDTree.knn_overloads")
{
	const Array<Vec2> points = MakeKDPoints();
	const KDTree<Vec2KDAdapter> tree{ points };
	const Vec2 query{ 17.25, 0.125 };
	for (const size_t k : { 0, 1, 7, 24, 40 })
	{
		CAPTURE(k);
		const Vec2Matches expected = ExpectedKDMatches(points, query, k);
		const Array<uint32> expectedIndices = KDIndices(expected);
		CHECK(tree.knnSearch(k, query) == expectedIndices);

		Array<uint32> indices{ 999 };
		Vec2Matches matches{ { 999, -1.0 } };
		tree.knnSearch(k, query, indices);
		tree.knnSearch(k, query, matches);
		CHECK(indices == expectedIndices);
		CHECK(matches == expected);
	}
}

TEST_CASE("KDTree.rknn_overloads")
{
	const Array<Vec2> points = MakeKDPoints();
	const KDTree<Vec2KDAdapter> tree{ points };
	const Vec2 query{ 17.25, 0.125 };
	for (const double radius : { 0.0, 3.0, 12.0, 100.0 })
	{
		for (const size_t k : { 0, 1, 7, 40 })
		{
			CAPTURE(radius, k);
			const Vec2Matches expected = ExpectedKDMatches(points, query, k, (radius * radius));
			const Array<uint32> expectedIndices = KDIndices(expected);
			CHECK(tree.rknnSearch(radius, k, query) == expectedIndices);

			Array<uint32> indices{ 999 };
			Vec2Matches matches{ { 999, -1.0 } };
			tree.rknnSearch(radius, k, query, indices);
			tree.rknnSearch(radius, k, query, matches);
			CHECK(indices == expectedIndices);
			CHECK(matches == expected);
		}
	}
}

TEST_CASE("KDTree.radius_overloads")
{
	const Array<Vec2> points = MakeKDPoints();
	const KDTree<Vec2KDAdapter> tree{ points };
	const Vec2 query{ 17.25, 0.125 };
	for (const double radius : { 0.0, 3.0, 12.0, 100.0 })
	{
		for (const SortByDistance sortByDistance : { SortByDistance::No, SortByDistance::Yes })
		{
			CAPTURE(radius, sortByDistance.getBool());
			Vec2Matches expected = ExpectedKDMatches(points, query, points.size(), (radius * radius));
			Array<uint32> expectedIndices = KDIndices(expected);
			Array<uint32> returned = tree.radiusSearch(query, radius, sortByDistance);
			Array<uint32> indices{ 999 };
			Vec2Matches matches{ { 999, -1.0 } };
			tree.radiusSearch(query, radius, indices, sortByDistance);
			tree.radiusSearch(query, radius, matches, sortByDistance);
			if (not sortByDistance)
			{
				// Unsorted traversal order is not part of the contract.
				expectedIndices.sort();
				returned.sort();
				indices.sort();
				std::ranges::sort(expected);
				std::ranges::sort(matches);
			}
			CHECK(returned == expectedIndices);
			CHECK(indices == expectedIndices);
			CHECK(matches == expected);
		}
	}
}

TEST_CASE("KDTree.float3_boundary_and_ties")
{
	const Array<Float3> points = {
		{ 0, 0, 0 }, { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 },
		{ 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 }, { 2, 0, 0 },
		{ 3, 0, 0 }, { 4, 0, 0 }, { 5, 0, 0 }, { 6, 0, 0 },
	};
	const KDTree<Float3Adapter<uint64>> tree{ points };
	const Float3 query{ 0, 0, 0 };
	// Preserve the existing strict distance < radius behavior.
	CHECK(tree.radiusSearch(query, 0.0f).isEmpty());
	CHECK((tree.radiusSearch(query, 1.0f)) == (Array<uint64>{ 0 }));
	CHECK((tree.rknnSearch(1.0f, 20, query)) == (Array<uint64>{ 0 }));
	CHECK((tree.radiusSearch(query, 2.0f).sort()) == (Array<uint64>{ 0, 1, 2, 3, 4, 5, 6 }));

	Array<std::pair<uint64, float>> nearest;
	tree.knnSearch(3, query, nearest);
	REQUIRE(nearest.size() == 3);
	CHECK((nearest[0]) == (std::pair<uint64, float>{ 0, 0.0f }));
	// Any two unit-distance points are valid; tied index ordering is unspecified.
	for (size_t i = 1; i < nearest.size(); ++i)
	{
		CHECK(nearest[i].second == 1.0f);
		CHECK(((1 <= nearest[i].first) && (nearest[i].first <= 6)));
	}
	CHECK(nearest[1].first != nearest[2].first);
}

TEST_CASE("KDTree.empty_release_and_rebuild")
{
	Array<Vec2> points;
	KDTree<Vec2KDAdapter> tree{ points };
	const Vec2 query{ 17.25, 0.125 };
	CHECK(tree.knnSearch(5, query).isEmpty());
	CHECK(tree.rknnSearch(10.0, 5, query).isEmpty());
	CHECK(tree.radiusSearch(query, 10.0).isEmpty());
	CHECK(tree.usedMemory() == 0);

	points = MakeKDPoints();
	tree.rebuildIndex();
	CHECK(tree.knnSearch(1, query) == KDIndices(ExpectedKDMatches(points, query, 1)));
	const size_t memoryBefore = tree.usedMemory();
	REQUIRE(memoryBefore > 0);
	tree.release();
	CHECK(tree.usedMemory() < memoryBefore);

	points[0] = Vec2{ -1000, -1000 };
	points.push_back(query);
	tree.rebuildIndex();
	CHECK((tree.knnSearch(1, query)) == (Array<uint32>{ 24 }));
	CHECK(tree.usedMemory() > 0);

	points.clear();
	tree.rebuildIndex();
	Array<uint32> indices{ 999 };
	Vec2Matches matches{ { 999, -1.0 } };
	tree.knnSearch(5, query, indices);
	tree.radiusSearch(query, 10.0, matches, SortByDistance::Yes);
	CHECK(indices.isEmpty());
	CHECK(matches.isEmpty());
}

TEST_CASE("KDTree.build_once")
{
	const auto points = MakeKDPoints();
	CountingKDAdapter::reads = 0;
	KDTree<CountingKDAdapter> tree{ points };
	const size_t initial = std::exchange(CountingKDAdapter::reads, 0);
	REQUIRE(initial > 0);
	tree.rebuildIndex();
	CHECK(CountingKDAdapter::reads == initial);
}

TEST_CASE("KDTree.sorted_radius_reuses_output")
{
	const Array<Float3> points{ { 0, 0, 2 }, { 0, 0, 0 }, { 0, 0, 1 }, { 0, 0, -1 }, { 3, 0, 0 } };
	const KDTree<Float3Adapter<uint64>> tree{ points };
	const Float3 origin{ 0, 0, 0 };
	using Match = std::pair<uint64, float>;
	Array<Match> matches{ { 999, -1.0f } };
	matches.reserve(points.size());
	const auto* const storage = matches.data();
	tree.radiusSearch(origin, 3.0f, matches, SortByDistance::Yes);
	REQUIRE(matches.size() == 4);
	CHECK(matches.data() == storage);
	CHECK(matches.front() == Match{ 1, 0.0f });
	CHECK(matches.back() == Match{ 0, 4.0f });
	CHECK(matches[1].second == 1.0f);
	CHECK(matches[2].second == 1.0f);
	CHECK(matches[1].first != matches[2].first);
	tree.radiusSearch(origin, 1.0f, matches, SortByDistance::Yes);
	CHECK(matches == Array<Match>{ { 1, 0.0f } });
	tree.radiusSearch(origin, 0.0f, matches);
	CHECK(matches.isEmpty());
}

TEST_CASE("KDTree.float3_benchmark", "[.benchmark]")
{
	using Clock = std::chrono::steady_clock;
	const auto measure = [](const char* label, const int32 iterations, const auto& operation)
	{
		uint64 checksum = operation(0);
		std::array<double, 9> samples;
		for (double& sample : samples)
		{
			const auto begin = Clock::now();
			for (int32 i = 0; i < iterations; ++i)
			{
				checksum += operation(i);
			}
			sample = (std::chrono::duration<double, std::micro>(Clock::now() - begin).count() / iterations);
		}
		std::ranges::sort(samples);
		std::cout << "KDTree Float3 " << label << " median us/call=" << samples[samples.size() / 2]
			<< " checksum=" << checksum << '\n';
	};

	Array<Float3> points;
	points.reserve(32 * 32 * 32);
	for (const auto p : step(Size3D{ 32, 32, 32 }))
	{
		points.emplace_back(static_cast<float>(p.x), static_cast<float>(p.y), static_cast<float>(p.z));
	}

	REQUIRE(points.size() == (32 * 32 * 32));
	measure("build", 4, [&](int32) { return KDTree<Float3Adapter<uint32>>{ points }.usedMemory(); });
	const KDTree<Float3Adapter<uint32>> tree{ points };
	Array<std::pair<uint32, float>> matches;
	Array<uint32> indices;
	const auto query = [](const int32 i) { return Float3{ static_cast<float>(12 + i % 8), 15.3f, 14.7f }; };
	measure("sorted pairs", 100, [&](const int32 i)
		{
			tree.radiusSearch(query(i), 10.0f, matches, SortByDistance::Yes);
			return (matches.size() + matches.front().first);
		});
	measure("sorted indices", 100, [&](const int32 i)
		{
			tree.radiusSearch(query(i), 10.0f, indices, SortByDistance::Yes);
			return (indices.size() + indices.front());
		});
	measure("unsorted pairs", 5'000, [&](const int32 i)
		{
			tree.radiusSearch(query(i), 2.0f, matches);
			return (matches.size() + matches.front().first);
		});
}
