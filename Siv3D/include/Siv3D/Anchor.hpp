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
# include "StringView.hpp"

namespace s3d
{
	struct FormatData;

	////////////////////////////////////////////////////////////////
	//
	//	Anchor
	//
	////////////////////////////////////////////////////////////////

	/// @brief 上・中央・下と左・中央・右を組み合わせた 9 通りの基準位置です。
	/// @remark 例えば `RectF{ Anchor::TopRight, 300, 40, 80, 20 }` は右上を (300, 40) に合わせるので、左上は (220, 40) になります。
	class Anchor
	{
	private:

		static constexpr uint8 VTop = 0b100'000;
		static constexpr uint8 VMiddle = 0b010'000;
		static constexpr uint8 VBottom = 0b001'000;
		static constexpr uint8 HLeft = 0b000'100;
		static constexpr uint8 HCenter = 0b000'010;
		static constexpr uint8 HRight = 0b000'001;

	public:

		/// @brief `Anchor::TopLeft` など、9 個のアンカー定数の型です。
		/// @remark 位置を判定するには `constexpr Anchor a = Anchor::TopRight;` のように `Anchor` 型で受け取ります。
		struct Name
		{
			uint8 value;
		};

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 中央（`Anchor::Center`）を基準位置にします。
		[[nodiscard]]
		Anchor() = default;

		/// @brief アンカー定数から基準位置を設定します。
		/// @param name `Anchor::TopLeft` などの 9 個の定数のいずれか
		[[nodiscard]]
		constexpr Anchor(Name name) noexcept;

		/// @brief アンカー定数の名前から基準位置を設定します。
		/// @param name `U"TopRight"` などの定数名。大文字と小文字を区別します。
		/// @remark 一致する名前がない場合は `Anchor::Center` になります。
		[[nodiscard]]
		constexpr Anchor(StringView name) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isTop, isVMiddle, isBottom
		//
		////////////////////////////////////////////////////////////////

		/// @brief 基準位置が上端にあるかを返します。
		[[nodiscard]]
		constexpr bool isTop() const noexcept;

		/// @brief 基準位置が縦方向の中央にあるかを返します。
		[[nodiscard]]
		constexpr bool isVMiddle() const noexcept;

		/// @brief 基準位置が下端にあるかを返します。
		[[nodiscard]]
		constexpr bool isBottom() const noexcept;
	
		////////////////////////////////////////////////////////////////
		//
		//	isLeft, isHCenter, isRight
		//
		////////////////////////////////////////////////////////////////

		/// @brief 基準位置が左端にあるかを返します。
		[[nodiscard]]
		constexpr bool isLeft() const noexcept;

		/// @brief 基準位置が横方向の中央にあるかを返します。
		[[nodiscard]]
		constexpr bool isHCenter() const noexcept;

		/// @brief 基準位置が右端にあるかを返します。
		[[nodiscard]]
		constexpr bool isRight() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	TopLeft, TopCenter, TopRight
		//
		////////////////////////////////////////////////////////////////

		/// @brief 左上
		static constexpr Name TopLeft{ VTop | HLeft };

		/// @brief 上中央
		static constexpr Name TopCenter{ VTop | HCenter };

		/// @brief 右上
		static constexpr Name TopRight{ VTop | HRight };
	
		////////////////////////////////////////////////////////////////
		//
		//	MiddleLeft, Center, MiddleRight
		//
		////////////////////////////////////////////////////////////////

		/// @brief 左中央
		static constexpr Name MiddleLeft{ VMiddle | HLeft };

		/// @brief 中央
		static constexpr Name Center{ VMiddle | HCenter };

		/// @brief 右中央
		static constexpr Name MiddleRight{ VMiddle | HRight };
	
		////////////////////////////////////////////////////////////////
		//
		//	BottomLeft, BottomCenter, BottomRight
		//
		////////////////////////////////////////////////////////////////

		/// @brief 左下
		static constexpr Name BottomLeft{ VBottom | HLeft };

		/// @brief 下中央
		static constexpr Name BottomCenter{ VBottom | HCenter };

		/// @brief 右下
		static constexpr Name BottomRight{ VBottom | HRight };

		////////////////////////////////////////////////////////////////
		//
		//	operator ==
		//
		////////////////////////////////////////////////////////////////

		/// @brief 2 つの基準位置が等しいかを返します。
		friend constexpr bool operator ==(const Anchor&, const Anchor&) = default;
	
		////////////////////////////////////////////////////////////////
		//
		//	Formatter
		//
		////////////////////////////////////////////////////////////////

		/// @brief 基準位置に対応する定数名を追加します。
		/// @param formatData 追加先
		/// @param value 文字列に変換する基準位置
		friend void Formatter(FormatData& formatData, Anchor value);

	private:

		uint8 m_value = Center.value;
	};
}

# include "detail/Anchor.ipp"
