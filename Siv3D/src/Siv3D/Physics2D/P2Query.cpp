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

# include "P2WorldDetail.hpp"
# include <Siv3D/ScopeExit.hpp>
# include <cmath>
# include <exception>
# include <type_traits>

namespace s3d
{
	void detail::P2WorldDetail::endQuery() noexcept
	{
		if (--queryDepth)
		{
			return;
		}

		// A queued body's destruction may also release a queued joint.
		while (pendingJoint != P2End)
		{
			const uint32 index = pendingJoint;
			pendingJoint = joints.data[index].nextFree();
			destroyJoint(index);
		}
		while (pendingDestroy != P2End)
		{
			const uint32 index = pendingDestroy;
			pendingDestroy = bodies.data[index].nextFree();
			destroyBody(index);
		}
	}

	namespace
	{
		// Only calls into user code need to guard against edits or losing the last world owner.
		struct QueryGuard
		{
			std::shared_ptr<detail::P2WorldDetail> world;

			explicit QueryGuard(detail::P2WorldDetail& w)
				: world{ w.shared_from_this() }
			{
				++world->queryDepth;
			}

			~QueryGuard()
			{
				world->endQuery();
			}

			QueryGuard(const QueryGuard&) = delete;
			QueryGuard& operator =(const QueryGuard&) = delete;
		};

		template <class Visitor>
		struct Query
		{
			const detail::P2WorldDetail& world;
			P2QueryFilter filter;
			const Visitor& visit;
			double length = 0.0;
			bool stopped = false;
			std::exception_ptr error{};

			[[nodiscard]]
			bool accepts(const b2ShapeId id, const P2ShapeInfo& info) const noexcept
			{
				if ((filter.excludeBody == info.body) || (filter.excludeShape == info.shape))
				{
					return false;
				}

				return ((filter.target == P2QueryTarget::All)
					|| (b2Shape_IsSensor(id) == (filter.target == P2QueryTarget::Sensors)));
			}

			static bool Overlap(const b2ShapeId id, void* const context) noexcept
			{
				auto& q = *static_cast<Query*>(context);
				// Box2D starts a new traversal for each body type, even after a stop.
				if (q.stopped)
				{
					return false;
				}

				try
				{
					const auto info = q.world.info(id);
					if (not q.accepts(id, info) || q.visit(id, info))
					{
						return true;
					}
				}
				catch (...)
				{
					q.error = std::current_exception();
				}
				q.stopped = true;
				return false;
			}

			template <class Hit>
			static float Cast(const b2ShapeId id, const b2Pos point, const b2Vec2 normal,
				const float fraction, void* const context) noexcept
			{
				if constexpr (std::is_same_v<Hit, P2RaycastHit>)
				{
					// Match b2World_CastRayClosest on all ray paths, including filtered rays.
					if (fraction == 0.0f)
					{
						return -1.0f;
					}
				}
				auto& q = *static_cast<Query*>(context);
				try
				{
					const auto info = q.world.info(id);
					if (q.accepts(id, info))
					{
						const Hit hit{ info, { point.x, point.y }, { normal.x, normal.y },
							fraction, (fraction * q.length) };
						switch (q.visit(hit))
						{
						case P2CastAction::Continue:
							break;
						case P2CastAction::Clip:
							return fraction;
						case P2CastAction::Stop:
							return 0.0f;
						}
					}
					// Keep any earlier clip without recomputing the ray bounds.
					return -1.0f;
				}
				catch (...)
				{
					q.error = std::current_exception();
					return 0.0f;
				}
			}
		};

