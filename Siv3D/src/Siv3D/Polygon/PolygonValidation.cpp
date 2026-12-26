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

# include <algorithm>
# include <cmath>
# include <compare>
# include <limits>
# include <Siv3D/Array.hpp>
# include <Siv3D/2DShapes.hpp>
# include <Siv3D/DisjointSet.hpp>
# include <Siv3D/Geometry2D/PointContainment.hpp>
# include "PolygonValidation.hpp"

namespace s3d::detail
{
	namespace
	{
		using Ring = std::span<const Vec2>;

		struct Box
		{
			Vec2 min;
			Vec2 max;

			[[nodiscard]]
			bool overlaps(const Box& other) const noexcept
			{
				return ((min.x <= other.max.x) && (other.min.x <= max.x)
					&& (min.y <= other.max.y) && (other.min.y <= max.y));
			}
		};

		struct Edge
		{
			Box box;
			uint32 ring;
			uint32 index;
		};

		// 2 つの輪郭が内部を分断せずに接する点
		struct Contact
		{
			Vec2 point;
			uint32 ringA;
			uint32 ringB;
		};

		// a から見た b, c の向き。座標と積の丸め誤差に収まる差は 0（共線）とする。
		[[nodiscard]]
		int32 Orientation(const Vec2& a, const Vec2& b, const Vec2& c) noexcept
		{
			constexpr double Epsilon = std::numeric_limits<double>::epsilon();
			const Vec2 ab = (b - a);
			const Vec2 ac = (c - a);
			const double lhs = (ab.x * ac.y);
			const double rhs = (ab.y * ac.x);
			// x 座標の丸め誤差には y 方向の長さを、y 座標には x 方向の長さを掛ける。
			// 局所的な誤差に使う span² は 4 * (|lhs| + |rhs|) 以上になる。
			const double x = (Abs(ab.x) + Abs(ac.x));
			const double y = (Abs(ab.y) + Abs(ac.y));
			const double span = (x + y);
			const double tolerance = (Epsilon * (((Abs(a.x) + span) * y) + ((Abs(a.y) + span) * x)));
			const double difference = (lhs - rhs);
			return ((tolerance < difference) - (difference < -tolerance));
		}

		[[nodiscard]]
		size_t Next(const Ring ring, const size_t i) noexcept
		{
			return (((i + 1) == ring.size()) ? 0 : (i + 1));
		}

		[[nodiscard]]
		size_t Previous(const Ring ring, const size_t i) noexcept
		{
			return ((i == 0) ? (ring.size() - 1) : (i - 1));
		}

		[[nodiscard]]
		PolygonFailureType ValidateRing(const Ring ring, const bool isHole) noexcept
		{
			for (const auto& point : ring)
			{
				if (not (std::isfinite(point.x) && std::isfinite(point.y)))
				{
					return PolygonFailureType::InvalidCoordinate;
				}
			}

			if (ring.size() < 3)
			{
				return PolygonFailureType::FewPoints;
			}

			// 先頭頂点を原点にし、原点から離れた小さな輪郭での桁落ちを避ける。
			double area = 0.0;
			for (size_t i = 0; i < ring.size(); ++i)
			{
				const Vec2& previous = ring[Previous(ring, i)];
				const Vec2& next = ring[Next(ring, i)];
				const int32 turn = Orientation(ring[i], next, previous);
				if ((turn == 0) && (0.0 < (previous - ring[i]).dot(next - ring[i])))
				{
					return PolygonFailureType::Spikes;
				}
				const Vec2 a = (ring[i] - ring[0]);
				const Vec2 b = (next - ring[0]);
				area += ((a.x * b.y) - (a.y * b.x));
			}

			return ((isHole ? (area < 0.0) : (0.0 < area)) ? PolygonFailureType::Ok : PolygonFailureType::WrongOrientation);
		}

