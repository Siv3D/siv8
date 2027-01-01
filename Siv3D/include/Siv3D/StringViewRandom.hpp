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

/// @file StringViewRandom.hpp
/// @brief `StringView` の文字をランダムに選ぶ `choice()` と、順序を入れ替えた文字列を作る `shuffled()` を提供します。
/// @details `choice()` は `char32` の値を、`shuffled()` は元の文字列から独立した `String` を返します。
/// 乱数エンジンを省略すると、現在のスレッドの GetDefaultRNG() を使います。

# pragma once
# include "String.hpp"
# include "Shuffle.hpp"

# include "detail/StringViewRandom.ipp"