		[[nodiscard]]
		Vec2 ClosestPoint(const b2ShapeId id, const Vec2 point, const bool insideBounds) noexcept
		{
			const auto type = b2Shape_GetType(id);
			if ((type == b2_segmentShape) || (type == b2_chainSegmentShape))
			{
				// Project from the query point in double. Interpolating float endpoints
				// can give a non-zero distance even for a point on a horizontal line.
				const auto edge = (type == b2_segmentShape) ? b2Shape_GetSegment(id) : b2Shape_GetChainSegment(id).segment;
				const auto transform = b2Body_GetTransform(b2Shape_GetBody(id));
				const auto a = b2TransformWorldPoint(transform, edge.point1);
				const auto b = b2TransformWorldPoint(transform, edge.point2);
				const Vec2 start{ a.x, a.y }, end{ b.x, b.y };
				const Vec2 axis = (end - start);
				if ((point - start).dot(axis) <= 0)
				{
					return start;
				}
				if (0 <= (point - end).dot(axis))
				{
					return end;
				}
				const Vec2 normal = axis.rotated90();
				return (point - normal * ((point - start).dot(normal) / axis.lengthSq()));
			}

			// Box2D keeps witness points on the perimeter of rounded shapes even
			// during overlap. A point inside the filled shape has distance zero.
			const auto origin = detail::P2Vector(point);
			if (insideBounds && b2Shape_TestPoint(id, origin))
			{
				return point;
			}
			const auto closest = b2Shape_GetClosestPoint(id, origin);
			return{ closest.x, closest.y };
		}

		struct ShapeProxy
		{
			b2Pos origin;
			b2ShapeProxy proxy;

			explicit ShapeProxy(const Circle& circle)
			{
				const b2Circle geometry = detail::P2MakeCircle(circle);
				origin = geometry.center;
				proxy = { .count = 1, .radius = geometry.radius };
			}

			explicit ShapeProxy(const P2QueryShape& shape)
				: proxy{ detail::P2MakeQueryProxy(shape, origin) } {}
		};

		// Returns true if the visitor requested an early stop.
		template <class Region, class Visitor>
		bool Overlap(const detail::P2WorldDetail& w, const Region& region, const P2QueryFilter& filter, const Visitor& visit)
		{
			const auto found = [&](const b2ShapeId id, const P2ShapeInfo& info)
			{
				if constexpr (std::is_same_v<Region, b2Pos>)
				{
					if (not b2Shape_TestPoint(id, region))
					{
						return true;
					}
				}
				return visit(info);
			};

			Query<decltype(found)> query{ w, filter, found };
			const b2QueryFilter categories{ filter.category, filter.mask };
			const auto callback = decltype(query)::Overlap;
			if constexpr (std::is_same_v<Region, b2Pos>)
			{
				b2World_OverlapAABB(w.handle, region, {}, categories, callback, &query);
			}
			else if constexpr (std::is_same_v<Region, RectF>)
			{
				if ((region.w < 0) || (region.h < 0))
				{
					throw Error{ "P2World::overlapAABB(): width and height must be non-negative." };
				}
				const b2AABB bounds{ {}, detail::P2Vector(region.size) };
				b2World_OverlapAABB(w.handle, detail::P2Vector(region.pos), bounds, categories, callback, &query);
			}
			else
			{
				b2World_OverlapShape(w.handle, region.origin, &region.proxy, categories, callback, &query);
			}
			if (query.error)
			{
				std::rethrow_exception(query.error);
			}
			return query.stopped;
		}

		[[nodiscard]]
		bool HasOverlap(const detail::P2WorldDetail& w, const ShapeProxy& shape, const P2QueryFilter& filter)
		{
			return Overlap(w, shape, filter, [](const P2ShapeInfo&) noexcept { return false; });
		}

		template <class Region>
		void OverlapAll(const detail::P2WorldDetail& w, const Region& region, Array<P2ShapeInfo>& dst, const P2QueryFilter& filter)
		{
			dst.clear();
			Overlap(w, region, filter, [&](const P2ShapeInfo& info)
			{
				dst.push_back(info);
				return true;
			});
		}

		template <class Visitor>
		void Cast(const detail::P2WorldDetail& w, const Ray2D& ray, const double maxDistance,
			const P2QueryFilter& filter, const Visitor& visit)
		{
			if (maxDistance < 0)
			{
				throw Error{ "P2World::raycast(): maximum distance must be non-negative." };
			}
			if (maxDistance == 0)
			{
				return;
			}

			Query<Visitor> query{ w, filter, visit, maxDistance };
			b2World_CastRay(w.handle, detail::P2Vector(ray.origin), detail::P2Vector(ray.direction * maxDistance),
				{ filter.category, filter.mask }, Query<Visitor>::template Cast<P2RaycastHit>, &query);
			if (query.error)
			{
				std::rethrow_exception(query.error);
			}
		}

