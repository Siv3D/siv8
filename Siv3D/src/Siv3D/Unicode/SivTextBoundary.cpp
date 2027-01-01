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

# include <Siv3D/Char.hpp>
# include <Siv3D/TextBoundary.hpp>
# include "TextBoundaryData.hpp"
# include "TextEmergencyBreak.hpp"

namespace s3d::Unicode
{
	namespace
	{
		using namespace TextBoundaryData;

		template <class T, class... Values>
		[[nodiscard]]
		constexpr bool Is(const T value, const Values... values) noexcept
		{
			return ((value == values) || ...);
		}

		// UAX #29. 結合列の先頭を探し直さず、直前までの並びを保持する。
		struct GraphemeState
		{
			GCB previous = GCB::Control;
			InCB indic = InCB::Other;
			bool pictographic = false;
			bool joinedPictographic = false;
			bool oddRI = false;

			[[nodiscard]]
			bool breaksBefore(const Properties current) const noexcept
			{
				const GCB next = current.gcb;
				if ((previous == GCB::CR) && (next == GCB::LF)) // GB3
				{
					return false;
				}
				if (Is(previous, GCB::Control, GCB::CR, GCB::LF) || Is(next, GCB::Control, GCB::CR, GCB::LF)) // GB4–5
				{
					return true;
				}

				// GB6–8
				if (((previous == GCB::L) && Is(next, GCB::L, GCB::V, GCB::LV, GCB::LVT))
					|| (Is(previous, GCB::LV, GCB::V) && Is(next, GCB::V, GCB::T))
					|| (Is(previous, GCB::LVT, GCB::T) && (next == GCB::T)))
				{
					return false;
				}

				return not (Is(next, GCB::Extend, GCB::ZWJ, GCB::SpacingMark) // GB9, GB9a
					|| (previous == GCB::Prepend) // GB9b
					|| ((indic == InCB::Linker) && (current.incb == InCB::Consonant)) // GB9c
					|| (joinedPictographic && current.extendedPictographic) // GB11
					|| (oddRI && (next == GCB::Regional_Indicator))); // GB12–13
			}

			[[nodiscard]]
			bool consume(const Properties current) noexcept
			{
				const bool boundary = breaksBefore(current);
				if (current.incb != InCB::Extend)
				{
					// 子音で始まる列だけが Linker を経て次の子音に接続する。
					if ((current.incb != InCB::Linker) || (indic != InCB::Other))
					{
						indic = current.incb;
					}
				}
				joinedPictographic = (pictographic && (current.gcb == GCB::ZWJ));
				pictographic = (current.extendedPictographic || (pictographic && (current.gcb == GCB::Extend)));
				oddRI = ((current.gcb == GCB::Regional_Indicator) && (not oddRI));
				previous = current.gcb;
				return boundary;
			}
		};

		// UAX #14. XX は LB1 で AL に解決済みなので、内部で原文の両端を表すために使う。
		constexpr Properties Edge{ .lb = LB::XX };

		[[nodiscard]]
		constexpr bool IsHardBreak(const LB lb) noexcept
		{
			return Is(lb, LB::BK, LB::CR, LB::LF, LB::NL);
		}

		[[nodiscard]]
		constexpr bool IsHangul(const LB lb) noexcept
		{
			return Is(lb, LB::JL, LB::JV, LB::JT, LB::H2, LB::H3);
		}

		[[nodiscard]]
		constexpr bool IsAksara(const LB lb, const char32 ch) noexcept
		{
			return (Is(lb, LB::AK, LB::AS) || (ch == U'\u25CC'));
		}

		// LB1 の CJ と日本語の調整。ほかの分類の解決はデータ生成時に行う。
		[[nodiscard]]
		Properties LineProperties(Properties p, const char32 ch, const LineBreakMode mode) noexcept
		{
			if (p.lb == LB::CJ)
			{
				// 強い禁則でも CJ の後の判定（例「コー％」の ％ の前）は変えない。
				p.lb = ((mode == LineBreakMode::Unicode) ? LB::NS : LB::ID);
			}
			else if (mode != LineBreakMode::Unicode)
			{
				if (ch == U'―') // 水平線を連続するダッシュとして扱う
				{
					p.lb = LB::B2;
				}
				else if ((U'\u3031' <= ch) && (ch <= U'\u3034')) // くの字点
				{
					p.lb = LB::NS;
				}
			}
			return p;
		}

