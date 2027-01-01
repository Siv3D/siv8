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
# include "Common.hpp"
# include "Number.hpp"
# include "Utility.hpp"

namespace s3d
{
	struct FormatData;
	struct StereoSampleInt16;

	/// @brief 左右の振幅を単精度浮動小数点数で持つステレオの 1 フレーム
	/// @remark 通常の振幅は -1～1 です。加算や音量調整では、この範囲を超えた値もそのまま保持します。
	struct StereoSampleFloat32
	{
		using value_type = float;

		/// @brief 左チャンネルの振幅
		value_type left = 0.0f;

		/// @brief 右チャンネルの振幅
		value_type right = 0.0f;

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 無音のフレームを作成します。
		[[nodiscard]]
		StereoSampleFloat32() = default;

		[[nodiscard]]
		StereoSampleFloat32(const StereoSampleFloat32&) = default;

		/// @brief 左右に同じ振幅を設定します。
		[[nodiscard]]
		explicit constexpr StereoSampleFloat32(value_type mono) noexcept;

		/// @brief 左右の振幅をそれぞれ指定します。
		[[nodiscard]]
		constexpr StereoSampleFloat32(value_type _left, value_type _right) noexcept;

		/// @brief 符号付き 16 ビット PCM の振幅を -1～1 に変換します。
		[[nodiscard]]
		constexpr StereoSampleFloat32(StereoSampleInt16 sample) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator =
		//
		////////////////////////////////////////////////////////////////

		constexpr StereoSampleFloat32& operator =(const StereoSampleFloat32& sample) = default;

		/// @brief 左右に同じ振幅を代入します。
		constexpr StereoSampleFloat32& operator =(value_type mono) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator +, -, *, /
		//
		////////////////////////////////////////////////////////////////

		/// @brief 左右それぞれの振幅を加算した結果を返します。
		[[nodiscard]]
		constexpr StereoSampleFloat32 operator +(StereoSampleFloat32 sample) const noexcept;

		/// @brief 左右の振幅の符号を反転した結果を返します。
		[[nodiscard]]
		constexpr StereoSampleFloat32 operator -() const noexcept;

		/// @brief 左右それぞれの振幅を減算した結果を返します。
		[[nodiscard]]
		constexpr StereoSampleFloat32 operator -(StereoSampleFloat32 sample) const noexcept;

		/// @brief 左右の振幅に同じ倍率を掛けた結果を返します。
		[[nodiscard]]
		constexpr StereoSampleFloat32 operator *(value_type gain) const noexcept;

		/// @brief 左右の振幅にそれぞれの倍率を掛けた結果を返します。
		[[nodiscard]]
		constexpr StereoSampleFloat32 operator *(StereoSampleFloat32 gains) const noexcept;

		/// @brief 左右の振幅に同じ倍率を掛けた結果を返します。
		[[nodiscard]]
		friend constexpr StereoSampleFloat32 operator *(const value_type gain, const StereoSampleFloat32 sample) noexcept
		{
			return (sample * gain);
		}

		/// @brief 左右の振幅を同じ値で割った結果を返します。
		/// @pre divisor が 0 でないこと
		[[nodiscard]]
		constexpr StereoSampleFloat32 operator /(value_type divisor) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator +=, -=, *=, /=
		//
		////////////////////////////////////////////////////////////////

		/// @brief 左右それぞれの振幅を加算します。
		constexpr StereoSampleFloat32& operator +=(StereoSampleFloat32 sample) & noexcept;

		/// @brief 左右それぞれの振幅を減算します。
		constexpr StereoSampleFloat32& operator -=(StereoSampleFloat32 sample) & noexcept;

		/// @brief 左右の振幅に同じ倍率を掛けます。
		constexpr StereoSampleFloat32& operator *=(value_type gain) & noexcept;

		/// @brief 左右の振幅にそれぞれの倍率を掛けます。
		constexpr StereoSampleFloat32& operator *=(StereoSampleFloat32 gains) & noexcept;

		/// @brief 左右の振幅を同じ値で割ります。
		/// @pre divisor が 0 でないこと
		constexpr StereoSampleFloat32& operator /=(value_type divisor) & noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	set
		//
		////////////////////////////////////////////////////////////////