		template <class Visitor>
		void Cast(const detail::P2WorldDetail& w, const ShapeProxy& shape, const Vec2 translation,
			const P2QueryFilter& filter, const Visitor& visit)
		{
			Query<Visitor> query{ w, filter, visit, translation.length() };
			b2World_CastShape(w.handle, shape.origin, &shape.proxy, detail::P2Vector(translation),
				{ filter.category, filter.mask }, Query<Visitor>::template Cast<P2ShapeCastHit>, &query);
			if (query.error)
			{
				std::rethrow_exception(query.error);
			}
		}

		template <class Hit, class Source, class Travel>
		[[nodiscard]]
		Optional<Hit> Closest(const detail::P2WorldDetail& w, const Source& source, const Travel travel, const P2QueryFilter& filter)
		{
			Optional<Hit> closest;
			Cast(w, source, travel, filter, [&](const Hit& hit) noexcept
			{
				closest = hit;
				return P2CastAction::Clip;
			});
			return closest;
		}

		template <class Hit, class Source, class Travel>
		void CastAll(const detail::P2WorldDetail& w, const Source& source, const Travel travel, Array<Hit>& dst,
			const P2QueryFilter& filter)
		{
			dst.clear();
			Cast(w, source, travel, filter, [&](const Hit& hit)
			{
				dst.push_back(hit);
				return P2CastAction::Continue;
			});
		}
	}

	Optional<P2ShapeInfo> P2World::pick(const Vec2 point, const P2QueryFilter& filter) const
	{
		Optional<P2ShapeInfo> result;
		Overlap(world(), detail::P2Vector(point), filter, [&](const P2ShapeInfo& info) noexcept
		{
			result = info;
			return false;
		});
		return result;
	}

	Optional<P2NearestHit> P2World::findNearest(const Vec2 point, const double maxDistance, const P2QueryFilter& filter) const
	{
		if (maxDistance < 0)
		{
			throw Error{ "P2World::findNearest(): maximum distance must be non-negative." };
		}

		const auto origin = detail::P2Vector(point);
		const float radius = static_cast<float>(maxDistance);
		const b2AABB bounds{ { -radius, -radius }, { radius, radius } };
		Optional<P2NearestHit> result;
		double bestSq = (maxDistance * maxDistance);
		const auto visit = [&](const b2ShapeId id, const P2ShapeInfo& info) noexcept
		{
			// The tree's query box is fixed. Prune against the shrinking search radius
			// before asking Box2D for the closest point on the actual geometry.
			const b2AABB box = b2Shape_GetBounds(id);
			const auto clamped = b2Clamp(origin, box.lowerBound, box.upperBound);
			const float lowerSq = b2DistanceSquared(origin, clamped);
			if (bestSq < lowerSq)
			{
				return true;
			}

			const Vec2 position = ClosestPoint(id, point, (lowerSq == 0));
			const double distanceSq = position.distanceFromSq(point);
			if (bestSq < distanceSq)
			{
				return true;
			}
			bestSq = distanceSq;
			result = P2NearestHit{ info, position, 0.0 };
			return (bestSq != 0);
		};

		Query<decltype(visit)> query{ world(), filter, visit };
		b2World_OverlapAABB(query.world.handle, origin, bounds, { filter.category, filter.mask }, decltype(query)::Overlap, &query);
		if (result)
		{
			result->distance = std::sqrt(bestSq);
		}
		return result;
	}

	Array<P2ShapeInfo> P2World::overlapPoint(const Vec2 point, const P2QueryFilter& filter) const
	{
		Array<P2ShapeInfo> result;
		overlapPoint(point, result, filter);
		return result;
	}

	std::span<const P2ShapeInfo> P2World::overlapPoint(const Vec2 point, Array<P2ShapeInfo>& dst, const P2QueryFilter& filter) const
	{
		OverlapAll(world(), detail::P2Vector(point), dst, filter);
		return dst;
	}

	void P2World::forEachPointOverlap(const Vec2 point, FunctionRef<bool(const P2ShapeInfo&)> f, const P2QueryFilter& filter) const
	{
		const QueryGuard guard{ world() };
		Overlap(*guard.world, detail::P2Vector(point), filter, f);
	}

