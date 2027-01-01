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

namespace s3d
{
	struct FormatData;
	struct StereoSampleFloat32;

	/// @brief 左右の振幅を符号付き 16 ビット PCM で持つステレオの 1 フレーム
	/// @remark 浮動小数点数から変換するときは有限の値を指定します。
	struct StereoSampleInt16
	{
		using value_type = int16;

		/// @brief 左チャンネルの振幅
		value_type left = 0;

		/// @brief 右チャンネルの振幅
		value_type right = 0;

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 無音のフレームを作成します。
		[[nodiscard]]
		StereoSampleInt16() = default;

		[[nodiscard]]
		StereoSampleInt16(const StereoSampleInt16&) = default;

		/// @brief 左右に同じ振幅を設定します。
		[[nodiscard]]
		explicit constexpr StereoSampleInt16(value_type mono) noexcept;

		/// @brief 左右の振幅をそれぞれ指定します。
		[[nodiscard]]
		constexpr StereoSampleInt16(value_type _left, value_type _right) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator =
		//
		////////////////////////////////////////////////////////////////

		constexpr StereoSampleInt16& operator =(const StereoSampleInt16& sample) = default;

		/// @brief 左右に同じ振幅を代入します。
		constexpr StereoSampleInt16& operator =(value_type mono) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	set
		//
		////////////////////////////////////////////////////////////////

		/// @brief 左右に同じ振幅を設定します。
		constexpr StereoSampleInt16& set(value_type mono) noexcept;

		/// @brief 左右の振幅を設定します。
		constexpr StereoSampleInt16& set(value_type _left, value_type _right) noexcept;

		/// @brief 別のフレームから左右の振幅をコピーします。
		constexpr StereoSampleInt16& set(StereoSampleInt16 sample) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	setZero
		//
		////////////////////////////////////////////////////////////////

		/// @brief 左右の振幅を 0 にします。
		constexpr StereoSampleInt16& setZero() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	swapChannels
		//
		////////////////////////////////////////////////////////////////

		/// @brief 左右の振幅を入れ替えます。
		constexpr StereoSampleInt16& swapChannels() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	toFloat32
		//
		////////////////////////////////////////////////////////////////

		/// @brief 左右の振幅を -1～1 に変換します。
		/// @see Int16ToFloat32()
		[[nodiscard]]
		constexpr StereoSampleFloat32 toFloat32() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator ==
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		friend bool operator ==(const StereoSampleInt16& lhs, const StereoSampleInt16& rhs) = default;

		////////////////////////////////////////////////////////////////
		//
		//	FromFloat32
		//
		////////////////////////////////////////////////////////////////

		/// @brief モノラルの振幅を変換して左右に設定します。
		/// @see Float32ToInt16()
		[[nodiscard]]
		static constexpr StereoSampleInt16 FromFloat32(float mono) noexcept;

		/// @brief 左右の振幅をそれぞれ変換します。
		/// @see Float32ToInt16()
		[[nodiscard]]
		static constexpr StereoSampleInt16 FromFloat32(float left, float right) noexcept;

		/// @brief ステレオの振幅を変換します。
		/// @see Float32ToInt16()
		[[nodiscard]]
		static constexpr StereoSampleInt16 FromFloat32(StereoSampleFloat32 sample) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	Zero, Min, Max
		//
		////////////////////////////////////////////////////////////////

		/// @brief 左右がともに 0 のフレームを返します。
		[[nodiscard]]
		static constexpr StereoSampleInt16 Zero() noexcept;

		/// @brief 左右がともに -32768 のフレームを返します。
		[[nodiscard]]
		static constexpr StereoSampleInt16 Min() noexcept;

		/// @brief 左右がともに 32767 のフレームを返します。
		[[nodiscard]]
		static constexpr StereoSampleInt16 Max() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	Float32ToInt16, Int16ToFloat32
		//
		////////////////////////////////////////////////////////////////

		/// @brief 振幅を符号付き 16 ビット PCM に変換します。
		/// @param x 有限の振幅。-1 以下は -32768、1 以上は 32767 になります。
		/// @return 負の値は 32768 倍、それ以外は 32767 倍し、最も近い整数に丸めた値。中間は 0 から遠い方を選びます。
		[[nodiscard]]
		static constexpr value_type Float32ToInt16(float x) noexcept;

		/// @brief 符号付き 16 ビット PCM を -1～1 の振幅に変換します。
		/// @return 負の値は 32768、それ以外は 32767 で割った値
		[[nodiscard]]
		static constexpr float Int16ToFloat32(value_type x) noexcept;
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
	void Formatter(FormatData& formatData, StereoSampleInt16 value);
}

# include "StereoSamples.hpp"