		// LB9 で直前の文字と一体になる記号を飛ばす。引用符や数値など、先読みの必要な箇所だけで使う。
		[[nodiscard]]
		Properties LookAhead(const StringView text, size_t& pos, const LineBreakMode mode) noexcept
		{
			while (pos < text.size())
			{
				const char32 ch = text[pos++];
				const Properties p = Lookup(ch);
				if (not Is(p.lb, LB::CM, LB::ZWJ))
				{
					return LineProperties(p, ch, mode);
				}
			}
			return Edge;
		}

		struct LineContext
		{
			Properties previous = Edge;
			Properties left = Edge;
			LB nonSpace = LB::XX;
			bool openingQuote = false;
			bool number = false;
			bool closingNumber = false;
			bool oddRI = false;
			bool previousAksara = false;
			bool leftAksara = false;

			void push(const Properties p, const char32 ch) noexcept
			{
				if (p.lb != LB::SP)
				{
					nonSpace = p.lb;
					openingQuote = ((p.lb == LB::QU) && p.initialQuote
						&& (IsHardBreak(left.lb) || Is(left.lb, LB::XX, LB::OP, LB::QU, LB::GL, LB::SP, LB::ZW)));
				}
				closingNumber = (number && Is(p.lb, LB::CL, LB::CP));
				number = ((p.lb == LB::NU) || (number && Is(p.lb, LB::SY, LB::IS)));
				oddRI = ((p.lb == LB::RI) && (not oddRI));
				previousAksara = leftAksara;
				leftAksara = IsAksara(p.lb, ch);
				previous = left;
				left = p;
			}
		};

