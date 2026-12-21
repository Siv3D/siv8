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
# include <array>
# include <cmath>
# include <algorithm>
# include <numeric>
# include <utility>
# include "Common.hpp"
# include "Concepts.hpp"
# include "Array.hpp"
# include "PointsAndVectors.hpp"
# include "Random.hpp"
# include "Shuffle.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	BasicPerlinNoise
	//
	////////////////////////////////////////////////////////////////

	/// @brief 1～3 次元のパーリンノイズ生成器
	/// @tparam Float 座標と計算結果の型
	/// @remark 各軸の周期は 256 です。1 次元と 2 次元では、指定しない軸の座標を固定します。
	/// 同じ模様を繰り返し使うときは、生成器を一度だけ作り、座標を変えて評価できます。
	/// @remark 単層の値も [−1, 1] を超えることがあります。`noise01()` と `octaveNoiseNormalized01()` は
	/// 値を線形変換します。`octaveNoise01()` は変換後の値を [0, 1] にクランプします。
	/// @pre 各オクターブで評価する座標は有限で、床関数の結果が int32 に収まる必要があります。
	template <Concept::FloatingPoint Float>
	class BasicPerlinNoise
	{
	public:

		using value_type			= Float;
		using state_type			= std::array<uint8, 256>;
		using internal_state_type	= std::array<uint8, 512>;

		/// @brief 周波数を 2 倍ずつ上げて重ねるノイズの設定
		/// @remark 最初の振幅は 1 です。例えば `{ 3, 0.5 }` では振幅は 1, 0.5, 0.25 になります。
		struct Parameters
		{
			/// @brief 重ねる回数。0 以下の場合は 0、末尾が `01` の関数では 0.5 を出力します。
			int32 octaves = 1;

			/// @brief 前の振幅に掛けて次の振幅を求める倍率。通常は 0～1 を指定します。
			/// @pre 振幅とその和が有限であり、1 層以上で正規化するときは振幅の和が 0 にならないようにします。
			value_type persistence = value_type(0.5);
		};

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 既定の置換表で初期化します。
		[[nodiscard]]
		constexpr BasicPerlinNoise() noexcept;

		/// @brief 指定したシードで初期化します。
		[[nodiscard]]
		explicit BasicPerlinNoise(uint64 seed);

		/// @brief 指定した乱数生成器を使って置換表を作ります。
		[[nodiscard]]
		explicit BasicPerlinNoise(Concept::UniformRandomBitGenerator auto&& urbg);

		////////////////////////////////////////////////////////////////
		//
		//	reseed
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したシードで置換表を作り直します。
		void reseed(uint64 seed);

		/// @brief 指定した乱数生成器を使って置換表を作り直します。
		void reseed(Concept::UniformRandomBitGenerator auto&& urbg);

		////////////////////////////////////////////////////////////////
		//
		//	noise
		//
		////////////////////////////////////////////////////////////////

		/// @brief 1 次元のノイズを返します。
		[[nodiscard]]
		value_type noise(value_type x) const noexcept;

		/// @brief 2 次元のノイズを返します。
		[[nodiscard]]
		value_type noise(value_type x, value_type y) const noexcept;

		/// @brief 2 次元のノイズを返します。
		[[nodiscard]]
		value_type noise(Vector2D<value_type> xy) const noexcept;

		/// @brief 3 次元のノイズを返します。
		[[nodiscard]]
		value_type noise(value_type x, value_type y, value_type z) const noexcept;

		/// @brief 3 次元のノイズを返します。
		[[nodiscard]]
		value_type noise(Vector3D<value_type> xyz) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	batchNoise
		//
		////////////////////////////////////////////////////////////////

		/// @brief 2 次元の格子で `noise()` を評価し、変換して出力します。
		/// @anchor perlin_noise_batch
		/// @param first 出力先の先頭。幅 × 高さの要素を書き込める必要があります。
		/// @param width 列数
		/// @param height 行数
		/// @param baseX 最初の列の X 座標
		/// @param baseY 最初の行の Y 座標
		/// @param xStep 右隣の列までの X 座標の増分
		/// @param yStep 次の行までの Y 座標の増分
		/// @param convert 各ノイズ値を出力先の要素に変換する関数
		/// @remark 各バッチ関数は左上から行ごとに各点で 1 回ずつ `convert` を呼びます。
		/// 幅か高さが 0 以下の場合は何もしません。刻みは負の値や 0 も指定できます。
		/// 3 次元の断面では全点で同じ `z` を指定し、オクターブごとに X, Y と同様に 2 倍します。
		/// @remark 規則的な格子では、各点を個別に評価するより計算を共有できます。
		/// 幅とオクターブ数の積に比例する作業領域を使うため、少数の点には単点の関数が適しています。
		template <class OutputIterator, class Converter>
		void batchNoise(OutputIterator first, int32 width, int32 height,
			value_type baseX, value_type baseY, value_type xStep, value_type yStep, Converter convert) const;

		/// @brief 2 次元の格子で `noise()` を評価し、変換して出力します。
		/// @see @ref perlin_noise_batch
		template <class OutputIterator, class Converter>
		void batchNoise(OutputIterator first, Size size,
			value_type baseX, value_type baseY, value_type xStep, value_type yStep, Converter convert) const;

		/// @brief 3 次元の断面で `noise()` を評価し、変換して出力します。
		/// @see @ref perlin_noise_batch
		template <class OutputIterator, class Converter>
		void batchNoise(OutputIterator first, int32 width, int32 height,
			value_type baseX, value_type baseY, value_type xStep, value_type yStep, value_type z, Converter convert) const;

		/// @brief 3 次元の断面で `noise()` を評価し、変換して出力します。
		/// @see @ref perlin_noise_batch
		template <class OutputIterator, class Converter>
		void batchNoise(OutputIterator first, Size size,
			value_type baseX, value_type baseY, value_type xStep, value_type yStep, value_type z, Converter convert) const;

		////////////////////////////////////////////////////////////////
		//
		//	noise01
		//
		////////////////////////////////////////////////////////////////

		/// @brief 1 次元の `noise()` を `(n + 1) / 2` に変換して返します。[0, 1] を外れることがあります。
		[[nodiscard]]
		value_type noise01(value_type x) const noexcept;

		/// @brief 2 次元の `noise()` を `(n + 1) / 2` に変換して返します。[0, 1] を外れることがあります。
		[[nodiscard]]
		value_type noise01(value_type x, value_type y) const noexcept;

		/// @brief 2 次元の `noise()` を `(n + 1) / 2` に変換して返します。[0, 1] を外れることがあります。
		[[nodiscard]]
		value_type noise01(Vector2D<value_type> xy) const noexcept;

		/// @brief 3 次元の `noise()` を `(n + 1) / 2` に変換して返します。[0, 1] を外れることがあります。
		[[nodiscard]]
		value_type noise01(value_type x, value_type y, value_type z) const noexcept;

		/// @brief 3 次元の `noise()` を `(n + 1) / 2` に変換して返します。[0, 1] を外れることがあります。
		[[nodiscard]]
		value_type noise01(Vector3D<value_type> xyz) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	batchNoise01
		//
		////////////////////////////////////////////////////////////////

		/// @brief 2 次元の格子で `noise01()` を評価し、変換して出力します。
		/// @see @ref perlin_noise_batch
		template <class OutputIterator, class Converter>
		void batchNoise01(OutputIterator first, int32 width, int32 height,
			value_type baseX, value_type baseY, value_type xStep, value_type yStep, Converter convert) const;

		/// @brief 2 次元の格子で `noise01()` を評価し、変換して出力します。
		/// @see @ref perlin_noise_batch
		template <class OutputIterator, class Converter>
		void batchNoise01(OutputIterator first, Size size,
			value_type baseX, value_type baseY, value_type xStep, value_type yStep, Converter convert) const;

		/// @brief 3 次元の断面で `noise01()` を評価し、変換して出力します。
		/// @see @ref perlin_noise_batch
		template <class OutputIterator, class Converter>
		void batchNoise01(OutputIterator first, int32 width, int32 height,
			value_type baseX, value_type baseY, value_type xStep, value_type yStep, value_type z, Converter convert) const;

		/// @brief 3 次元の断面で `noise01()` を評価し、変換して出力します。
		/// @see @ref perlin_noise_batch
		template <class OutputIterator, class Converter>
		void batchNoise01(OutputIterator first, Size size,
			value_type baseX, value_type baseY, value_type xStep, value_type yStep, value_type z, Converter convert) const;

		////////////////////////////////////////////////////////////////
		//
		//	octaveNoise
		//
		////////////////////////////////////////////////////////////////

		/// @brief 1 次元のノイズに振幅を掛けて足し合わせた値を返します。
		[[nodiscard]]
		value_type octaveNoise(value_type x, Parameters parameters) const noexcept;

		/// @brief 2 次元のノイズに振幅を掛けて足し合わせた値を返します。
		[[nodiscard]]
		value_type octaveNoise(value_type x, value_type y, Parameters parameters) const noexcept;

		/// @brief 2 次元のノイズに振幅を掛けて足し合わせた値を返します。
		[[nodiscard]]
		value_type octaveNoise(Vector2D<value_type> xy, Parameters parameters) const noexcept;

		/// @brief 3 次元のノイズに振幅を掛けて足し合わせた値を返します。
		[[nodiscard]]
		value_type octaveNoise(value_type x, value_type y, value_type z, Parameters parameters) const noexcept;

		/// @brief 3 次元のノイズに振幅を掛けて足し合わせた値を返します。
		[[nodiscard]]
		value_type octaveNoise(Vector3D<value_type> xyz, Parameters parameters) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	batchOctaveNoise
		//
		////////////////////////////////////////////////////////////////

		/// @brief 2 次元の格子で `octaveNoise()` を評価し、変換して出力します。
		/// @see @ref perlin_noise_batch
		template <class OutputIterator, class Converter>
		void batchOctaveNoise(OutputIterator first, int32 width, int32 height,
			value_type baseX, value_type baseY, value_type xStep, value_type yStep, Parameters parameters, Converter convert) const;

		/// @brief 2 次元の格子で `octaveNoise()` を評価し、変換して出力します。
		/// @see @ref perlin_noise_batch
		template <class OutputIterator, class Converter>
		void batchOctaveNoise(OutputIterator first, Size size,
			value_type baseX, value_type baseY, value_type xStep, value_type yStep, Parameters parameters, Converter convert) const;

		/// @brief 3 次元の断面で `octaveNoise()` を評価し、変換して出力します。
		/// @see @ref perlin_noise_batch
		template <class OutputIterator, class Converter>
		void batchOctaveNoise(OutputIterator first, int32 width, int32 height,
			value_type baseX, value_type baseY, value_type xStep, value_type yStep, value_type z, Parameters parameters, Converter convert) const;

		/// @brief 3 次元の断面で `octaveNoise()` を評価し、変換して出力します。
		/// @see @ref perlin_noise_batch
		template <class OutputIterator, class Converter>
		void batchOctaveNoise(OutputIterator first, Size size,
			value_type baseX, value_type baseY, value_type xStep, value_type yStep, value_type z, Parameters parameters, Converter convert) const;

		////////////////////////////////////////////////////////////////
		//
		//	octaveNoise01
		//
		////////////////////////////////////////////////////////////////

		/// @brief 1 次元の `octaveNoise()` を `(n + 1) / 2` に変換し、[0, 1] にクランプして返します。
		[[nodiscard]]
		value_type octaveNoise01(value_type x, Parameters parameters) const noexcept;

		/// @brief 2 次元の `octaveNoise()` を `(n + 1) / 2` に変換し、[0, 1] にクランプして返します。
		[[nodiscard]]
		value_type octaveNoise01(value_type x, value_type y, Parameters parameters) const noexcept;

		/// @brief 2 次元の `octaveNoise()` を `(n + 1) / 2` に変換し、[0, 1] にクランプして返します。
		[[nodiscard]]
		value_type octaveNoise01(Vector2D<value_type> xy, Parameters parameters) const noexcept;

		/// @brief 3 次元の `octaveNoise()` を `(n + 1) / 2` に変換し、[0, 1] にクランプして返します。
		[[nodiscard]]
		value_type octaveNoise01(value_type x, value_type y, value_type z, Parameters parameters) const noexcept;

		/// @brief 3 次元の `octaveNoise()` を `(n + 1) / 2` に変換し、[0, 1] にクランプして返します。
		[[nodiscard]]
		value_type octaveNoise01(Vector3D<value_type> xyz, Parameters parameters) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	batchOctaveNoise01
		//
		////////////////////////////////////////////////////////////////

		/// @brief 2 次元の格子で `octaveNoise01()` を評価し、変換して出力します。
		/// @see @ref perlin_noise_batch
		template <class OutputIterator, class Converter>
		void batchOctaveNoise01(OutputIterator first, int32 width, int32 height,
			value_type baseX, value_type baseY, value_type xStep, value_type yStep, Parameters parameters, Converter convert) const;

		/// @brief 2 次元の格子で `octaveNoise01()` を評価し、変換して出力します。
		/// @see @ref perlin_noise_batch
		template <class OutputIterator, class Converter>
		void batchOctaveNoise01(OutputIterator first, Size size,
			value_type baseX, value_type baseY, value_type xStep, value_type yStep, Parameters parameters, Converter convert) const;

		/// @brief 3 次元の断面で `octaveNoise01()` を評価し、変換して出力します。
		/// @see @ref perlin_noise_batch
		template <class OutputIterator, class Converter>
		void batchOctaveNoise01(OutputIterator first, int32 width, int32 height,
			value_type baseX, value_type baseY, value_type xStep, value_type yStep, value_type z, Parameters parameters, Converter convert) const;

		/// @brief 3 次元の断面で `octaveNoise01()` を評価し、変換して出力します。
		/// @see @ref perlin_noise_batch
		template <class OutputIterator, class Converter>
		void batchOctaveNoise01(OutputIterator first, Size size,
			value_type baseX, value_type baseY, value_type xStep, value_type yStep, value_type z, Parameters parameters, Converter convert) const;

		////////////////////////////////////////////////////////////////
		//
		//	octaveNoiseNormalized
		//
		////////////////////////////////////////////////////////////////

		/// @brief 1 次元の `octaveNoise()` を振幅の合計で正規化して返します。
		[[nodiscard]]
		value_type octaveNoiseNormalized(value_type x, Parameters parameters) const noexcept;

		/// @brief 2 次元の `octaveNoise()` を振幅の合計で正規化して返します。
		[[nodiscard]]
		value_type octaveNoiseNormalized(value_type x, value_type y, Parameters parameters) const noexcept;

		/// @brief 2 次元の `octaveNoise()` を振幅の合計で正規化して返します。
		[[nodiscard]]
		value_type octaveNoiseNormalized(Vector2D<value_type> xy, Parameters parameters) const noexcept;

		/// @brief 3 次元の `octaveNoise()` を振幅の合計で正規化して返します。
		[[nodiscard]]
		value_type octaveNoiseNormalized(value_type x, value_type y, value_type z, Parameters parameters) const noexcept;

		/// @brief 3 次元の `octaveNoise()` を振幅の合計で正規化して返します。
		[[nodiscard]]
		value_type octaveNoiseNormalized(Vector3D<value_type> xyz, Parameters parameters) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	batchOctaveNoiseNormalized
		//
		////////////////////////////////////////////////////////////////

		/// @brief 2 次元の格子で `octaveNoiseNormalized()` を評価し、変換して出力します。
		/// @see @ref perlin_noise_batch
		template <class OutputIterator, class Converter>
		void batchOctaveNoiseNormalized(OutputIterator first, int32 width, int32 height,
			value_type baseX, value_type baseY, value_type xStep, value_type yStep, Parameters parameters, Converter convert) const;

		/// @brief 2 次元の格子で `octaveNoiseNormalized()` を評価し、変換して出力します。
		/// @see @ref perlin_noise_batch
		template <class OutputIterator, class Converter>
		void batchOctaveNoiseNormalized(OutputIterator first, Size size,
			value_type baseX, value_type baseY, value_type xStep, value_type yStep, Parameters parameters, Converter convert) const;

		/// @brief 3 次元の断面で `octaveNoiseNormalized()` を評価し、変換して出力します。
		/// @see @ref perlin_noise_batch
		template <class OutputIterator, class Converter>
		void batchOctaveNoiseNormalized(OutputIterator first, int32 width, int32 height,
			value_type baseX, value_type baseY, value_type xStep, value_type yStep, value_type z, Parameters parameters, Converter convert) const;

		/// @brief 3 次元の断面で `octaveNoiseNormalized()` を評価し、変換して出力します。
		/// @see @ref perlin_noise_batch
		template <class OutputIterator, class Converter>
		void batchOctaveNoiseNormalized(OutputIterator first, Size size,
			value_type baseX, value_type baseY, value_type xStep, value_type yStep, value_type z, Parameters parameters, Converter convert) const;

		////////////////////////////////////////////////////////////////
		//
		//	octaveNoiseNormalized01
		//
		////////////////////////////////////////////////////////////////

		/// @brief 1 次元の `octaveNoiseNormalized()` を `(n + 1) / 2` に変換して返します。[0, 1] を外れることがあります。
		[[nodiscard]]
		value_type octaveNoiseNormalized01(value_type x, Parameters parameters) const noexcept;

		/// @brief 2 次元の `octaveNoiseNormalized()` を `(n + 1) / 2` に変換して返します。[0, 1] を外れることがあります。
		[[nodiscard]]
		value_type octaveNoiseNormalized01(value_type x, value_type y, Parameters parameters) const noexcept;

		/// @brief 2 次元の `octaveNoiseNormalized()` を `(n + 1) / 2` に変換して返します。[0, 1] を外れることがあります。
		[[nodiscard]]
		value_type octaveNoiseNormalized01(Vector2D<value_type> xy, Parameters parameters) const noexcept;

		/// @brief 3 次元の `octaveNoiseNormalized()` を `(n + 1) / 2` に変換して返します。[0, 1] を外れることがあります。
		[[nodiscard]]
		value_type octaveNoiseNormalized01(value_type x, value_type y, value_type z, Parameters parameters) const noexcept;

		/// @brief 3 次元の `octaveNoiseNormalized()` を `(n + 1) / 2` に変換して返します。[0, 1] を外れることがあります。
		[[nodiscard]]
		value_type octaveNoiseNormalized01(Vector3D<value_type> xyz, Parameters parameters) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	batchOctaveNoiseNormalized01
		//
		////////////////////////////////////////////////////////////////

		/// @brief 2 次元の格子で `octaveNoiseNormalized01()` を評価し、変換して出力します。
		/// @see @ref perlin_noise_batch
		template <class OutputIterator, class Converter>
		void batchOctaveNoiseNormalized01(OutputIterator first, int32 width, int32 height,
			value_type baseX, value_type baseY, value_type xStep, value_type yStep, Parameters parameters, Converter convert) const;

		/// @brief 2 次元の格子で `octaveNoiseNormalized01()` を評価し、変換して出力します。
		/// @see @ref perlin_noise_batch
		template <class OutputIterator, class Converter>
		void batchOctaveNoiseNormalized01(OutputIterator first, Size size,
			value_type baseX, value_type baseY, value_type xStep, value_type yStep, Parameters parameters, Converter convert) const;

		/// @brief 3 次元の断面で `octaveNoiseNormalized01()` を評価し、変換して出力します。
		/// @see @ref perlin_noise_batch
		template <class OutputIterator, class Converter>
		void batchOctaveNoiseNormalized01(OutputIterator first, int32 width, int32 height,
			value_type baseX, value_type baseY, value_type xStep, value_type yStep, value_type z, Parameters parameters, Converter convert) const;

		/// @brief 3 次元の断面で `octaveNoiseNormalized01()` を評価し、変換して出力します。
		/// @see @ref perlin_noise_batch
		template <class OutputIterator, class Converter>
		void batchOctaveNoiseNormalized01(OutputIterator first, Size size,
			value_type baseX, value_type baseY, value_type xStep, value_type yStep, value_type z, Parameters parameters, Converter convert) const;

		////////////////////////////////////////////////////////////////
		//
		//	serialize, deserialize
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在の置換表を返します。
		[[nodiscard]]
		constexpr state_type serialize() const noexcept;

		/// @brief `serialize()` で取得した置換表を復元します。
		constexpr void deserialize(const state_type& state) noexcept;

	private:

		static constexpr value_type Gradients[16][3] = {
			{ 1, 1, 0}, {-1, 1, 0}, { 1,-1, 0}, {-1,-1, 0},
			{ 1, 0, 1}, {-1, 0, 1}, { 1, 0,-1}, {-1, 0,-1},
			{ 0, 1, 1}, { 0,-1, 1}, { 0, 1,-1}, { 0,-1,-1},
			{ 1, 1, 0}, { 0,-1, 1}, {-1, 1, 0}, { 0,-1,-1}
		};

		/// @brief noise(x) で用いるエントロピー定数
		static constexpr value_type EntropyY = static_cast<value_type>(0.34567890123456789012);

		/// @brief noise(x) と noise(x, y) で用いるエントロピー定数
		static constexpr value_type EntropyZ = static_cast<value_type>(0.12345678901234567890);

		internal_state_type m_perm;

		static constexpr value_type Fade(value_type t) noexcept;

		static constexpr value_type Lerp(value_type a, value_type b, value_type t) noexcept;

		static constexpr value_type Grad(uint8 hash, value_type x, value_type y, value_type z) noexcept;

		static constexpr value_type To01(value_type x) noexcept;

		static constexpr value_type To01Clamped(value_type x) noexcept;

		struct Axis
		{
			int32 index;
			value_type fraction;
			value_type fade;
		};

		struct Cell
		{
			int32 aa, ba, ab, bb;
		};

		struct Gradient2D
		{
			value_type x, y, offset;
		};

		struct XCache
		{
			value_type fraction;
			value_type fade;
			int32 end; // 同じ格子を使う区間の終端。先頭要素の 0 は区間をまとめない層を表す。
			uint8 permA, permB;
		};

		static Axis Split(value_type x) noexcept;

		Cell cell(uint8 permA, uint8 permB, int32 iy, int32 iz) const noexcept;

		const Gradient2D& gradient2D(int32 index) const noexcept;

		SIV3D_ALWAYS_INLINE
		value_type sample2D(Cell indices, value_type fx, value_type u, Axis y) const noexcept;

		SIV3D_ALWAYS_INLINE
		value_type sample3D(Cell indices, value_type fx, value_type u, Axis y, Axis z) const noexcept;

		template <bool Normalize, class... Coords>
		value_type octave(Parameters parameters, Coords... coords) const noexcept;

		void prepareX(XCache* cache, int32 width, value_type baseX, value_type xStep) const noexcept;

		template <bool Is3D>
		SIV3D_ALWAYS_INLINE
		void generateRow(const XCache* cache, int32 width, Axis y, Axis z,
			value_type* row, bool firstLayer, value_type amplitude) const noexcept;

		template <bool Is3D, class OutputIterator, class Converter>
		void batch(OutputIterator& first, int32 width, int32 height, value_type baseX, value_type baseY,
			value_type xStep, value_type yStep, value_type z, Parameters parameters, bool normalize, Converter&& convert) const;
	};

	using PerlinNoiseF = BasicPerlinNoise<float>;
	using PerlinNoise = BasicPerlinNoise<double>;
}

# include "detail/PerlinNoise.ipp"