		// 円弧などを細かく分割した輪郭は、少数の単調な区間に分かれている。
		// その順序を利用する。区間の多い形でマージを繰り返さないよう、回数には上限を設ける。
		template <class Less>
		void SortByLowerBound(Array<Edge>& items, const Less& less)
		{
			if (256 <= items.size())
			{
				auto first = items.begin();
				for (int32 run = 0; run < 8; ++run)
				{
					auto last = std::is_sorted_until(first, items.end(), less);
					if (last == (first + 1))
					{
						last = std::is_sorted_until(first, items.end(), [&](const Edge& a, const Edge& b) { return less(b, a); });
						std::reverse(first, last);
					}
					if (first != items.begin())
					{
						std::inplace_merge(items.begin(), first, last, less);
					}
					if (last == items.end())
					{
						return;
					}
					first = last;
				}
			}
			std::sort(items.begin(), items.end(), less);
		}

		// 境界ボックスが重なる組を visitor に渡す。visitor が false を返したら中断する。
		template <class Visitor>
		bool VisitOverlaps(Array<Edge>& items, Visitor&& visitor)
		{
			if (items.size() < 2)
			{
				return true;
			}

			// 走査方向の範囲が重なる組だけを比較するため、辺が短く写る軸を選ぶ。
			Box bounds = items.front().box;
			Vec2 lengths{ 0, 0 };
			for (const auto& item : items)
			{
				bounds.min = Vec2{ Min(bounds.min.x, item.box.min.x), Min(bounds.min.y, item.box.min.y) };
				bounds.max = Vec2{ Max(bounds.max.x, item.box.max.x), Max(bounds.max.y, item.box.max.y) };
				lengths += (item.box.max - item.box.min);
			}
			const Vec2 size = (bounds.max - bounds.min);
			const bool alongX = ((lengths.x * size.y) <= (lengths.y * size.x));
			const auto low = [alongX](const Edge& item) { return (alongX ? item.box.min.x : item.box.min.y); };
			const auto high = [alongX](const Edge& item) { return (alongX ? item.box.max.x : item.box.max.y); };

			SortByLowerBound(items, [&](const Edge& a, const Edge& b) { return (low(a) < low(b)); });

			for (size_t i = 0; i < items.size(); ++i)
			{
				const double end = high(items[i]);
				for (size_t j = (i + 1); (j < items.size()) && (low(items[j]) <= end); ++j)
				{
					if (items[i].box.overlaps(items[j].box) && (not visitor(items[i], items[j])))
					{
						return false;
					}
				}
			}
			return true;
		}

		// point から direction への半直線が、point を通る輪郭の内側（next から previous へ正の向きに回る範囲）へ出るか
		[[nodiscard]]
		bool PointsInside(const Vec2& point, const Vec2& previous, const Vec2& next, const Vec2& direction) noexcept
		{
			const int32 fromNext = Orientation(point, next, direction);
			const int32 toPrevious = Orientation(point, direction, previous);
			const int32 turn = Orientation(point, next, previous);
			if (0 < turn)
			{
				return ((0 < fromNext) && (0 < toPrevious));
			}
			if (turn < 0)
			{
				return ((0 < fromNext) || (0 < toPrevious));
			}
			return (0 < fromNext);
		}

		enum class EdgeRelation
		{
			Disjoint,
			Contact,
			Crossing,
		};

