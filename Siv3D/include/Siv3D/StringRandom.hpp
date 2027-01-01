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

/// @file StringRandom.hpp
/// @brief `String` の文字をランダムに選ぶ `choice()` と、順序を入れ替える `shuffle()`、`shuffled()` を提供します。
/// @details いずれも `char32` 単位で処理するため、濁点や複数のコードポイントからなる絵文字の一部が分かれることがあります。
/// 乱数エンジンを省略すると、現在のスレッドの GetDefaultRNG() を使います。

# pragma once
# include "String.hpp"
# include "Shuffle.hpp"

# include "detail/StringRandom.ipp"
