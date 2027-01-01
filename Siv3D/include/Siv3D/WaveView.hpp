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
# include <span>
# include "StereoSamples.hpp"
# include "Duration.hpp"

namespace s3d
{
	class Wave;

	////////////////////////////////////////////////////////////////
	//
	//	WaveView
	//
	////////////////////////////////////////////////////////////////

	/// @brief ステレオ波形の連続区間とサンプリング周波数を参照する読み取り専用ビュー
	/// @remark フレームを所有しません。元の Wave の破棄・代入・サイズ変更・ムーブ・swap の後は使えません。
	/// サンプリング周波数は取得時の値です。ビューをコピーしても元の波形の寿命は延びません。
	class WaveView
	{
	public:

		/// @brief 既定のサンプリング周波数で空のビューを作成します。
		[[nodiscard]]
		WaveView() noexcept;

		/// @brief 名前のある Wave 全体を参照します。
		[[nodiscard]]
		WaveView(const Wave& wave SIV3D_LIFETIMEBOUND) noexcept;

		WaveView(const Wave&&) = delete;

		/// @brief フレームがない場合に true を返します。
		[[nodiscard]]
		constexpr bool empty() const noexcept;

		/// @brief 左右 1 組を 1 フレームとしたフレーム数を返します。
		[[nodiscard]]
		constexpr size_t size() const noexcept;

		/// @brief サンプリング周波数 (Hz) を返します。
		[[nodiscard]]
		constexpr uint32 sampleRate() const noexcept;

		/// @brief 区間の再生時間を返します。
		[[nodiscard]]
		constexpr Duration duration() const noexcept;

		/// @brief 先頭フレームへのポインタを返します。
		[[nodiscard]]
		constexpr const StereoSampleFloat32* data() const noexcept;

		/// @brief 先頭のイテレータを返します。
		[[nodiscard]]
		constexpr auto begin() const noexcept;

		/// @brief 終端のイテレータを返します。
		[[nodiscard]]
		constexpr auto end() const noexcept;

		/// @brief ビューの先頭から数えて index 番目のフレームを返します。
		/// @pre index < size()
		[[nodiscard]]
		constexpr const StereoSampleFloat32& operator [](size_t index) const noexcept;

		/// @brief ビュー内の時刻に最も近いフレーム境界を [0, size()] の範囲で返します。
		/// @remark ちょうど中間のときは後の境界を選びます。
		[[nodiscard]]
		constexpr size_t sampleIndex(Duration time) const noexcept;

		/// @brief フレーム境界の時刻をビューの先頭からの経過時間で返します。終端以降は duration() を返します。
		[[nodiscard]]
		constexpr Duration timeAt(size_t index) const noexcept;

		/// @brief pos から最大 count フレームを参照します。範囲外なら同じサンプリング周波数の空のビューです。
		[[nodiscard]]
		constexpr WaveView subview(size_t pos, size_t count = std::dynamic_extent) const noexcept;

		/// @brief 開始時刻と長さで指定した区間のうち、ビューに収まる部分を参照します。
		/// @anchor wave_time_interval
		/// @param start 先頭からの時間
		/// @param length 区間の長さ。0 以下なら空のビューを返します。
		/// @remark [start, start + length) の両端を sampleIndex() でフレーム境界に変換します。
		[[nodiscard]]
		constexpr WaveView subviewByTime(Duration start, Duration length) const noexcept;

		/// @brief サンプリング周波数を保ち、独立した波形を作成します。
		[[nodiscard]]
		Wave cloned() const;

		/// @brief dst をこの区間と同じ内容・サンプリング周波数に置き換えます。
		/// @remark dst の記憶領域を再利用します。dst 自身の部分区間もコピーできます。
		void copyTo(Wave& dst) const;

	private:

		std::span<const StereoSampleFloat32> m_frames;
		uint32 m_sampleRate;

		constexpr WaveView(std::span<const StereoSampleFloat32> frames, uint32 sampleRate) noexcept;
	};
}

# include "detail/WaveView.ipp"
