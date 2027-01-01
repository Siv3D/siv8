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

# include <Siv3D/BudouX.hpp>

# if !defined(SIV3D_DISABLE_BUDOUX) && __has_include("BudouXModel.hpp")
#	define SIV3D_HAS_BUDOUX_MODEL 1
#	include "BudouXModel.hpp"
#	include "TextBoundaryData.hpp"
# else
#	define SIV3D_HAS_BUDOUX_MODEL 0
# endif

namespace s3d::BudouX
{
# if SIV3D_HAS_BUDOUX_MODEL
	namespace
	{
		// BudouX 0.11.0 の parse_boundaries() に合わせる。改行時の書記素境界は別に判定する。
		[[nodiscard]]
		bool ContinuesCluster(const StringView text, const size_t i) noexcept
		{
			const char32 previous = text[i - 1];
			if (previous == BudouXModel::Invisible)
			{
				return false;
			}

			const char32 ch = text[i];
			if ((previous == U'\u200D') || (ch == U'\u200D'))
			{
				return true;
			}
			if (ch < U'\u0300')
			{
				return ((previous == U'\r') && (ch == U'\n'));
			}

			return (TextBoundaryData::IsMark(ch)
				|| (ch == U'\u200C') || (ch == U'\u0E33') || (ch == U'\u0EB3') || (ch == U'\uFF9E') || (ch == U'\uFF9F')
				|| ((U'\U0001F3FB' <= ch) && (ch <= U'\U0001F3FF'))
				|| ((U'\U000E0020' <= ch) && (ch <= U'\U000E007F')));
		}

		struct PhraseWindow
		{
			uint64 history = 0;

			// 現在の文字の位置を k とすると、k-2 ～ k+3 の各境界の得点を保持する。
			int32 scores[6]{};

			[[nodiscard]]
			int32 push(const char32 ch) noexcept
			{
				// モデルの全キーは U+0001 ～ U+FFFF の文字だけで構成される。
				// 対象外の文字も 1 位置分進め、前後の文字が誤って隣り合うのを防ぐ。
				const uint64 key = ((ch <= 0xFFFF) ? ch : 0);
				history = ((history << 16) | key);

				// 今の文字で終わる各特徴を 1 回だけ引き、対応するすべての境界に配る。
				if (const auto* uw = BudouXModel::Lookup1(key))
				{
					for (int32 j = 0; j < 6; ++j)
					{
						scores[5 - j] += uw[j];
					}
				}
				if (const auto* bw = BudouXModel::Lookup2(history & 0xFFFFFFFFull))
				{
					for (int32 j = 0; j < 3; ++j)
					{
						scores[3 - j] += bw[j];
					}
				}
				if (const auto* tw = BudouXModel::Lookup3(history & 0xFFFFFFFFFFFFull))
				{
					for (int32 j = 0; j < 4; ++j)
					{
						scores[3 - j] += tw[j];
					}
				}

				const int32 completed = scores[0];
				for (int32 j = 0; j < 5; ++j)
				{
					scores[j] = scores[j + 1];
				}
				scores[5] = 0;
				return completed;
			}
		};

		template <class Emit>
		void VisitBoundaries(const StringView text, const size_t begin, const size_t end, Emit emit)
		{
			if ((end - begin) < 2)
			{
				return;
			}

			// 2 文字先を読んだ時点で判定が確定する。先頭は候補に含まれないので 0 を候補なしに使う。
			const auto check = [&](const size_t pos, const int32 score)
			{
				if (pos && (BudouXModel::TotalScore < (2 * score)) && (not ContinuesCluster(text, pos)))
				{
					emit(pos);
				}
			};

			PhraseWindow window;
			size_t older = 0, newer = 0;
			bool hasPrevious = false;
			bool oddRI = false;
			for (size_t i = begin; i < end; ++i)
			{
				const char32 ch = text[i];
				if (ch == BudouXModel::Invisible)
				{
					oddRI = false;
					continue;
				}

				check(older, window.push(ch));
				older = newer;

				// 連続する地域指示記号は先頭から 2 つずつ組にする。
				const bool ri = ((U'\U0001F1E6' <= ch) && (ch <= U'\U0001F1FF'));
				newer = ((hasPrevious && (not (ri && oddRI))) ? i : 0);
				oddRI = (ri && (not oddRI));
				hasPrevious = true;
			}
			check(older, window.scores[0]);
			check(newer, window.scores[1]);
		}
	}
# endif

	////////////////////////////////////////////////////////////////
	//
	//	IsJapaneseModelAvailable
	//
	////////////////////////////////////////////////////////////////

	bool IsJapaneseModelAvailable() noexcept
	{
		return (SIV3D_HAS_BUDOUX_MODEL != 0);
	}

	////////////////////////////////////////////////////////////////
	//
	//	JapanesePhraseBoundaries
	//
	////////////////////////////////////////////////////////////////

	Array<size_t> JapanesePhraseBoundaries(const StringView text)
	{
		Array<size_t> result;
		JapanesePhraseBoundaries(text, result);
		return result;
	}

	void JapanesePhraseBoundaries(const StringView text, Array<size_t>& dst)
	{
		dst.clear();
	# if SIV3D_HAS_BUDOUX_MODEL
		VisitBoundaries(text, 0, text.size(), [&](const size_t pos) { dst.push_back(pos); });
	# else
		(void)text;
	# endif
	}

	////////////////////////////////////////////////////////////////
	//
	//	JapaneseLineBreaks
	//
	////////////////////////////////////////////////////////////////

	Array<LineBreak> JapaneseLineBreaks(const StringView text, const LineBreakMode mode, const std::span<const size_t> inlineObjects)
	{
		Array<LineBreak> result;
		JapaneseLineBreaks(text, result, mode, inlineObjects);
		return result;
	}

	void JapaneseLineBreaks(const StringView text, Array<LineBreak>& dst, const LineBreakMode mode, std::span<const size_t> inlineObjects)
	{
		Unicode::LineBreaks(text, dst, mode);

	# if SIV3D_HAS_BUDOUX_MODEL
		const auto prefer = [&](const size_t pos)
		{
			if (dst[pos] == LineBreak::Allowed)
			{
				dst[pos] = LineBreak::Preferred;
			}
		};

		// 強制改行と画像は文節の前後の文脈に含めない。原文の位置はそのまま使う。
		size_t begin = 0;
		for (size_t i = 0; i < text.size(); ++i)
		{
			if (dst[i + 1] == LineBreak::Mandatory)
			{
				const bool crlf = ((begin < i) && (text[i] == U'\n') && (text[i - 1] == U'\r'));
				VisitBoundaries(text, begin, (i - crlf), prefer);
				begin = (i + 1);
			}
			else if ((not inlineObjects.empty()) && (inlineObjects.front() == i))
			{
				VisitBoundaries(text, begin, i, prefer);
				begin = (i + 1);
				inlineObjects = inlineObjects.subspan(1);
			}
		}
		VisitBoundaries(text, begin, text.size(), prefer);
	# else
		(void)inlineObjects;
	# endif
	}
}
