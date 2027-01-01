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
# include <variant>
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

		struct Pending
		{
			String text;
			bool newLine = false;
			bool cleared = false;
		};

		struct Message
		{
			String text;
			std::variant<TextLine, TextLayout> layout;
			int32 preparedWidth = 0;

			[[nodiscard]]
			bool prepare(const Font& font, int32 width);
		};

		// 書き込み側と共有するのは未処理の入力だけ。
		std::mutex m_mutex;

		Pending m_pending;

		std::unique_ptr<PrintFont> m_font;

		String m_input;

		Array<size_t> m_lineStarts;

		Array<Message> m_messages;

		bool m_newLine = true;

		size_t m_trimOnAppend = 0;

		double m_overflowAnimation = 0.0;

		void append(StringView s, bool newLine);

		void updateMessages(size_t maxLines, bool cleared);
	};
}
