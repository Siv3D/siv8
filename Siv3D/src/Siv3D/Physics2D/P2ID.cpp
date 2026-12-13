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

# include <Siv3D/Physics2D/P2ID.hpp>
# include <Siv3D/Formatter.hpp>
# include <initializer_list>

namespace s3d
{
	namespace
	{
		void AppendID(FormatData& formatData, const char32 kind, const uint64 world, const std::initializer_list<uint32> fields)
		{
			formatData.string.push_back(kind);
			Formatter(formatData, world);
			for (const uint32 field : fields)
			{
				formatData.string.push_back(U':');
				Formatter(formatData, field);
			}
		}
	}

	void Formatter(FormatData& formatData, const P2BodyID& id)
	{
		AppendID(formatData, U'B', id.world, { id.index, id.generation });
	}

	void Formatter(FormatData& formatData, const P2ShapeID& id)
	{
		AppendID(formatData, U'S', id.world, { id.index, id.generation });
	}

	void Formatter(FormatData& formatData, const P2JointID& id)
	{
		AppendID(formatData, U'J', id.world, { id.index, id.generation });
	}

	void Formatter(FormatData& formatData, const P2ContactID& id)
	{
		AppendID(formatData, U'C', id.m_world, { id.m_values[0], id.m_values[1], id.m_values[2] });
	}
}
