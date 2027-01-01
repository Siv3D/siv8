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

namespace s3d
{
	namespace
	{
		// Read one sensor child at a time. The visitor may have been destroyed since the last step.
		template <class F>
		bool VisitOverlaps(detail::P2WorldDetail& world, const detail::P2ShapeSlot& sensor, const F& visit)
		{
			if (not sensor.isSensor)
			{
				return false;
			}

			auto& buffer = world.overlapScratch;
			for (const auto child : world.children(sensor))
			{
				const int32 capacity = b2Shape_GetSensorCapacity(child);
				if (capacity == 0)
				{
					continue;
				}
				if (buffer.size() < static_cast<size_t>(capacity))
				{
					buffer.resize(static_cast<size_t>(capacity));
				}

				const int32 count = b2Shape_GetSensorData(child, buffer.data(), capacity);
				for (int32 i = 0; i < count; ++i)
				{
					if (visit(world.info(buffer[i])))
					{
						return true;
					}
				}
			}
			return false;
		}

		void GetOverlapBodyIDs(detail::P2WorldDetail& world, const detail::P2ShapeSlot& sensor, Array<P2BodyID>& dst)
		{
			dst.clear();
			bool needsSort = false;
			VisitOverlaps(world, sensor, [&](const P2ShapeInfo& visitor)
			{
				const auto id = visitor.body;
				if (not dst.isEmpty())
				{
					if (dst.back() == id)
					{
						return false;
					}
					needsSort |= (id.localID() < dst.back().localID());
				}
				dst.push_back(id);
				return false;
			});

			// Shape allocation order often matches body creation order for a single sensor child.
			if (needsSort)
			{
				dst.sort_by([](const P2BodyID a, const P2BodyID b) { return (a.localID() < b.localID()); }).unique_consecutive();
			}
		}
	}

	Array<P2ShapeInfo> P2ShapeRef::getOverlaps() const
	{
		Array<P2ShapeInfo> result;
		getOverlaps(result);
		return result;
	}

	std::span<const P2ShapeInfo> P2ShapeRef::getOverlaps(Array<P2ShapeInfo>& dst) const
	{
		auto& w = world();
		const auto& part = w.part(m_id);
		dst.clear();
		VisitOverlaps(w, part, [&](const P2ShapeInfo& visitor)
		{
			dst.push_back(visitor);
			return false;
		});
		return dst;
	}

	bool P2ShapeRef::isOverlapping() const
	{
		const auto& w = world();
		const auto& part = w.part(m_id);
		if (part.isSensor)
		{
			for (const auto child : w.children(part))
			{
				if (b2Shape_GetSensorCapacity(child) != 0)
				{
					return true;
				}
			}
		}
		return false;
	}

	bool P2ShapeRef::isOverlapping(const P2BodyID other) const
	{
		auto& w = world();
		const auto& part = w.part(m_id);
		if ((not part.isSensor) || (other.worldID() != w.epoch))
		{
			return false;
		}
		if (w.valid(other))
		{
			const auto children = w.children(part);
			const auto body = w.bodies.data[detail::P2IDAccess::Index(other)].handle;
			return s3d_P2SensorOverlapsBody(children.data(), children.size(), body);
		}

		// A destroyed visitor's ID is still available until the next step.
		return VisitOverlaps(w, part, [other](const P2ShapeInfo& visitor)
		{
			return (visitor.body == other);
		});
	}

	bool P2ShapeRef::isOverlapping(const P2BodyRef& other) const
	{
		return isOverlapping(other.id());
	}

	Array<P2BodyID> P2ShapeRef::getOverlapBodyIDs() const
	{
		Array<P2BodyID> result;
		getOverlapBodyIDs(result);
		return result;
	}

	std::span<const P2BodyID> P2ShapeRef::getOverlapBodyIDs(Array<P2BodyID>& dst) const
	{
		auto& w = world();
		GetOverlapBodyIDs(w, w.part(m_id), dst);
		return dst;
	}

	P2SensorTracker::P2SensorTracker(const P2ShapeRef& sensor)
		: m_sensor{ sensor }
	{
		auto& w = sensor.world();
		const auto& part = w.part(sensor.id());
		if (not part.isSensor)
		{
			throw Error{ "P2SensorTracker: expected a sensor shape." };
		}
		GetOverlapBodyIDs(w, part, m_current);
		m_lastUpdate = w.updates;
	}

	void P2SensorTracker::update()
	{
		m_entered.clear();
		m_exited.clear();
		if (not m_sensor.isValid())
		{
			m_current.swap(m_exited);
			return;
		}

		auto& w = m_sensor.world();
		const auto& part = w.shapes.data[detail::P2IDAccess::Index(m_sensor.id())];
		// Compare the low bits only on consecutive steps. A match after wraparound just causes an extra read.
		if ((w.updates == m_lastUpdate)
			|| ((w.updates == (m_lastUpdate + 1)) && (part.lastSensorEventStep != static_cast<uint32>(w.updates))))
		{
			m_lastUpdate = w.updates;
			return;
		}

		GetOverlapBodyIDs(w, part, m_next);
		size_t i = 0, j = 0;
		while ((i < m_current.size()) && (j < m_next.size()))
		{
			if (m_current[i] == m_next[j])
			{
				++i;
				++j;
			}
			else if (m_current[i].localID() < m_next[j].localID())
			{
				m_exited.push_back(m_current[i++]);
			}
			else
			{
				m_entered.push_back(m_next[j++]);
			}
		}
		while (i < m_current.size())
		{
			m_exited.push_back(m_current[i++]);
		}
		while (j < m_next.size())
		{
			m_entered.push_back(m_next[j++]);
		}

		m_current.swap(m_next);
		m_lastUpdate = w.updates;
	}
}