		// 別の輪郭の辺どうしを調べる。1 点で接し、どちらの輪郭も相手の内側にあれば Contact とする。
		[[nodiscard]]
		EdgeRelation RelateEdges(const Ring ringA, const size_t indexA, const Ring ringB, const size_t indexB, Vec2& contact) noexcept
		{
			const Vec2& a0 = ringA[indexA];
			const Vec2& a1 = ringA[Next(ringA, indexA)];
			const Vec2& b0 = ringB[indexB];
			const Vec2& b1 = ringB[Next(ringB, indexB)];
			const int32 sideB0 = Orientation(a0, a1, b0);
			const int32 sideB1 = Orientation(a0, a1, b1);
			const int32 sideA0 = Orientation(b0, b1, a0);
			const int32 sideA1 = Orientation(b0, b1, a1);

			if (((sideB0 * sideB1) > 0) || ((sideA0 * sideA1) > 0))
			{
				return EdgeRelation::Disjoint;
			}

			if (((sideB0 * sideB1) < 0) && ((sideA0 * sideA1) < 0))
			{
				return EdgeRelation::Crossing;
			}

			// 共線と判定した点は、丸め誤差で辺からわずかに外れていても長い方の軸で範囲を調べる。
			const auto within = [](const Vec2& p, const Vec2& s, const Vec2& e)
			{
				return ((Abs(e.x - s.x) >= Abs(e.y - s.y))
					? ((Min(s.x, e.x) <= p.x) && (p.x <= Max(s.x, e.x)))
					: ((Min(s.y, e.y) <= p.y) && (p.y <= Max(s.y, e.y))));
			};
			const bool onA0 = ((sideB0 == 0) && within(b0, a0, a1));
			const bool onA1 = ((sideB1 == 0) && within(b1, a0, a1));
			const bool onB0 = ((sideA0 == 0) && within(a0, b0, b1));
			const bool onB1 = ((sideA1 == 0) && within(a1, b0, b1));

			if (not (onA0 || onA1 || onB0 || onB1))
			{
				return EdgeRelation::Disjoint;
			}

			contact = (onA0 ? b0 : onA1 ? b1 : onB0 ? a0 : a1);

			// 異なる 2 点を共有すれば辺が重なっている。
			if ((onA1 && (b1 != contact)) || (onB0 && (a0 != contact)) || (onB1 && (a1 != contact)))
			{
				return EdgeRelation::Crossing;
			}

			struct Neighbors
			{
				Vec2 previous;
				Vec2 next;
			};

			const auto neighbors = [&contact](const Ring ring, const size_t index) -> Neighbors
			{
				const size_t next = Next(ring, index);
				if (contact == ring[index])
				{
					return { ring[Previous(ring, index)], ring[next] };
				}
				if (contact == ring[next])
				{
					return { ring[index], ring[Next(ring, next)] };
				}
				return { ring[index], ring[next] };
			};
			const auto [previousA, nextA] = neighbors(ringA, indexA);
			const auto [previousB, nextB] = neighbors(ringB, indexB);

			return ((PointsInside(contact, previousA, nextA, previousB) && PointsInside(contact, previousA, nextA, nextB)
				&& PointsInside(contact, previousB, nextB, previousA) && PointsInside(contact, previousB, nextB, nextA))
				? EdgeRelation::Contact : EdgeRelation::Crossing);
		}

		// 隣り合わない辺どうしが点を共有するか
		[[nodiscard]]
		bool EdgesTouch(const Vec2& a0, const Vec2& a1, const Vec2& b0, const Vec2& b1) noexcept
		{
			// 共線な辺は、呼び出し側で確かめた境界ボックスの重なりだけで共有点を持つ。
			return (((Orientation(a0, a1, b0) * Orientation(a0, a1, b1)) <= 0)
				&& ((Orientation(b0, b1, a0) * Orientation(b0, b1, a1)) <= 0));
		}

		// 輪郭と接点を頂点とする 2 部グラフに閉路があれば、輪郭に囲まれた内部が分断されている。
		[[nodiscard]]
		bool SeparatesInterior(const Array<Contact>& contacts, const size_t ringCount)
		{
			if (contacts.isEmpty())
			{
				return false;
			}

			struct Link
			{
				double x;
				double y;
				uint32 ring;

				auto operator <=>(const Link&) const = default;
			};

			Array<Link> links{ Arg::reserve = (contacts.size() * 2) };
			for (const auto& contact : contacts)
			{
				links.push_back({ contact.point.x, contact.point.y, contact.ringA });
				links.push_back({ contact.point.x, contact.point.y, contact.ringB });
			}
			links.sort_and_unique();

			// 同じ接点を共有する輪郭を順につなぐ。
			DisjointSet<uint32> components{ ringCount };
			for (size_t i = 1; i < links.size(); ++i)
			{
				const Link& previous = links[i - 1];
				const Link& current = links[i];
				if ((previous.x == current.x) && (previous.y == current.y) && (not components.merge(previous.ring, current.ring)))
				{
					return true;
				}
			}
			return false;
		}
	}

