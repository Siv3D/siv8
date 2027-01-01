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
# include <utility>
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
		constexpr int32 PrintFontSize = 18;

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

		if (m_font)
		{
			return;
		}

		m_font = std::make_unique<PrintFont>();
		m_font->textFont = Font{ FontMethod::MSDF, PrintFontSize, Typeface::CJK_Regular_JP };

		if (Font::IsAvailable(Typeface::ColorEmoji))
		{
			m_font->textFont.addFallback(Font{ PrintFontSize, Typeface::ColorEmoji });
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
		if (m_pending.newLine)
		{
			// writeln は次の出力が来たときだけ区切る。直前の本文末の CR と区別するため CRLF を使う。
			m_pending.text.append(U"\r\n");
		}
		m_pending.text.append(s);
		m_pending.newLine = newLine;
	}

	////////////////////////////////////////////////////////////////
	//
	//	clear
	//
	////////////////////////////////////////////////////////////////

	void CPrint::clear()
	{
		std::lock_guard lock{ m_mutex };
		m_pending.text.clear();
		m_pending.newLine = false;
		m_pending.cleared = true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	updateMessages
	//
	////////////////////////////////////////////////////////////////

	void CPrint::updateMessages(const size_t maxLines, const bool cleared)
	{
		// 各メッセージは最低 1 行を使う。末尾から表示候補の行頭だけを集める。
		const StringView input = m_input;
		m_lineStarts.clear();
		size_t end = input.size();
		while (m_lineStarts.size() < maxLines)
		{
			const size_t lf = input.substr(0, end).rfind(U'\n');
			if (lf == StringView::npos)
			{
				m_lineStarts.push_back(0);
				break;
			}
			m_lineStarts.push_back(lf + 1);
			end = lf;
		}

		// Clear 後も、同じ位置に同じ本文が再掲されれば配置を再利用する。
		const bool replace = (cleared || (m_lineStarts.back() != 0));
		const bool join = ((not replace) && (not m_newLine));
		const size_t first = (replace ? 0 : (m_messages.size() - join));
		m_messages.resize(first + m_lineStarts.size());

		for (size_t i = 0; i < m_lineStarts.size(); ++i)
		{
			const size_t index = (m_lineStarts.size() - 1 - i);
			const size_t begin = m_lineStarts[index];
			const size_t stop = (index ? (m_lineStarts[index - 1] - 1) : input.size());
			StringView part = input.substr(begin, (stop - begin));
			auto& message = m_messages[first + i];
			if ((i == 0) && join)
			{
				if (m_trimOnAppend)
				{
					message.text = message.text.substr(m_trimOnAppend);
				}
				message.text.append(part);
				// CR と LF が異なるフレームに届く場合も 1 回の改行にする。
				if (index && message.text.ends_with(U'\r'))
				{
					message.text.pop_back();
				}
			}
			else
			{
				if (index && part.ends_with(U'\r'))
				{
					part.remove_suffix(1);
				}
				if (message.text == part)
				{
					continue;
				}
				message.text = part;
			}
			message.preparedWidth = 0;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	Message::prepare
	//
	////////////////////////////////////////////////////////////////

	bool CPrint::Message::prepare(const Font& font, const int32 width)
	{
		if (preparedWidth == width)
		{
			return true;
		}

		if (preparedWidth)
		{
			if (auto* paragraph = std::get_if<TextLayout>(&layout))
			{
				const bool success = paragraph->setWidthLimit(width);
				preparedWidth = (success ? width : 0);
				return success;
			}
			if (std::get<TextLine>(layout).width() <= width)
			{
				preparedWidth = width;
				return true;
			}
		}
		else if (text.size() <= static_cast<size_t>(width / PrintFontSize))
		{
			// 長文の二重形成を避ける目安。実際に収まるかはタブや代替書体も含めた幅で判定する。
			const auto& line = layout.emplace<TextLine>(font, text);
			if (line && (line.width() <= width))
			{
				preparedWidth = width;
				return true;
			}
		}

		const auto& paragraph = layout.emplace<TextLayout>(font, text,
			TextLayoutOptions{ .width = static_cast<double>(width), .overflow = TextOverflow::Allow });
		preparedWidth = (paragraph ? width : 0);
		return static_cast<bool>(paragraph);
	}

	////////////////////////////////////////////////////////////////
	//
	//	draw
	//
	////////////////////////////////////////////////////////////////

	void CPrint::draw()
	{
		if ((not m_font) || (not m_font->textFont))
		{
			return;
		}

		bool cleared, newLine;
		{
			std::lock_guard lock{ m_mutex };
			m_input.swap(m_pending.text);
			cleared = std::exchange(m_pending.cleared, false);
			newLine = std::exchange(m_pending.newLine, false);
		}

		if (cleared)
		{
			m_overflowAnimation = 0.0;
			m_newLine = true;
			if (m_input.isEmpty())
			{
				m_messages.clear();
			}
		}
		if (m_input.isEmpty() && m_messages.isEmpty())
		{
			return;
		}

		const auto& font = m_font->textFont;
		const double fontHeight = font.height();
		const Size scene = Scene::Size();
		const int32 width = Max((scene.x - 2 * TextPadding), 40);
		const double available = Max(static_cast<double>(scene.y - TextPadding), fontHeight);
		if (m_input)
		{
			updateMessages(static_cast<size_t>(available / fontHeight), cleared);
			m_input.clear();
			m_newLine = newLine;
		}

		m_trimOnAppend = 0;
		double height = 0;
		size_t first = m_messages.size();
		size_t skip = 0;

		// 新しいメッセージから順に、表示に必要な分だけ配置する。
		while (first && ((height + fontHeight) <= available))
		{
			auto& message = m_messages[first - 1];
			if (not message.prepare(font, width))
			{
				return;
			}

			if (const auto* line = std::get_if<TextLine>(&message.layout))
			{
				if ((available < (height + line->height())) && (first != m_messages.size()))
				{
					break;
				}
				height += line->height();
				--first;
				continue;
			}

			const auto& layout = std::get<TextLayout>(message.layout);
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
			// 折り返しで隠れた部分が過半数になったら、次の追記時に直前の 1 行を残して切り詰める。
			if ((first == m_messages.size()) && (not m_newLine) && (start > (lines.size() / 2)))
			{
				m_trimOnAppend = lines[start - 1].source.begin;
			}
			skip = start;
			height += (layout.height() - LineTop(lines[start]));
			--first;
			break;
		}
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
			if (const auto* line = std::get_if<TextLine>(&message.layout))
			{
				if (line->runs())
				{
					const Vec2 baseline{ pos.x, (pos.y + line->ascender()) };
					SIV3D_ENGINE(Font)->drawTextLines(line->runs(), line->glyphs(), {}, baseline, Palette::White, { .msdfShader = &m_font->ps });
				}
				pos.y += line->height();
				continue;
			}
			const auto& layout = std::get<TextLayout>(message.layout);
			const auto lines = std::span{ layout.lines() }.subspan(skip);
			if (skip)
			{
				pos.y -= LineTop(lines.front());
				skip = 0;
			}
			if (layout.runs())
			{
				SIV3D_ENGINE(Font)->drawTextLines(layout.runs(), layout.glyphs(), lines, pos, Palette::White, { .msdfShader = &m_font->ps });
			}
			pos.y += layout.height();
		}
	}
}
