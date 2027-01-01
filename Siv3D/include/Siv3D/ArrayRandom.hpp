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

/// @file ArrayRandom.hpp
/// @brief `Array` の要素をランダムに選ぶ `choice()` と、順序を入れ替える `shuffle()`、`shuffled()` を提供します。
/// @details `choice(n)` は異なる位置から最大 n 個を選び、元の順序で返します。
/// 抽出順もランダムにするには `array.choice(n).shuffle()` を使います。
/// 乱数エンジンを省略すると、現在のスレッドの GetDefaultRNG() を使います。

# pragma once
# include "Array.hpp"
# include "Shuffle.hpp"

# include "detail/ArrayRandom.ipp"
