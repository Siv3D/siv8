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

# include "CPrint.hpp"
# include <span>
# include <Siv3D/Interpolation.hpp>
# include <Siv3D/Palette.hpp>
# include <Siv3D/Scene.hpp>
# include <Siv3D/ScopedRenderStates2D.hpp>
# include <Siv3D/Utility.hpp>
# include <Siv3D/Font/IFont.hpp>
# include <Siv3D/EngineShader/IEngineShader.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/EngineLog.hpp>

namespace s3d
{
	namespace
	{
		[[nodiscard]]
		double LineTop(const TextLayoutLine& line) noexcept
		{
			return (line.baseline.y - line.ascender);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	CPrint::CPrint() {}

	////////////////////////////////////////////////////////////////
	//
	//	(destructor)
	//
	////////////////////////////////////////////////////////////////

	CPrint::~CPrint()
	{
		LOG_SCOPED_DEBUG("CPrint::~CPrint()");
	}

	////////////////////////////////////////////////////////////////
	//
	//	init
	//
	////////////////////////////////////////////////////////////////

	void CPrint::init()
	{
		LOG_SCOPED_DEBUG("CPrint::init()");

		std::lock_guard lock{ m_mutex };
		if (m_font)
		{
			return;
		}

		m_font = std::make_unique<PrintFont>();
		m_font->textFont = Font{ FontMethod::MSDF, 18, Typeface::CJK_Regular_JP };

		if (Font::IsAvailable(Typeface::ColorEmoji))
		{
			m_font->textFont.addFallback(Font{ 18, Typeface::ColorEmoji });
		}

		m_font->ps = SIV3D_ENGINE(EngineShader)->getPS(EnginePS::FontPrint);
	}

	////////////////////////////////////////////////////////////////
	//
	//	write / writeln
	//
	////////////////////////////////////////////////////////////////

	void CPrint::write(const StringView s)
	{
		append(s, false);
	}

	void CPrint::writeln(const StringView s)
	{
		append(s, true);
	}

	void CPrint::append(const StringView s, const bool newLine)
	{
		if (s.isEmpty())
		{
			return;
		}

		std::lock_guard lock{ m_mutex };
		size_t begin = 0;
		for (;;)
		{
			if (m_newLine || m_messages.isEmpty())
			{
				m_messages.emplace_back();
			}

			const size_t end = s.find(U'\n', begin);
			auto& message = m_messages.back();
			const StringView part = s.substr(begin, (end - begin));
			if (part)
			{
				message.text.append(part);
				message.dirty = true;
			}
			if (end == StringView::npos)
			{
				m_newLine = newLine;
				break;
			}

			// 2 回の write にまたがる CRLF も 1 回の改行として扱う。
			if (message.text.ends_with(U'\r'))
			{
				message.text.pop_back();
				message.dirty = true;
			}
			m_newLine = true;
			begin = (end + 1);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	clear
	//
	////////////////////////////////////////////////////////////////

	void CPrint::clear()
	{
		std::lock_guard lock{ m_mutex };

		m_messages.clear();
		m_newLine = true;
		m_width = 0;
		m_overflowAnimation = 0.0;
	}

	////////////////////////////////////////////////////////////////
	//
	//	draw
	//
	////////////////////////////////////////////////////////////////

	void CPrint::draw()
	{
		std::lock_guard lock{ m_mutex };
		if (m_messages.isEmpty() || (not m_font) || (not m_font->textFont))
		{
			return;
		}

		const auto& font = m_font->textFont;
		const double fontHeight = font.height();
		const Size scene = Scene::Size();
		const int32 width = Max((scene.x - 2 * TextPadding), 40);
		const double available = Max(static_cast<double>(scene.y - TextPadding), fontHeight);
		double height = 0;
		size_t first = m_messages.size();
		size_t skip = 0;

		// 新しいメッセージから順に、表示に必要な分だけ配置する。
		while (first && ((height + fontHeight) <= available))
		{
			auto& message = m_messages[first - 1];
			auto& layout = message.layout;
			if (message.dirty)
			{
				layout = TextLayout{ font, message.text, { .width = static_cast<double>(width), .overflow = TextOverflow::Allow } };
				if (not layout)
				{
					return;
				}
				message.dirty = false;
			}
			else if ((width != m_width) && (not layout.setWidthLimit(width)))
			{
				message.dirty = true;
				return;
			}

			if ((height + layout.height()) <= available)
			{
				height += layout.height();
				--first;
				continue;
			}

			// 長いメッセージの末尾を残す。最新の 1 行だけはシーンが小さくても表示する。
			const auto& lines = layout.lines();
			size_t start = lines.size();
			while (start && ((height + layout.height() - LineTop(lines[start - 1])) <= available))
			{
				--start;
			}
			if (start == lines.size())
			{
				if (first != m_messages.size())
				{
					break;
				}
				--start;
			}
			skip = start;
			height += (layout.height() - LineTop(lines[start]));
			--first;
			break;
		}
		m_width = width;
		if (first)
		{
			m_messages.pop_front_N(first);
		}

		// 画面が埋まったときだけ、上余白の範囲で表示位置を引き上げる。
		const double offset = Clamp((height + 2 * TextPadding - scene.y), 0.0, static_cast<double>(TextPadding));
		m_overflowAnimation = Math::MoveTowards(m_overflowAnimation, offset, (Scene::DeltaTime() * 15 * fontHeight));
		Vec2 pos{ TextPadding, Min((TextPadding - m_overflowAnimation), Max(0.0, (scene.y - height))) };

		const ScopedRenderStates2D states{ BlendState::Default2D, RasterizerState::Default2D, SamplerState::Default2D };
		for (const auto& message : m_messages)
		{
			const auto& layout = message.layout;
			const auto lines = std::span{ layout.lines() }.subspan(skip);
			if (skip)
			{
				pos.y -= LineTop(lines.front());
				skip = 0;
			}
			if (layout.runs())
			{
				SIV3D_ENGINE(Font)->drawTextLines(layout.runs(), layout.glyphs(), lines, pos, Palette::White, &m_font->ps);
			}
			pos.y += layout.height();
		}
	}
}