	Array<P2ShapeInfo> P2World::overlapAABB(const RectF& bounds, const P2QueryFilter& filter) const
	{
		Array<P2ShapeInfo> result;
		overlapAABB(bounds, result, filter);
		return result;
	}

	std::span<const P2ShapeInfo> P2World::overlapAABB(const RectF& bounds, Array<P2ShapeInfo>& dst, const P2QueryFilter& filter) const
	{
		OverlapAll(world(), bounds, dst, filter);
		return dst;
	}

	void P2World::forEachAABBOverlap(const RectF& bounds, FunctionRef<bool(const P2ShapeInfo&)> f, const P2QueryFilter& filter) const
	{
		const QueryGuard guard{ world() };
		Overlap(*guard.world, bounds, filter, f);
	}

	bool P2World::hasOverlap(const Circle& circle, const P2QueryFilter& filter) const
	{
		return HasOverlap(world(), ShapeProxy{ circle }, filter);
	}

	bool P2World::hasOverlap(const P2QueryShape& shape, const P2QueryFilter& filter) const
	{
		return HasOverlap(world(), ShapeProxy{ shape }, filter);
	}

	Array<P2ShapeInfo> P2World::overlapShape(const Circle& circle, const P2QueryFilter& filter) const
	{
		Array<P2ShapeInfo> result;
		overlapShape(circle, result, filter);
		return result;
	}

	std::span<const P2ShapeInfo> P2World::overlapShape(const Circle& circle, Array<P2ShapeInfo>& dst, const P2QueryFilter& filter) const
	{
		OverlapAll(world(), ShapeProxy{ circle }, dst, filter);
		return dst;
	}

	void P2World::forEachOverlap(const Circle& circle, FunctionRef<bool(const P2ShapeInfo&)> f, const P2QueryFilter& filter) const
	{
		const QueryGuard guard{ world() };
		Overlap(*guard.world, ShapeProxy{ circle }, filter, f);
	}

	Array<P2ShapeInfo> P2World::overlapShape(const P2QueryShape& shape, const P2QueryFilter& filter) const
	{
		Array<P2ShapeInfo> result;
		overlapShape(shape, result, filter);
		return result;
	}

	std::span<const P2ShapeInfo> P2World::overlapShape(const P2QueryShape& shape, Array<P2ShapeInfo>& dst, const P2QueryFilter& filter) const
	{
		OverlapAll(world(), ShapeProxy{ shape }, dst, filter);
		return dst;
	}

	void P2World::forEachOverlap(const P2QueryShape& shape, FunctionRef<bool(const P2ShapeInfo&)> f, const P2QueryFilter& filter) const
	{
		const QueryGuard guard{ world() };
		Overlap(*guard.world, ShapeProxy{ shape }, filter, f);
	}

	template <class Shape>
	std::span<P2BodyRef> P2World::overlapBodiesImpl(const Shape& shape, Array<P2BodyRef>& dst, const P2QueryFilter& filter) const
	{
		auto& w = world();
		const ShapeProxy region{ shape };
		dst.clear();

		// No user callbacks run during this query. Mark only successfully appended bodies
		// so a failed allocation cannot suppress them in a later contact or overlap query.
		const ScopeExit clearMarks{ [&]() noexcept
		{
			for (const auto& body : dst)
			{
				w.bodies.data[detail::P2IDAccess::Index(body.id())].listed = false;
			}
		} };
		Overlap(w, region, filter, [&](const P2ShapeInfo& info)
		{
			auto& slot = w.bodies.data[detail::P2IDAccess::Index(info.body)];
			if (not slot.listed)
			{
				dst.push_back(P2BodyRef{ w.state, info.body });
				slot.listed = true;
			}
			return true;
		});
		return dst;
	}

	Array<P2BodyRef> P2World::overlapBodies(const Circle& circle, const P2QueryFilter& filter) const
	{
		Array<P2BodyRef> result;
		overlapBodies(circle, result, filter);
		return result;
	}

