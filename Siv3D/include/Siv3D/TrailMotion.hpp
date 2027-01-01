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
# include <functional>
# include "Hertz.hpp"
# include "Trail.hpp"

namespace s3d
{
	/// @brief 時刻から一定の周期で点を生成する軌跡
	/// @remark 経過時間を秒で受け取る生成関数を所有します。最初の点は 1 周期後に生成します。
	/// 生成関数の実行中に同じ TrailMotion を変更しないでください。
	/// @code
	/// TrailMotion motion{ 500ms, 240_Hz };
	/// motion.setCenter({ 400, 300 }).setPositionFunction([](double t) { return Vec2{ 120, 0 }.rotated(6 * t); });
	///
	/// // 毎フレーム
	/// motion.update().draw(12, Palette::Cyan);
	/// @endcode
	class TrailMotion
	{
	public:

		/// @brief 生成する点。pos は中心からの相対位置です。色は Trail::add() と同じ精度で記録します。
		using Sample = Trail::Point;

		/// @brief 1 回の update() で生成する点の数の上限
		static constexpr int32 MaxSamplesPerUpdate = 1024;

		/// @brief 空の軌跡を作成します。
		/// @param lifeTimeSec 点の寿命（秒、0 以上）
		/// @param frequency 生成周波数（1 ～ 512 Hz に制限）
		[[nodiscard]]
		explicit TrailMotion(double lifeTimeSec = 0.5, Hertz frequency = 120_Hz) noexcept;

		/// @brief 空の軌跡を作成します。
		/// @param lifeTime 点の寿命（0 以上）
		/// @param frequency 生成周波数（1 ～ 512 Hz に制限）
		[[nodiscard]]
		explicit TrailMotion(const Duration& lifeTime, Hertz frequency = 120_Hz) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	setPositionFunction / setSampleFunction / setCenter
		//
		////////////////////////////////////////////////////////////////

		/// @brief 生成時刻（秒）から相対位置を求める関数に切り替えます。基準色は白、全幅は 1 です。
		/// @param function 位置を返す関数。空なら生成を停止します。
		/// @return `*this`
		TrailMotion& setPositionFunction(std::function<Vec2(double)> function) noexcept;

		/// @brief 生成時刻（秒）から相対位置、色、全幅をまとめて求める関数に切り替えます。
		/// @param function 点を返す関数。空なら生成を停止します。
		/// @return `*this`
		/// @remark 例えば `return TrailMotion::Sample{ path(t), color(t), 12.0 };` で幅 12 の点を記録できます。
		TrailMotion& setSampleFunction(std::function<Sample(double)> function) noexcept;

		/// @brief これから生成する点の位置に加えるオフセットを変更します。
		/// @param center 新しい中心座標
		/// @return `*this`
		TrailMotion& setCenter(Vec2 center) noexcept;

		/// @brief 中心座標を返します。
		[[nodiscard]]
		Vec2 getCenter() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	setFrequency / getFrequency / getTrail
		//
		////////////////////////////////////////////////////////////////

		/// @brief 生成周波数を設定します。周波数が変わると現在の時刻から新しい周期を数えます。
		/// @param frequency 生成周波数（1 ～ 512 Hz に制限）
		/// @remark 動き続ける軌跡の点数の目安は、周波数（Hz）× 寿命（秒）です。
		/// 多数の軌跡を描くときは、曲線が滑らかに見える範囲で周波数を下げると、点の生成と描画の負荷を抑えられます。
		/// @return `*this`
		TrailMotion& setFrequency(Hertz frequency) noexcept;

		/// @brief 生成周波数を返します。
		[[nodiscard]]
		Hertz getFrequency() const noexcept;

		/// @brief 記録した軌跡を返します。
		/// @return 内部の軌跡への参照
		[[nodiscard]]
		const Trail& getTrail() const& noexcept SIV3D_LIFETIMEBOUND;

		/// @brief 一時オブジェクトからの参照取得を禁止します。
		const Trail& getTrail() const&& = delete;

		////////////////////////////////////////////////////////////////
		//
		//	update / clear / restart / rebuildBounds
		//
		////////////////////////////////////////////////////////////////

		/// @brief 時間を進めて各周期の点を記録します。生成関数がない間も時刻と点の寿命は進みます。
		/// @param deltaSec 経過時間（秒、0 以上）
		/// @return `*this`
		/// @remark 次の生成時刻まで 0.5 ナノ秒以内なら、その点も今回の更新で生成します。
		/// @remark 1 回で MaxSamplesPerUpdate を超える場合は直近の分だけを新しい区間として生成します。
		/// 省略した点では関数を呼ばないため、乱数などを使うと分割して更新した場合と結果が異なります。
		TrailMotion& update(double deltaSec = Scene::DeltaTime());

		/// @brief 時間を進めて各周期の点を記録します。
		/// @param deltaTime 経過時間（0 以上）
		/// @return `*this`
		/// @see update(double)
		TrailMotion& update(const Duration& deltaTime);

		/// @brief 記録した軌跡を消去します。生成時刻と次の点までの時間は変わりません。
		/// @return `*this`
		TrailMotion& clear() noexcept;

		/// @brief 軌跡を消去し、時刻を 0 に戻します。設定や生成関数の内部状態は保持します。
		/// @return `*this`
		TrailMotion& restart() noexcept;

		/// @brief 記録した軌跡のカリング用の範囲を再計算します。
		/// @return `*this`
		/// @see Trail::rebuildBounds(), Trail::drawBounds()
		TrailMotion& rebuildBounds() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	draw
		//
		////////////////////////////////////////////////////////////////

		/// @brief 時間を進めずに軌跡を描画します。
		/// @param width 基準幅に掛ける倍率
		/// @param color 基準色に掛ける色
		/// @param style 軌跡の描画設定
		/// @return `*this`
		/// @see Trail::draw()
		const TrailMotion& draw(double width = 1.0, const ColorF& color = Palette::White, const TrailStyle& style = {}) const;

		/// @brief 点の基準幅と基準色でテクスチャ付きの軌跡を描画します。
		/// @param texture テクスチャ
		/// @param style 軌跡の描画設定
		/// @return `*this`
		const TrailMotion& draw(const Texture& texture, const TrailStyle& style = {}) const;

		/// @brief テクスチャ付きの軌跡を描画します。
		/// @param width 基準幅に掛ける倍率
		/// @param texture テクスチャ
		/// @param color 基準色に掛ける色
		/// @param style 軌跡の描画設定
		/// @return `*this`
		const TrailMotion& draw(double width, const Texture& texture, const ColorF& color = Palette::White, const TrailStyle& style = {}) const;

	private:

		Trail m_trail;
		std::function<Vec2(double)> m_positionFunction;
		std::function<Sample(double)> m_sampleFunction;
		Vec2 m_center{ 0, 0 };
		Hertz m_frequency;
		double m_origin = 0.0;
		double m_elapsed = 0.0;
		double m_rounding = 0.0;
	};
}

# include "detail/TrailMotion.ipp"
