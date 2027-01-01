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
# include <Siv3D/Utility.hpp>
# include <algorithm>
# include <cmath>

namespace s3d
{
	s3d_P2PartFilter detail::P2WorldDetail::partFilter(const P2ShapeID id, const P2ShapeSlot& slot) const noexcept
	{
		s3d_P2PartFilter filter{ slot.handle, P2IDAccess::Index(id), this, nullptr };
		if (1 < children(slot).size())
		{
			filter.samePart = [](const b2ShapeId child, const uint32 index, const void* context) noexcept
			{
				const auto& lookup = static_cast<const P2WorldDetail*>(context)->shapeIndices;
				const auto it = lookup.find(b2StoreShapeId(child));
				return ((it != lookup.end()) && (it->second.index == index));
			};
		}
		return filter;
	}

	namespace
	{
		struct ContactQuery
		{
			detail::P2WorldDetail& world;
			b2BodyId body{};
			s3d_P2PartFilter part{};

			ContactQuery(detail::P2WorldDetail& w, const P2BodyID id)
				: world{ w }
				, body{ w.native(id) } {}

			ContactQuery(detail::P2WorldDetail& w, const P2ShapeID id)
				: world{ w }
			{
				const auto& slot = w.part(id);
				if (slot.isSensor)
				{
					return;
				}

				const auto& owner = w.bodies.data[detail::P2IDAccess::Index(slot.ownerKey)];
				body = owner.handle;
				if (owner.first != owner.last)
				{
					part = w.partFilter(id, slot);
				}
			}

			[[nodiscard]]
			const s3d_P2PartFilter* filter() const noexcept
			{
				return (B2_IS_NULL(part.first) ? nullptr : &part);
			}

			[[nodiscard]]
			bool findGround(const P2GroundFilter& settings, s3d_P2GroundContact* const result = nullptr) const
			{
				const double length = settings.up.length();
				if (length == 0)
				{
					throw Error{ "Physics2D: ground up direction must be non-zero." };
				}
				if ((settings.maxSlope < 0) || (Math::HalfPi <= settings.maxSlope))
				{
					throw Error{ "Physics2D: maxSlope must be in [0, pi/2)." };
				}
				if ((settings.maxSeparation < 0) || (settings.maxSeparatingSpeed < 0))
				{
					throw Error{ "Physics2D: maxSeparation and maxSeparatingSpeed must be non-negative." };
				}
				if (B2_IS_NULL(body))
				{
					return false;
				}
				// Allow for float rounding of contact normals at the slope limit.
				constexpr double AngleTolerance = (Math::Pi / 180'000); // 0.001°
				const s3d_P2GroundFilter ground{
					detail::P2Vector(settings.up / length),
					static_cast<float>(std::tan(Min((settings.maxSlope + AngleTolerance), Math::HalfPi))),
					static_cast<float>(settings.maxSeparation),
					static_cast<float>(settings.maxSeparatingSpeed)
				};
				return s3d_P2GetGroundContact(body, filter(), &ground, result);
			}

			[[nodiscard]]
			Optional<P2GroundContact> getGroundContact(const P2GroundFilter& settings) const
			{
				s3d_P2GroundContact ground;
				if (not findGround(settings, &ground))
				{
					return none;
				}
				return P2GroundContact{
					world.info(ground.shape),
					{ ground.point.x, ground.point.y },
					{ ground.normal.x, ground.normal.y },
					{ ground.velocity.x, ground.velocity.y },
					{ ground.relativeVelocity.x, ground.relativeVelocity.y },
					ground.separation
				};
			}

			[[nodiscard]]
			bool isTouching(const P2BodyID* const other = nullptr) const noexcept
			{
				if (B2_IS_NULL(body))
				{
					return false;
				}

				b2BodyId target{};
				if (other)
				{
					if (not world.valid(*other))
					{
						return false;
					}
					target = world.bodies.data[detail::P2IDAccess::Index(*other)].handle;
				}
				return (s3d_P2GetContactBodies(body, filter(), target, nullptr, 1) != 0);
			}

			void getContactBodyIDs(Array<P2BodyID>& dst) const
			{
				dst.clear();
				const int32 capacity = B2_IS_NULL(body) ? 0 : b2Body_GetContactCapacity(body);
				if (capacity == 0)
				{
					return;
				}

				auto& buffer = world.bodyScratch;
				if (buffer.size() < static_cast<size_t>(capacity))
				{
					buffer.resize(static_cast<size_t>(capacity));
				}
				const int32 count = s3d_P2GetContactBodies(body, filter(), b2_nullBodyId, buffer.data(), capacity);
				if (count == 1)
				{
					dst.push_back(world.bodyID(buffer[0]));
					return;
				}

				// Reserve before marking. No callbacks or allocations can interrupt the marks and their cleanup.
				dst.reserve(Min(static_cast<size_t>(count), world.bodyKeys.size()));
				for (int32 i = 0; i < count; ++i)
				{
					const auto id = world.bodyID(buffer[i]);
					auto& slot = world.bodies.data[detail::P2IDAccess::Index(id)];
					if (not slot.listed)
					{
						slot.listed = true;
						dst.push_back(id);
					}
				}
				for (const auto id : dst)
				{
					world.bodies.data[detail::P2IDAccess::Index(id)].listed = false;
				}
			}
		};
	}