	std::span<P2BodyRef> P2World::overlapBodies(const Circle& circle, Array<P2BodyRef>& dst, const P2QueryFilter& filter) const
	{
		return overlapBodiesImpl(circle, dst, filter);
	}

	Array<P2BodyRef> P2World::overlapBodies(const P2QueryShape& shape, const P2QueryFilter& filter) const
	{
		Array<P2BodyRef> result;
		overlapBodies(shape, result, filter);
		return result;
	}

	std::span<P2BodyRef> P2World::overlapBodies(const P2QueryShape& shape, Array<P2BodyRef>& dst, const P2QueryFilter& filter) const
	{
		return overlapBodiesImpl(shape, dst, filter);
	}

	Optional<P2RaycastHit> P2World::raycast(const Ray2D& ray, const double maxDistance, const P2QueryFilter& filter) const
	{
		return Closest<P2RaycastHit>(world(), ray, maxDistance, filter);
	}

	Array<P2RaycastHit> P2World::raycastAll(const Ray2D& ray, const double maxDistance, const P2QueryFilter& filter) const
	{
		Array<P2RaycastHit> result;
		raycastAll(ray, maxDistance, result, filter);
		return result;
	}

	std::span<const P2RaycastHit> P2World::raycastAll(const Ray2D& ray, const double maxDistance, Array<P2RaycastHit>& dst, const P2QueryFilter& filter) const
	{
		CastAll(world(), ray, maxDistance, dst, filter);
		return dst;
	}

	void P2World::forEachRaycastHit(const Ray2D& ray, const double maxDistance,
		FunctionRef<P2CastAction(const P2RaycastHit&)> f, const P2QueryFilter& filter) const
	{
		const QueryGuard guard{ world() };
		Cast(*guard.world, ray, maxDistance, filter, f);
	}

	Optional<P2ShapeCastHit> P2World::shapeCast(const Circle& circle, const Vec2 translation, const P2QueryFilter& filter) const
	{
		return Closest<P2ShapeCastHit>(world(), ShapeProxy{ circle }, translation, filter);
	}

	Array<P2ShapeCastHit> P2World::shapeCastAll(const Circle& circle, const Vec2 translation, const P2QueryFilter& filter) const
	{
		Array<P2ShapeCastHit> result;
		shapeCastAll(circle, translation, result, filter);
		return result;
	}

	std::span<const P2ShapeCastHit> P2World::shapeCastAll(const Circle& circle, const Vec2 translation, Array<P2ShapeCastHit>& dst, const P2QueryFilter& filter) const
	{
		CastAll(world(), ShapeProxy{ circle }, translation, dst, filter);
		return dst;
	}

	void P2World::forEachShapeCastHit(const Circle& circle, const Vec2 translation,
		FunctionRef<P2CastAction(const P2ShapeCastHit&)> f, const P2QueryFilter& filter) const
	{
		const QueryGuard guard{ world() };
		Cast(*guard.world, ShapeProxy{ circle }, translation, filter, f);
	}

	Optional<P2ShapeCastHit> P2World::shapeCast(const P2QueryShape& shape, const Vec2 translation, const P2QueryFilter& filter) const
	{
		return Closest<P2ShapeCastHit>(world(), ShapeProxy{ shape }, translation, filter);
	}

	Array<P2ShapeCastHit> P2World::shapeCastAll(const P2QueryShape& shape, const Vec2 translation, const P2QueryFilter& filter) const
	{
		Array<P2ShapeCastHit> result;
		shapeCastAll(shape, translation, result, filter);
		return result;
	}

	std::span<const P2ShapeCastHit> P2World::shapeCastAll(const P2QueryShape& shape, const Vec2 translation, Array<P2ShapeCastHit>& dst, const P2QueryFilter& filter) const
	{
		CastAll(world(), ShapeProxy{ shape }, translation, dst, filter);
		return dst;
	}

	void P2World::forEachShapeCastHit(const P2QueryShape& shape, const Vec2 translation,
		FunctionRef<P2CastAction(const P2ShapeCastHit&)> f, const P2QueryFilter& filter) const
	{
		const QueryGuard guard{ world() };
		Cast(*guard.world, ShapeProxy{ shape }, translation, filter, f);
	}
}