		/// @brief 左右に同じ振幅を設定します。
		constexpr StereoSampleFloat32& set(value_type mono) noexcept;

		/// @brief 左右の振幅を設定します。
		constexpr StereoSampleFloat32& set(value_type _left, value_type _right) noexcept;

		/// @brief 別のフレームから左右の振幅をコピーします。
		constexpr StereoSampleFloat32& set(StereoSampleFloat32 sample) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	setZero
		//
		////////////////////////////////////////////////////////////////

		/// @brief 左右の振幅を 0 にします。
		constexpr StereoSampleFloat32& setZero() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	swapChannels
		//
		////////////////////////////////////////////////////////////////

		/// @brief 左右の振幅を入れ替えます。
		constexpr StereoSampleFloat32& swapChannels() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	toMono, peak, lerp
		//
		////////////////////////////////////////////////////////////////

		/// @brief 左右の振幅の算術平均を返します。左右が逆符号で同じ大きさなら 0 になります。
		[[nodiscard]]
		constexpr value_type toMono() const noexcept;

		/// @brief 左右の振幅の絶対値のうち大きい方を返します。
		[[nodiscard]]
		constexpr value_type peak() const noexcept;

		/// @brief 左右の振幅をそれぞれ線形補間します。
		/// @param other 補間先
		/// @param f 補間係数。0 で自身、1 で other になります。
		[[nodiscard]]
		constexpr StereoSampleFloat32 lerp(StereoSampleFloat32 other, value_type f) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	toInt16
		//
		////////////////////////////////////////////////////////////////

		/// @brief 左右の振幅を符号付き 16 ビット PCM に変換します。
		/// @see StereoSampleInt16::Float32ToInt16()
		[[nodiscard]]
		constexpr StereoSampleInt16 toInt16() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator ==
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		friend bool operator ==(const StereoSampleFloat32& lhs, const StereoSampleFloat32& rhs) = default;

		////////////////////////////////////////////////////////////////
		//
		//	FromInt16
		//
		////////////////////////////////////////////////////////////////

		/// @brief モノラルの 16 ビット PCM を変換して左右に設定します。
		[[nodiscard]]
		static constexpr StereoSampleFloat32 FromInt16(const int16 mono) noexcept;

		/// @brief 左右の 16 ビット PCM をそれぞれ変換します。
		[[nodiscard]]
		static constexpr StereoSampleFloat32 FromInt16(const int16 left, const int16 right) noexcept;

		/// @brief ステレオの 16 ビット PCM を変換します。
		[[nodiscard]]
		static constexpr StereoSampleFloat32 FromInt16(const StereoSampleInt16 sample) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	Zero, Min, Max
		//
		////////////////////////////////////////////////////////////////

		/// @brief 左右がともに 0 のフレームを返します。
		[[nodiscard]]
		static constexpr StereoSampleFloat32 Zero() noexcept;

		/// @brief 左右がともに -1 のフレームを返します。
		[[nodiscard]]
		static constexpr StereoSampleFloat32 Min() noexcept;

		/// @brief 左右がともに 1 のフレームを返します。
		[[nodiscard]]
		static constexpr StereoSampleFloat32 Max() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	Float32ToInt16, Int16ToFloat32
		//
		////////////////////////////////////////////////////////////////

		/// @brief 振幅を符号付き 16 ビット PCM に変換します。
		/// @see StereoSampleInt16::Float32ToInt16()
		[[nodiscard]]
		static constexpr int16 Float32ToInt16(value_type x) noexcept;

		/// @brief 符号付き 16 ビット PCM を -1～1 の振幅に変換します。
		/// @see StereoSampleInt16::Int16ToFloat32()
		[[nodiscard]]
		static constexpr value_type Int16ToFloat32(int16 x) noexcept;
	};

	////////////////////////////////////////////////////////////////
	//
	//	Formatter
	//
	////////////////////////////////////////////////////////////////

	/// @brief 波形サンプルを文字列に変換します。
	/// @param formatData 文字列バッファ
	/// @param value 波形サンプル
	/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
	void Formatter(FormatData& formatData, StereoSampleFloat32 value);
}

# include "StereoSamples.hpp"
