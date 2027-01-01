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
# include <utility>
# include <tuple>
# include "Formatter.hpp"
# include "EscapedFormatter.hpp"
# include "SinCosResult.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	Formatter
	//
	////////////////////////////////////////////////////////////////

	/// @brief タプルを文字列に変換します。
	/// @tparam ...Ts タプルの要素の型
	/// @param formatData 文字列バッファ
	/// @param tuple タプル
	/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
	template <class... Ts>
	void Formatter(FormatData& formatData, const std::tuple<Ts...>& tuple);

	/// @brief ペアを文字列に変換します。
	/// @tparam First ペアの 1 つ目の要素の型
	/// @tparam Second ペアの 2 つ目の要素の型
	/// @param formatData 文字列バッファ
	/// @param pair ペア
	/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
	template <class First, class Second>
	void Formatter(FormatData& formatData, const std::pair<First, Second>& pair);

	/// @brief 文字列の分割結果を前半、後半の順で整形します。
	/// @param formatData 文字列バッファ
	/// @param result 分割結果
	void Formatter(FormatData& formatData, const String::SplitResult& result);

	/// @brief 文字列ビューの分割結果を前半、後半の順で整形します。
	/// @param formatData 文字列バッファ
	/// @param result 分割結果
	void Formatter(FormatData& formatData, const StringView::SplitResult& result);

	/// @brief 正弦、余弦の順で計算結果を整形します。
	/// @param formatData 文字列バッファ
	/// @param result 計算結果
	template <Concept::FloatingPoint Float>
	void Formatter(FormatData& formatData, const SinCosResult<Float>& result);
}

# include "detail/TupleFormatter.ipp"