	Array<P2BodyIDPair> P2World::getContactBodyPairs() const
	{
		Array<P2BodyIDPair> result;
		getContactBodyPairs(result);
		return result;
	}

	std::span<const P2BodyIDPair> P2World::getContactBodyPairs(Array<P2BodyIDPair>& dst) const
	{
		auto& w = world();
		dst.clear();
		auto& buffer = w.bodyScratch;
		int uniqueCount = 0;
		const int32 count = s3d_P2GetContactBodyPairs(w.handle, buffer.data(), (buffer.size() / 2), &uniqueCount);
		if (count == 0)
		{
			return dst;
		}
		if ((buffer.size() / 2) < static_cast<size_t>(count))
		{
			buffer.resize(2 * static_cast<size_t>(count));
			s3d_P2GetContactBodyPairs(w.handle, buffer.data(), (buffer.size() / 2), &uniqueCount);
		}

		auto& seen = w.contactPairScratch;
		if (uniqueCount < count)
		{
			seen.clear();
		}
		dst.reserve(static_cast<size_t>(count));
		for (int32 i = 0; i < count; ++i)
		{
			const auto* pair = (buffer.data() + 2 * static_cast<size_t>(i));
			if (uniqueCount <= i)
			{
				// Both IDs are live in this world. Collapse repeated contacts before the ID lookups.
				const auto [lo, hi] = std::minmax(pair[0].index1, pair[1].index1);
				const uint64 key = ((static_cast<uint64>(lo) << 32) | static_cast<uint32>(hi));
				if (not seen.insert(key).second)
				{
					continue;
				}
			}

			dst.push_back(P2BodyIDPair::Ordered(w.bodyID(pair[0]), w.bodyID(pair[1])));
		}
		return dst;
	}

	bool P2BodyRef::isTouching() const
	{
		return ContactQuery{ world(), m_id }.isTouching();
	}

	bool P2BodyRef::isTouching(const P2BodyID other) const
	{
		return ContactQuery{ world(), m_id }.isTouching(&other);
	}

	bool P2BodyRef::isTouching(const P2BodyRef& other) const
	{
		return isTouching(other.m_id);
	}

	bool P2BodyRef::isGrounded(const P2GroundFilter& filter) const
	{
		return ContactQuery{ world(), m_id }.findGround(filter);
	}

	Optional<P2GroundContact> P2BodyRef::getGroundContact(const P2GroundFilter& filter) const
	{
		return ContactQuery{ world(), m_id }.getGroundContact(filter);
	}

	Array<P2BodyID> P2BodyRef::getContactBodyIDs() const
	{
		Array<P2BodyID> result;
		getContactBodyIDs(result);
		return result;
	}

	std::span<const P2BodyID> P2BodyRef::getContactBodyIDs(Array<P2BodyID>& dst) const
	{
		ContactQuery{ world(), m_id }.getContactBodyIDs(dst);
		return dst;
	}

	bool P2ShapeRef::isTouching() const
	{
		return ContactQuery{ world(), m_id }.isTouching();
	}

	bool P2ShapeRef::isTouching(const P2BodyID other) const
	{
		return ContactQuery{ world(), m_id }.isTouching(&other);
	}

	bool P2ShapeRef::isTouching(const P2BodyRef& other) const
	{
		return isTouching(other.id());
	}

	bool P2ShapeRef::isGrounded(const P2GroundFilter& filter) const
	{
		return ContactQuery{ world(), m_id }.findGround(filter);
	}

	Optional<P2GroundContact> P2ShapeRef::getGroundContact(const P2GroundFilter& filter) const
	{
		return ContactQuery{ world(), m_id }.getGroundContact(filter);
	}

	Array<P2BodyID> P2ShapeRef::getContactBodyIDs() const
	{
		Array<P2BodyID> result;
		getContactBodyIDs(result);
		return result;
	}

	std::span<const P2BodyID> P2ShapeRef::getContactBodyIDs(Array<P2BodyID>& dst) const
	{
		ContactQuery{ world(), m_id }.getContactBodyIDs(dst);
		return dst;
	}
}