		// 左側は LB9–10 で結合列をまとめた状態。右側の先読みは最大 2 単位。
		[[nodiscard]]
		LineBreak BreakBefore(const LineContext& context, const Properties right, const StringView text,
			const size_t i, const LineBreakMode mode) noexcept
		{
			using enum LineBreak;
			const LB a = context.left.lb;
			const LB b = right.lb;
			const LB prev = context.previous.lb;
			const LB nonSpace = context.nonSpace;

			// LB23, LB25, LB28, LB31。英数字同士は続け、ID を含む組は直前の ZWJ（LB8a）だけを確認する。
			if (Is(a, LB::ID, LB::AL, LB::NU) && Is(b, LB::ID, LB::AL, LB::NU))
			{
				return (((a == LB::ID) || (b == LB::ID)) && (text[i - 1] != U'\u200D')) ? Allowed : Prohibited;
			}

			if ((a == LB::XX) || ((a == LB::CR) && (b == LB::LF))) // LB2, LB5
			{
				return Prohibited;
			}
			if (IsHardBreak(a)) // LB4–5
			{
				return Mandatory;
			}
			if (IsHardBreak(b) || Is(b, LB::SP, LB::ZW)) // LB6–7
			{
				return Prohibited;
			}
			if (nonSpace == LB::ZW) // LB8
			{
				return Allowed;
			}
			if ((text[i - 1] == U'\u200D') || Is(a, LB::WJ, LB::GL) || (b == LB::WJ)) // LB8a, LB11–12
			{
				return Prohibited;
			}
			if ((b == LB::GL) && (not Is(a, LB::SP, LB::BA, LB::HY, LB::HH))) // LB12a
			{
				return Prohibited;
			}

			// LB13–15a。開き括弧や開始引用符の後に空白が続いても改行しない。
			if (Is(b, LB::CL, LB::CP, LB::EX, LB::SY) || (nonSpace == LB::OP) || context.openingQuote)
			{
				return Prohibited;
			}

			size_t pos = (i + 1);
			const Properties afterQuote = ((b == LB::QU) ? LookAhead(text, pos, mode) : Edge);
			if ((b == LB::QU) && right.finalQuote && (IsHardBreak(afterQuote.lb) // LB15b
				|| Is(afterQuote.lb, LB::SP, LB::GL, LB::WJ, LB::CL, LB::QU, LB::CP, LB::EX, LB::IS, LB::SY, LB::ZW, LB::XX)))
			{
				return Prohibited;
			}
			if (b == LB::IS) // LB15c–d
			{
				return (((a == LB::SP) && (LookAhead(text, pos, mode).lb == LB::NU)) ? Allowed : Prohibited);
			}
			if (((b == LB::NS) && Is(nonSpace, LB::CL, LB::CP)) || ((b == LB::B2) && (nonSpace == LB::B2))) // LB16–17
			{
				return Prohibited;
			}
			if (a == LB::SP) // LB18
			{
				return Allowed;
			}

			// LB19–19a
			if (((b == LB::QU) && (not (right.initialQuote && context.left.eastAsian && afterQuote.eastAsian)))
				|| ((a == LB::QU) && (not (context.left.finalQuote && context.previous.eastAsian && right.eastAsian))))
			{
				return Prohibited;
			}
			if (Is(LB::CB, a, b)) // LB20
			{
				return Allowed;
			}

			const bool leftLetter = Is(a, LB::AL, LB::HL);
			const bool rightLetter = Is(b, LB::AL, LB::HL);
			if (Is(a, LB::HY, LB::HH)) // LB20a, LB21a
			{
				if ((rightLetter && (IsHardBreak(prev) || Is(prev, LB::XX, LB::SP, LB::ZW, LB::CB, LB::GL)))
					|| ((prev == LB::HL) && (b != LB::HL)))
				{
					return Prohibited;
				}
			}
			if (Is(b, LB::BA, LB::HH, LB::HY, LB::NS, LB::Inseparable) || (a == LB::BB)
				|| ((a == LB::SY) && (b == LB::HL))) // LB21–22
			{
				return Prohibited;
			}

			const bool leftAffix = Is(a, LB::PR, LB::PO);
			const bool rightAffix = Is(b, LB::PR, LB::PO);
			if ((leftLetter && ((b == LB::NU) || rightAffix)) || (rightLetter && ((a == LB::NU) || leftAffix))
				|| ((a == LB::PR) && Is(b, LB::ID, LB::EB, LB::EM))
				|| ((b == LB::PO) && Is(a, LB::ID, LB::EB, LB::EM))) // LB23–24
			{
				return Prohibited;
			}

			// LB25。数値の区切り記号列を逆向きに走査しない。
			if ((rightAffix && (context.number || context.closingNumber))
				|| ((b == LB::NU) && (leftAffix || context.number || Is(a, LB::HY, LB::IS))))
			{
				return Prohibited;
			}
			if (leftAffix && (b == LB::OP))
			{
				const LB next = LookAhead(text, pos, mode).lb;
				if ((next == LB::NU) || ((next == LB::IS) && (LookAhead(text, pos, mode).lb == LB::NU)))
				{
					return Prohibited;
				}
			}

			if (((a == LB::JL) && Is(b, LB::JL, LB::JV, LB::H2, LB::H3))
				|| (Is(a, LB::JV, LB::H2) && Is(b, LB::JV, LB::JT))
				|| (Is(a, LB::JT, LB::H3) && (b == LB::JT))
				|| (IsHangul(a) && (b == LB::PO)) || ((a == LB::PR) && IsHangul(b))) // LB26–27
			{
				return Prohibited;
			}

			if (leftLetter && rightLetter) // LB28
			{
				return Prohibited;
			}
			const bool rightAksara = IsAksara(b, text[i]);
			if (((a == LB::AP) && rightAksara) || (context.leftAksara && Is(b, LB::VF, LB::VI))
				|| (context.previousAksara && (a == LB::VI) && rightAksara && (b != LB::AS))
				|| (context.leftAksara && rightAksara && (LookAhead(text, pos, mode).lb == LB::VF))) // LB28a
			{
				return Prohibited;
			}
			if (((a == LB::IS) && rightLetter)
				|| ((leftLetter || (a == LB::NU)) && (b == LB::OP) && (not right.eastAsian))
				|| ((a == LB::CP) && (not context.left.eastAsian) && (rightLetter || (b == LB::NU)))) // LB29–30
			{
				return Prohibited;
			}
			if ((context.oddRI && (b == LB::RI))
				|| ((b == LB::EM) && ((a == LB::EB) || (context.left.extendedPictographic && context.left.unassigned)))) // LB30a–b
			{
				return Prohibited;
			}
			return Allowed; // LB31
		}

