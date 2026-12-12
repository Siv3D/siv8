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
# include <exception>

namespace s3d
{
	void detail::P2WorldDetail::endQuery() noexcept
	{
		if (--queryDepth)
		{
			return;
		}

		while (pendingDestroy != P2End)
		{
			const uint32 index = pendingDestroy;
			const auto& slot = bodies.data[index];
			pendingDestroy = slot.nextFree;
			destroy({ epoch, index, slot.generation });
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
			float limit = 1.0f;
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
				if (q.limit == 0.0f)
				{
					return false;
				}

				try
				{
					const auto info = q.world.info(id);
					if (!q.accepts(id, info) || q.visit(info))
					{
						return true;
					}
				}
				catch (...)
				{
					q.error = std::current_exception();
				}
				q.limit = 0.0f;
				return false;
			}

			static float Cast(const b2ShapeId id, const b2Pos point, const b2Vec2 normal,
				const float fraction, void* const context) noexcept
			{
				auto& q = *static_cast<Query*>(context);
				try
				{
					const auto info = q.world.info(id);
					if (q.accepts(id, info))
					{
						const P2ShapeCastHit hit{ info, { point.x, point.y }, { normal.x, normal.y },
							fraction, (fraction * q.length) };
						switch (q.visit(hit))
						{
						case P2CastAction::Continue:
							break;
						case P2CastAction::Clip:
							q.limit = fraction;
							break;
						case P2CastAction::Stop:
							return 0.0f;
						}
					}
					// A rejected or uninteresting hit must not undo an earlier clip.
					return q.limit;
				}
				catch (...)
				{
					q.error = std::current_exception();
					return 0.0f;
				}
			}
		};

		template <class Visitor>
		void Overlap(const detail::P2WorldDetail& w, const Circle& circle, const P2QueryFilter& filter, const Visitor& visit)
		{
			const detail::P2Geometry geometry{ circle };
			const b2ShapeProxy proxy{ .count = 1, .radius = geometry.halfSize.x };
			Query<Visitor> query{ w, filter, visit };
			b2World_OverlapShape(w.handle, geometry.center, &proxy, { filter.category, filter.mask }, Query<Visitor>::Overlap, &query);
			if (query.error)
			{
				std::rethrow_exception(query.error);
			}
		}

		template <class Visitor>
		void Cast(const detail::P2WorldDetail& w, const Circle& circle, const Vec2 translation,
			const P2QueryFilter& filter, const Visitor& visit)
		{
			const detail::P2Geometry geometry{ circle };
			const b2ShapeProxy proxy{ .count = 1, .radius = geometry.halfSize.x };
			Query<Visitor> query{ w, filter, visit, translation.length() };
			b2World_CastShape(w.handle, geometry.center, &proxy, detail::P2Vector(translation),
				{ filter.category, filter.mask }, Query<Visitor>::Cast, &query);
			if (query.error)
			{
				std::rethrow_exception(query.error);
			}
		}
	}

	Array<P2ShapeInfo> P2World::overlapShape(const Circle& circle, const P2QueryFilter& filter) const
	{
		Array<P2ShapeInfo> result;
		overlapShape(circle, result, filter);
		return result;
	}

	void P2World::overlapShape(const Circle& circle, Array<P2ShapeInfo>& dst, const P2QueryFilter& filter) const
	{
		dst.clear();
		Overlap(world(), circle, filter, [&](const P2ShapeInfo& info)
		{
			dst.push_back(info);
			return true;
		});
	}

	void P2World::forEachOverlap(const Circle& circle, FunctionRef<bool(const P2ShapeInfo&)> f, const P2QueryFilter& filter) const
	{
		const QueryGuard guard{ world() };
		Overlap(*guard.world, circle, filter, f);
	}

	Optional<P2ShapeCastHit> P2World::shapeCast(const Circle& circle, const Vec2 translation, const P2QueryFilter& filter) const
	{
		Optional<P2ShapeCastHit> closest;
		Cast(world(), circle, translation, filter, [&](const P2ShapeCastHit& hit) noexcept
		{
			closest = hit;
			return P2CastAction::Clip;
		});
		return closest;
	}

	Array<P2ShapeCastHit> P2World::shapeCastAll(const Circle& circle, const Vec2 translation, const P2QueryFilter& filter) const
	{
		Array<P2ShapeCastHit> result;
		shapeCastAll(circle, translation, result, filter);
		return result;
	}

	void P2World::shapeCastAll(const Circle& circle, const Vec2 translation, Array<P2ShapeCastHit>& dst, const P2QueryFilter& filter) const
	{
		dst.clear();
		Cast(world(), circle, translation, filter, [&](const P2ShapeCastHit& hit)
		{
			dst.push_back(hit);
			return P2CastAction::Continue;
		});
	}

	void P2World::forEachShapeCastHit(const Circle& circle, const Vec2 translation,
		FunctionRef<P2CastAction(const P2ShapeCastHit&)> f, const P2QueryFilter& filter) const
	{
		const QueryGuard guard{ world() };
		Cast(*guard.world, circle, translation, filter, f);
	}
}
