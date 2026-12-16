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
# include <algorithm>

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

		[[nodiscard]]
		bool MayHaveChanged(const detail::P2WorldDetail& world, const P2ShapeID id) noexcept
		{
			// A few unrelated events need not invalidate every tracker. Cap the work per sensor.
			if (4 < (world.sensorBegins.size() + world.sensorEnds.size()))
			{
				return true;
			}
			const auto matches = [id](const P2SensorEvent& event) { return (event.sensor.shape == id); };
			return (std::any_of(world.sensorBegins.begin(), world.sensorBegins.end(), matches)
				|| std::any_of(world.sensorEnds.begin(), world.sensorEnds.end(), matches));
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
		// Only the most recent step's events are available. After a gap always read the snapshot.
		if ((w.updates == m_lastUpdate)
			|| ((w.updates == (m_lastUpdate + 1)) && (not MayHaveChanged(w, m_sensor.id()))))
		{
			m_lastUpdate = w.updates;
			return;
		}

		GetOverlapBodyIDs(w, w.shapes.data[detail::P2IDAccess::Index(m_sensor.id())], m_next);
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