	PolygonFailureType ValidateRingTopology(const std::span<const std::span<const Vec2>> rings)
	{
		if (rings.empty())
		{
			return PolygonFailureType::FewPoints;
		}

		size_t vertexCount = 0;
		for (size_t i = 0; i < rings.size(); ++i)
		{
			if (const auto failure = ValidateRing(rings[i], (i != 0)); failure != PolygonFailureType::Ok)
			{
				return failure;
			}
			vertexCount += rings[i].size();
		}

		if (vertexCount == 3)
		{
			return PolygonFailureType::Ok;
		}

		Array<Edge> edges{ Arg::reserve = vertexCount };
		Array<Edge> boxes{ Arg::reserve = ((1 < rings.size()) ? rings.size() : 0) };
		for (uint32 r = 0; r < rings.size(); ++r)
		{
			const Ring ring = rings[r];
			Box ringBox{ ring[0], ring[0] };
			for (uint32 i = 0; i < ring.size(); ++i)
			{
				const Vec2& a = ring[i];
				const Vec2& b = ring[Next(ring, i)];
				edges.push_back({ Box{ Vec2{ Min(a.x, b.x), Min(a.y, b.y) }, Vec2{ Max(a.x, b.x), Max(a.y, b.y) } }, r, i });
				ringBox.min = Vec2{ Min(ringBox.min.x, a.x), Min(ringBox.min.y, a.y) };
				ringBox.max = Vec2{ Max(ringBox.max.x, a.x), Max(ringBox.max.y, a.y) };
			}
			if (1 < rings.size())
			{
				boxes.push_back({ ringBox, r, 0 });
			}
		}

		Array<Contact> contacts;
		const bool simple = VisitOverlaps(edges, [&](const Edge& a, const Edge& b)
			{
				const Ring ringA = rings[a.ring];
				const Ring ringB = rings[b.ring];
				if (a.ring == b.ring)
				{
					if ((Next(ringA, a.index) == b.index) || (Next(ringA, b.index) == a.index))
					{
						return true;
					}
					return (not EdgesTouch(ringA[a.index], ringA[Next(ringA, a.index)], ringA[b.index], ringA[Next(ringA, b.index)]));
				}

				Vec2 point;
				switch (RelateEdges(ringA, a.index, ringB, b.index, point))
				{
				case EdgeRelation::Contact:
					contacts.push_back({ point, a.ring, b.ring });
					return true;
				case EdgeRelation::Crossing:
					return false;
				default:
					return true;
				}
			});

		if (not simple)
		{
			return PolygonFailureType::SelfIntersections;
		}

		if (rings.size() == 1)
		{
			return PolygonFailureType::Ok;
		}

		struct RingPair
		{
			uint32 lower;
			uint32 upper;

			RingPair(const uint32 a, const uint32 b) noexcept
				: lower{ Min(a, b) }
				, upper{ Max(a, b) } {}

			auto operator <=>(const RingPair&) const = default;
		};

		// 辺は交差しないため、相手に接していない穴の位置は任意の 1 頂点で決まる。
		Array<bool> touchesOuter(rings.size(), false);
		Array<RingPair> touchingHoles;
		for (const auto& contact : contacts)
		{
			const RingPair pair{ contact.ringA, contact.ringB };
			if (pair.lower == 0)
			{
				touchesOuter[pair.upper] = true;
			}
			else
			{
				touchingHoles.push_back(pair);
			}
		}
		std::sort(touchingHoles.begin(), touchingHoles.end());

		constexpr PointContainmentOptions ExcludeBoundary{ .boundary = PointContainmentBoundaryPolicy::Excluded };
		const Box outerBox = boxes.front().box;
		for (size_t i = 1; i < rings.size(); ++i)
		{
			if ((not touchesOuter[i])
				&& not (outerBox.overlaps(boxes[i].box) && Geometry2D::ContainsPoint<ExcludeBoundary, Vec2>(rings[0], rings[i].front())))
			{
				return PolygonFailureType::InteriorRingsOutside;
			}
		}

		boxes.erase(boxes.begin());
		const bool separated = VisitOverlaps(boxes, [&](const Edge& a, const Edge& b)
			{
				if (std::binary_search(touchingHoles.begin(), touchingHoles.end(), RingPair{ a.ring, b.ring }))
				{
					return true;
				}
				return (not Geometry2D::ContainsPoint<ExcludeBoundary, Vec2>(rings[a.ring], rings[b.ring].front())
					&& not Geometry2D::ContainsPoint<ExcludeBoundary, Vec2>(rings[b.ring], rings[a.ring].front()));
			});

		if (not separated)
		{
			return PolygonFailureType::NestedInteriorRings;
		}

		return (SeparatesInterior(contacts, rings.size()) ? PolygonFailureType::DisconnectedInterior : PolygonFailureType::Ok);
	}
}