		// 明示改行は常に優先。空白や埋め込みオブジェクトの後でも行頭禁則を守る。
		[[nodiscard]]
		bool ProhibitJapaneseBreak(const Properties right) noexcept
		{
			return Is(right.lb, LB::CL, LB::CP, LB::EX, LB::NS, LB::Inseparable)
				|| ((right.lb == LB::QU) && right.finalQuote);
		}

		[[nodiscard]]
		bool IsWordBase(const char32 ch, const LineBreakMode mode) noexcept
		{
			if (IsAscii(ch))
			{
				return IsAlnum(ch);
			}

			const Properties p = LineProperties(Lookup(ch), ch, mode);
			if (p.lb == LB::NU)
			{
				// 数字に付く書式制御文字とアラビア語の小数点・桁区切りは除く。
				return ((p.gcb == GCB::Other) && (not Is(ch, U'\u066B', U'\u066C')));
			}

			// AL は記号も含むため、Latin-1 とラテン拡張 A・B・追加の文字に限る。
			return (p.lb == LB::HL) || ((p.lb == LB::AL)
				&& (((U'\u00C0' <= ch) && (ch <= U'\u024F') && (not Is(ch, U'×', U'÷')))
					|| ((U'\u1E00' <= ch) && (ch <= U'\u1EFF'))));
		}
	}

	bool CanBreakWord(const StringView text, const size_t pos, const LineBreakMode mode) noexcept
	{
		// 左側の結合記号だけを飛ばし、ZWJ や GL・WJ をまたいで基底文字を探さない。
		size_t left = pos;
		while (left && IsMark(text[left - 1]) && (Lookup(text[left - 1]).lb == LB::CM))
		{
			--left;
		}
		return (left && IsWordBase(text[left - 1], mode) && IsWordBase(text[pos], mode));
	}

	////////////////////////////////////////////////////////////////
	//
	//	GraphemeRanges
	//
	////////////////////////////////////////////////////////////////

	Array<TextRange> GraphemeRanges(const StringView text)
	{
		Array<TextRange> result;
		GraphemeRanges(text, result);
		return result;
	}

	void GraphemeRanges(const StringView text, Array<TextRange>& dst)
	{
		dst.clear();
		if (text.isEmpty())
		{
			return;
		}

		dst.reserve(text.size());
		GraphemeState state;
		size_t begin = 0;
		for (size_t i = 0; i < text.size(); ++i)
		{
			if (state.consume(Lookup(text[i])) && i)
			{
				dst.push_back({ begin, i });
				begin = i;
			}
		}
		dst.push_back({ begin, text.size() });
	}

	////////////////////////////////////////////////////////////////
	//
	//	LineBreaks
	//
	////////////////////////////////////////////////////////////////

	Array<LineBreak> LineBreaks(const StringView text, const LineBreakMode mode)
	{
		Array<LineBreak> result;
		LineBreaks(text, result, mode);
		return result;
	}

	void LineBreaks(const StringView text, Array<LineBreak>& dst, const LineBreakMode mode)
	{
		dst.resize(text.size() + 1);
		LineContext context;
		GraphemeState grapheme;
		for (size_t i = 0; i < text.size(); ++i)
		{
			const char32 ch = text[i];
			const Properties raw = Lookup(ch);
			const bool boundary = ((mode == LineBreakMode::Unicode) || grapheme.consume(raw));
			Properties p = LineProperties(raw, ch, mode);
			if (Is(p.lb, LB::CM, LB::ZWJ))
			{
				if ((not IsHardBreak(context.left.lb)) && (not Is(context.left.lb, LB::XX, LB::SP, LB::ZW)))
				{
					dst[i] = LineBreak::Prohibited; // LB9
					continue;
				}
				p = Lookup(U'A'); // LB10
			}

			LineBreak result = BreakBefore(context, p, text, i, mode);
			if ((mode != LineBreakMode::Unicode) && (result == LineBreak::Allowed)
				&& ((not boundary) || ProhibitJapaneseBreak(p)
					|| ((mode == LineBreakMode::JapaneseStrict) && (raw.lb == LB::CJ))))
			{
				result = LineBreak::Prohibited;
			}
			dst[i] = result;
			context.push(p, ch);
		}
		dst[text.size()] = (IsHardBreak(context.left.lb) ? LineBreak::Mandatory : LineBreak::EndOfText); // LB3–5
	}
}
