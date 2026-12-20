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

# pragma once
# include <mutex>
# include <Siv3D/TextLayout.hpp>
# include "IPrint.hpp"
# include "PrintFont.hpp"

namespace s3d
{
	class CPrint final : public ISiv3DPrint
	{
	public:

		static constexpr int32 TextPadding = 12;

		CPrint();

		~CPrint() override;

		void init() override;

		void write(StringView s) override;

		void writeln(StringView s) override;

		void clear() override;

		void draw() override;

	private:

		struct Message
		{
			String text;
			TextLayout layout;
			bool dirty = true;
		};

		std::unique_ptr<PrintFont> m_font;

		std::mutex m_mutex;

		Array<Message> m_messages;

		bool m_newLine = true;

		int32 m_width = 0;

		double m_overflowAnimation = 0.0;

		void append(StringView s, bool newLine);
	};
}
