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
# include <initializer_list>
# include "Colors.hpp"
# include "Easing.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	ParticleCurve
	//
	////////////////////////////////////////////////////////////////

	/// @brief 粒子の寿命に沿って変化する値
	/// @tparam T `double` または `ColorF`
	/// @remark 粒子の発生時を 0、寿命の終わりを 1 とします。色は RGBA 各成分を補間します。
	template <class T>
	class ParticleCurve
	{
		static_assert(std::same_as<T, double> || std::same_as<T, ColorF>);

	public:

		/// @brief 特定の時刻での値
		struct Key
		{
			/// @brief 寿命に対する経過時間の割合（0～1）
			double time;

			/// @brief この時刻での値
			T value;
		};

		/// @brief 経過時間の割合から補間率を求める関数
		using EasingFunction = double (*)(double);

		/// @brief 一定の値を設定します。
		/// @param value 値
		[[nodiscard]]
		constexpr ParticleCurve(T value) noexcept;

		/// @brief 一定の色を設定します。
		/// @param value 色
		[[nodiscard]]
		constexpr ParticleCurve(Color value) noexcept requires std::same_as<T, ColorF>;

		/// @brief 2 つの値をイージングで補間します。
		/// @param from 始点の値
		/// @param to 終点の値
		/// @param easing 補間率を求める関数。既定では線形補間します。
		/// @throws Error `easing` が `nullptr` の場合
		[[nodiscard]]
		constexpr ParticleCurve(T from, T to, EasingFunction easing = EaseInLinear);

		/// @brief 隣り合うキーの間を線形補間します。
		/// @param keys 時刻の昇順に並べた 1～4 個のキー。各キーをコピーして保持します。
		/// @remark 最初のキーより前と最後のキーより後では、それぞれの端の値を保ちます。
		/// @throws Error キーの数または時刻が範囲外の場合、または時刻が重複するか逆順の場合
		[[nodiscard]]
		constexpr ParticleCurve(std::initializer_list<Key> keys);

		/// @brief 指定した時刻の値を返します。
		/// @param progress 寿命に対する経過時間の割合。0～1 に制限します。
		/// @return その時刻の値。イージング関数が返す補間率は 0～1 の範囲外でもそのまま使います。
		[[nodiscard]]
		constexpr T operator ()(double progress) const;

	private:

		std::array<Key, 4> m_keys{};

		size_t m_count;

		EasingFunction m_easing = nullptr;
	};

	////////////////////////////////////////////////////////////////
	//
	//	ParticleStyle2D
	//
	////////////////////////////////////////////////////////////////

	/// @brief 2D パーティクルの描画設定
	/// @remark 各曲線を粒子ごとの経過時間の割合で評価します。例えば `.scaleY = { 6, 1 }, .alignToVelocity = true` で進行方向に長く伸びた火花が次第に短くなります。
	/// @remark 大きさの倍率は負の値を 0 とし、幅または高さが 0 の粒子は描画しません。
	/// @pre イージング関数の中で描画中の粒子群や描画設定を変更しないでください。
	struct ParticleStyle2D
	{
		/// @brief 幅と高さに共通の倍率
		ParticleCurve<double> scale = 1.0;

		/// @brief 回転前の幅にさらに掛ける倍率
		ParticleCurve<double> scaleX = 1.0;

		/// @brief 回転前の高さにさらに掛ける倍率
		ParticleCurve<double> scaleY = 1.0;

		/// @brief 不透明度の倍率。既定では寿命に向かって線形に消えます。最終的な不透明度は 0～1 に制限します。
		/// @remark 不透明度を下げても描画面積は変わりません。大きな火花が重なる場合は、
		/// `.scale = { 1, 0 }` も指定すると、消え際に粒子が縮んで描画面積を減らせます。
		ParticleCurve<double> alpha = { 1.0, 0.0 };

		/// @brief 粒子の色に掛ける RGBA の倍率。例えば `{ { 0, Palette::White }, { 0.1, Palette::Orange } }` で寿命の最初の 10% だけ色が変化します。
		ParticleCurve<ColorF> tint = Palette::White;

		/// @brief true のとき、上辺を進行方向に向けてから粒子の回転角を加えます。速度が 0 のときは回転角だけを使います。
		bool alignToVelocity = false;
	};
}

# include "detail/ParticleStyle2D.ipp"
