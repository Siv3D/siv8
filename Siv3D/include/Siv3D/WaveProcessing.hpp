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
# include "Optional.hpp"
# include "Wave.hpp"
# include "WaveView.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	WaveLevels
	//
	////////////////////////////////////////////////////////////////

	/// @brief 左右の全サンプルから求めた振幅の統計量（線形値）
	struct WaveLevels
	{
		/// @brief 絶対値の最大値
		double peak = 0.0;

		/// @brief 二乗平均平方根
		double rms = 0.0;

		/// @brief 絶対値の平均
		double meanAbsolute = 0.0;

		[[nodiscard]]
		friend constexpr bool operator ==(const WaveLevels&, const WaveLevels&) = default;
	};

	////////////////////////////////////////////////////////////////
	//
	//	WaveRange
	//
	////////////////////////////////////////////////////////////////

	/// @brief 入力波形の先頭からのフレーム数で表す半開区間 `[begin, end)`
	struct WaveRange
	{
		/// @brief 先頭の位置
		size_t begin = 0;

		/// @brief 末尾の次の位置
		size_t end = 0;

		[[nodiscard]]
		friend constexpr bool operator ==(const WaveRange&, const WaveRange&) = default;
	};

	////////////////////////////////////////////////////////////////
	//
	//	WavePeak
	//
	////////////////////////////////////////////////////////////////

	/// @brief 波形表示の 1 列分の左右別の振幅範囲
	struct WavePeak
	{
		/// @brief 各チャンネルの最小値（符号付き）
		StereoSampleFloat32 min;

		/// @brief 各チャンネルの最大値（符号付き）
		StereoSampleFloat32 max;

		[[nodiscard]]
		friend constexpr bool operator ==(const WavePeak&, const WavePeak&) = default;
	};

	/// @brief CPU 上で波形の全体または一部を解析・加工します。
	/// @remark 左辺値の Wave をそのまま渡せます。出力先指定版では同じバッファを繰り返し使えます。
	namespace WaveProcessing
	{
		////////////////////////////////////////////////////////////////
		//
		//	MeasureLevels, NormalizePeak
		//
		////////////////////////////////////////////////////////////////

		/// @brief 左右のサンプルを個別に数えて波形全体の音量を測ります。
		/// @param src 入力波形
		/// @return ピーク、二乗平均平方根、絶対値の平均。空ならすべて 0
		[[nodiscard]]
		WaveLevels MeasureLevels(WaveView src) noexcept;

		/// @brief ピークが目標値になるように左右を同じ倍率で拡大・縮小します。無音なら何もしません。
		/// @param wave 変更する波形
		/// @param target 目標とする線形振幅。負の値は 0 として扱います。
		/// @return wave への参照
		Wave& NormalizePeak(Wave& wave, double target = 1.0) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	NonSilentRange, Trimmed
		//
		////////////////////////////////////////////////////////////////

		/// @brief 左右のどちらかで振幅の絶対値がしきい値を超える最初と最後のフレームを探します。
		/// @param src 入力波形
		/// @param threshold 無音とみなす線形振幅の上限。負の値は 0 として扱います。
		/// @param padding 前後に残す余白の長さ。負の値は 0 とし、入力の範囲内に収めます。
		/// @return 余白を含む区間。空またはすべて無音なら none
		[[nodiscard]]
		Optional<WaveRange> NonSilentRange(WaveView src, double threshold = 0.0, Duration padding = {}) noexcept;

		/// @brief 前後の無音を除いた波形を返します。途中の無音は残します。
		/// @return 入力と同じサンプリング周波数の波形。すべて無音なら空
		/// @see NonSilentRange
		[[nodiscard]]
		Wave Trimmed(WaveView src, double threshold = 0.0, Duration padding = {});

		/// @brief 前後の無音を除いた波形で dst を上書きします。入力と出力が重なっても使用できます。
		/// @see NonSilentRange
		void Trimmed(WaveView src, Wave& dst, double threshold = 0.0, Duration padding = {});

		////////////////////////////////////////////////////////////////
		//
		//	Mix
		//
		////////////////////////////////////////////////////////////////

		/// @brief 出力先の長さを変えずに、指定した位置から重なる範囲に波形を加算します。
		/// @param src 入力波形。dst の一部を指定した場合も、加算前の値を使用します。
		/// @param dst 加算先。結果は [-1, 1] に制限しません。
		/// @param frame 加算を開始するフレーム位置。末尾以降なら何もしません。
		/// @param gain 加算する波形の振幅の倍率
		/// @return dst への参照
		/// @throws Error サンプリング周波数が異なる場合。事前に Resample() で揃えてください。
		Wave& Mix(WaveView src, Wave& dst, size_t frame = 0, double gain = 1.0);

		/// @brief 開始位置を時間で指定して波形を加算します。
		/// @param offset 先頭からの時間。最も近いフレームに丸め、負の値は 0 として扱います。
		/// @return dst への参照
		/// @see Mix(WaveView, Wave&, size_t, double)
		Wave& Mix(WaveView src, Wave& dst, Duration offset, double gain = 1.0);

		////////////////////////////////////////////////////////////////
		//
		//	ComputePeaks, ComputeEnvelope
		//
		////////////////////////////////////////////////////////////////

		/// @brief 波形表示の各列に含まれる全フレームの最小値・最大値を左右別に求めます。
		/// @param src 入力波形
		/// @param columns 表示の列数。フレーム数を上限に、全体をほぼ均等な長さに分割します。
		/// @return 列ごとの振幅範囲。空の入力または 0 列なら空の配列
		/// @remark 波形と列数が変わらなければ、結果を保持すると描画のたびに全フレームを調べずに済みます。
		[[nodiscard]]
		Array<WavePeak> ComputePeaks(WaveView src, size_t columns);

		/// @brief 波形表示の列ごとの振幅範囲で dst を上書きします。
		/// @see ComputePeaks(WaveView, size_t)
		void ComputePeaks(WaveView src, Array<WavePeak>& dst, size_t columns);

		/// @brief 先頭から一定の時間ごとに音量を測ります。末尾の短い区間も含めます。
		/// @param src 入力波形
		/// @param interval 測定間隔。1 フレームより短い場合は 1 フレームとし、各境界を最も近いフレームに丸めます。
		/// @return 時間順に並んだ区間ごとの測定結果。入力が空なら空の配列
		/// @throws Error interval が 0 以下の場合
		/// @see MeasureLevels
		[[nodiscard]]
		Array<WaveLevels> ComputeEnvelope(WaveView src, Duration interval = Milliseconds{ 10 });

		/// @brief 時間ごとの音量で dst を上書きします。
		/// @see ComputeEnvelope(WaveView, Duration)
		void ComputeEnvelope(WaveView src, Array<WaveLevels>& dst, Duration interval = Milliseconds{ 10 });

		////////////////////////////////////////////////////////////////
		//
		//	Resample
		//
		////////////////////////////////////////////////////////////////

		/// @brief 再生時間と音の高さを保ちながらサンプリング周波数を変換します。
		/// @param src 入力波形
		/// @param newSampleRate 変換先のサンプリング周波数（Hz）
		/// @return 入力の長さに最も近いフレーム数の波形（端数が 0.5 なら切り上げ、空でなければ最低 1 フレーム）。
		/// 入力が空なら指定した周波数の空の波形、同じ周波数なら入力と同じ内容です。
		/// @throws Error newSampleRate が Wave::MinSampleRate ～ Wave::MaxSampleRate の範囲外の場合
		/// @throws std::length_error 変換後のフレーム数が Wave に格納できる上限を超える場合
		/// @remark 独立した波形ごとに変換します。連続音声の断片を別々に変換すると境界の波形が変わります。
		[[nodiscard]]
		Wave Resample(WaveView src, uint32 newSampleRate);

		/// @brief Wave 全体を指定のサンプリング周波数に変換して返します。
		/// @see Resample(WaveView, uint32)
		[[nodiscard]]
		Wave Resample(const Wave& src, uint32 newSampleRate);

		/// @brief 一時的な Wave を変換します。同じ周波数なら元の記憶領域を再利用します。
		/// @see Resample(WaveView, uint32)
		[[nodiscard]]
		Wave Resample(Wave&& src, uint32 newSampleRate);

		/// @brief 変換結果で dst を上書きします。サンプリング周波数が異なり、入力と出力が重なる場合は一時領域を使います。
		/// @see Resample(WaveView, uint32)
		void Resample(WaveView src, Wave& dst, uint32 newSampleRate);
	}
}
