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

# include <Siv3D/ImageContours.hpp>
# include "ImageProcessingCommon.hpp"

namespace s3d::ImageProcessing
{
	namespace
	{
		using detail::ImageProcessing::ReadChannel;

		// Every closed walk contains at least one eastbound (top) edge.
		// One bit per pixel suffices to avoid tracing the same walk twice.
		void TraceContour(const ImageView src, const uint8 threshold, const ImageChannel channel,
			Array<uint64>& visited, const Point start, LineString& ring)
		{
			constexpr Point Step[] = { { 1, 0 }, { 0, 1 }, { -1, 0 }, { 0, -1 } };
			constexpr Point Corner[] = { { 0, 0 }, { 1, 0 }, { 1, 1 }, { 0, 1 } };
			const auto inside = [&](const Point p)
			{
				return ((0 <= p.x) && (p.x < src.width()) && (0 <= p.y) && (p.y < src.height())
					&& (threshold <= ReadChannel(src[p], channel)));
			};

			ring.clear();
			ring.reserve(4);
			Point pixel = start;
			int32 direction = 0;
			bool turn = true;
			do
			{
				if (direction == 0)
				{
					const uint32 i = (pixel.y * src.width() + pixel.x);
					visited[i / 64] |= (uint64{ 1 } << (i % 64));
				}
				if (turn)
				{
					ring.emplace_back(pixel + Corner[direction]);
				}

				// Keep foreground on our right. A right turn takes priority
				// at a vertex shared by two diagonally adjacent pixels.
				const Point ahead = (pixel + Step[direction]);
				turn = true;
				if (not inside(ahead))
				{
					direction = ((direction + 1) & 3);
				}
				else
				{
					const int32 left = ((direction + 3) & 3);
					const Point diagonal = (ahead + Step[left]);
					if (inside(diagonal))
					{
						pixel = diagonal;
						direction = left;
					}
					else
					{
						pixel = ahead;
						turn = false;
					}
				}
			} while ((pixel != start) || (direction != 0));
		}
	}

	Array<LineString> FindContours(const ImageView src, const uint8 threshold, const ImageChannel channel)
	{
		Array<LineString> result;
		FindContours(src, result, threshold, channel);
		return result;
	}

	void FindContours(const ImageView src, Array<LineString>& dst, const uint8 threshold, const ImageChannel channel)
	{
		Array<uint64> visited(((src.pixelCount() + 63) / 64), 0);
		size_t count = 0;
		for (int32 y = 0; y < src.height(); ++y)
		{
			const Color* row = src[y];
			const Color* above = (y ? src[y - 1] : nullptr);
			for (int32 x = 0; x < src.width(); ++x)
			{
				if ((ReadChannel(row[x], channel) < threshold)
					|| (above && (threshold <= ReadChannel(above[x], channel))))
				{
					continue;
				}

				const uint32 i = (y * src.width() + x);
				if (visited[i / 64] & (uint64{ 1 } << (i % 64)))
				{
					continue;
				}

				if (count == dst.size())
				{
					dst.emplace_back();
				}
				TraceContour(src, threshold, channel, visited, Point{ x, y }, dst[count++]);
			}
		}
		dst.resize(count);
	}
}
