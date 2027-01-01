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
# include <memory>
# include "Common.hpp"
# include "IEffect.hpp"
# include "Duration.hpp"
# include "PredefinedYesNo.hpp"
# include "Scene.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	EffectGroup
	//
	////////////////////////////////////////////////////////////////

	/// @brief 経過時間に応じて描画するエフェクトのグループ
	/// @remark 毎フレーム `effects.update();` で時間を進め、エフェクトを実行します。
	/// 時間が進むのは update() または advance() を呼んだときだけです。
	/// @remark コピー元とコピー先は同じグループを共有します。`std::move` を使っても共有されます。
	/// `effects.clear();` は共有中のエフェクトをすべて消去します。`effects = EffectGroup{};` は `effects` だけを新しいグループに切り替えます。
	/// @remark IEffect::getOrder() による順序指定が不要なら、`EffectGroup effects{ SortingEnabled::No };` で追加後の並べ替えを省けます。
	/// @par 固定刻みでの更新
	/// 物理更新ごとに `effects.advance(dt);` を呼び、そのステップで発生したエフェクトを追加します。
	/// 描画時に `effects.update(0s);` を 1 回呼ぶと、各エフェクトに追加後の経過時間が渡されます。
	class EffectGroup
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	DefaultMaxLifeTimeSec
		//
		////////////////////////////////////////////////////////////////

		/// @brief エフェクトの最大継続時間のデフォルト値（秒）
		static constexpr double DefaultMaxLifeTimeSec = 10.0;

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief エフェクトグループを作成します。
		/// @param sortingEnabled 描画順序のソートを有効にするか
		[[nodiscard]]
		explicit EffectGroup(SortingEnabled sortingEnabled);

		/// @brief エフェクトグループを作成します。
		/// @param maxLifeTimeSec このエフェクトグループでのエフェクトの最大継続時間（秒）
		/// @param sortingEnabled 描画順序のソートを有効にするか
		[[nodiscard]]
		EffectGroup(double maxLifeTimeSec = DefaultMaxLifeTimeSec, SortingEnabled sortingEnabled = SortingEnabled::Yes);

		/// @brief エフェクトグループを作成します。
		/// @param maxLifeTimeSec このエフェクトグループでのエフェクトの最大継続時間（秒）
		/// @param sortingEnabled 描画順序のソートを有効にするか
		[[nodiscard]]
		EffectGroup(const Duration& maxLifeTimeSec, SortingEnabled sortingEnabled = SortingEnabled::Yes);

		/// @brief 同じグループを共有します。
		EffectGroup(const EffectGroup&) noexcept = default;

		////////////////////////////////////////////////////////////////
		//
		//	(destructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief デストラクタ
		virtual ~EffectGroup() = default;

		////////////////////////////////////////////////////////////////
		//
		//	operator =
		//
		////////////////////////////////////////////////////////////////

		/// @brief 代入元と同じグループを共有します。
		EffectGroup& operator =(const EffectGroup&) noexcept = default;

		////////////////////////////////////////////////////////////////
		//
		//	operator ==
		//
		////////////////////////////////////////////////////////////////

		/// @brief 同じグループを共有しているかを返します。
		/// @remark エフェクトの有無を調べるには isEmpty() を使います。
		[[nodiscard]]
		friend bool operator ==(const EffectGroup&, const EffectGroup&) noexcept = default;

		////////////////////////////////////////////////////////////////
		//
		//	add
		//
		////////////////////////////////////////////////////////////////

		/// @brief エフェクトの所有権を受け取り、グループに追加します。
		/// @param effect 追加するエフェクト。ヌルの場合は追加しません。
		/// @param initialElapsedTimeSec 追加時点での経過時間（秒）。最大継続時間以上の場合は追加しません。
		/// @return *this
		/// @remark 追加後に進めた時間だけを初期値に加算します。実行中に追加したエフェクトは次の update() から実行します。
		const EffectGroup& add(std::unique_ptr<IEffect> effect, double initialElapsedTimeSec = 0.0) const;

		/// @brief エフェクトを構築してグループに追加します。
		/// @tparam IEffectType 追加するエフェクトの型
		/// @tparam ...Args コンストラクタ引数の型
		/// @param ...args コンストラクタ引数
		/// @return *this
		template <class IEffectType, class... Args>
			requires std::derived_from<IEffectType, IEffect>
		const EffectGroup& add(Args&&... args) const;

		/// @brief 関数オブジェクトを保持し、エフェクトとして追加します。
		/// @param f 経過時間（秒）を受け取り、継続する場合は true、終了する場合は false を返す関数
		/// @return *this
		/// @remark 例 `effects.add([pos](double t) { Circle{ pos, t * 100 }.drawFrame(2); return (t < 1.0); });`
		/// @remark 登録先のグループを値でキャプチャすると循環参照が生じます。
		/// 参照でキャプチャする場合は、実行時に参照先が有効であることを保証してください。
		template <class Fty>
			requires std::invocable<std::decay_t<Fty>&, double>
				&& std::same_as<std::invoke_result_t<std::decay_t<Fty>&, double>, bool>
				&& std::constructible_from<std::decay_t<Fty>, Fty>
		const EffectGroup& add(Fty&& f) const;

		////////////////////////////////////////////////////////////////
		//
		//	operator bool
		//
		////////////////////////////////////////////////////////////////

		/// @brief エフェクトグループがアクティブなエフェクトを持っているかを返します。
		/// @return アクティブなエフェクトがある場合 true, それ以外の場合は false
		[[nodiscard]]
		explicit operator bool() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isEmpty
		//
		////////////////////////////////////////////////////////////////

		/// @brief エフェクトグループがアクティブなエフェクトを持っていないかを返します。
		/// @return アクティブなエフェクトがない場合 true, それ以外の場合は false
		[[nodiscard]]
		bool isEmpty() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	size
		//
		////////////////////////////////////////////////////////////////

		/// @brief エフェクトグループでアクティブなエフェクトの個数を返します。
		/// @return アクティブなエフェクトの個数
		/// @remark 実行待ちのエフェクトも含みます。advance() で寿命に達したエフェクトは次の update() で取り除きます。
		[[nodiscard]]
		size_t size() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	pause
		//
		////////////////////////////////////////////////////////////////

		/// @brief このエフェクトグループの時間経過を一時停止します。
		void pause() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isPaused
		//
		////////////////////////////////////////////////////////////////

		/// @brief このエフェクトグループの時間経過が一時停止されているかを返します。
		/// @return 一時停止されている場合 true, それ以外の場合は false
		[[nodiscard]]
		bool isPaused() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	resume
		//
		////////////////////////////////////////////////////////////////

		/// @brief このエフェクトグループの時間経過が一時停止されている場合、再開します。
		void resume() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	setSpeed, getSpeed
		//
		////////////////////////////////////////////////////////////////

		/// @brief 次の update() や advance() から適用する時間の倍率を設定します。
		/// @param speed 渡した時間に掛ける倍率（1.0 で等速、0.5 で半速）
		/// @return *this
		const EffectGroup& setSpeed(double speed) const noexcept;

		/// @brief このエフェクトグループの時間経過の速さを返します。
		/// @return 時間経過の速さ
		[[nodiscard]]
		double getSpeed() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	setMaxLifeTime, getMaxLifeTime
		//
		////////////////////////////////////////////////////////////////

		/// @brief このエフェクトグループでのエフェクトの最大継続時間（秒）を設定します。
		/// @param maxLifeTimeSec このエフェクトグループでのエフェクトの最大継続時間（秒）
		/// @return *this
		const EffectGroup& setMaxLifeTime(double maxLifeTimeSec) const noexcept;

		/// @brief このエフェクトグループでのエフェクトの最大継続時間（秒）を設定します。
		/// @param maxLifeTimeSec このエフェクトグループでのエフェクトの最大継続時間（秒）
		/// @return *this
		const EffectGroup& setMaxLifeTime(const Duration& maxLifeTimeSec) const noexcept;

		/// @brief このエフェクトグループでのエフェクトの最大継続時間（秒）を返します。
		/// @return このエフェクトグループでのエフェクトの最大継続時間（秒）
		[[nodiscard]]
		double getMaxLifeTime() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	setOrderSortingEnabled, isOrderSortingEnabled
		//
		////////////////////////////////////////////////////////////////

		/// @brief このエフェクトグループでの描画順序のソートを有効化または無効化します。
		/// @param enabled 描画順序のソートを有効化する場合 true, 無効化する場合は false
		/// @return *this
		const EffectGroup& setOrderSortingEnabled(bool enabled) const noexcept;

		/// @brief このエフェクトグループでの描画順序のソートが有効化されているかを返します。
		/// @return 描画順序のソートが有効化されている場合 true, それ以外の場合は false
		[[nodiscard]]
		bool isOrderSortingEnabled() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	advance
		//
		////////////////////////////////////////////////////////////////

		/// @brief エフェクトを実行せずに時間だけを進めます。
		/// @param deltaSec 進める時間（秒）。0 以上の有限値
		/// @return *this
		/// @remark 一時停止中は時間が進みません。寿命の判定は次の update() で行います。
		/// @throws Error 時間が負の場合、または同じグループの update() の実行中に呼んだ場合
		const EffectGroup& advance(double deltaSec) const;

		/// @brief エフェクトを実行せずに時間だけを進めます。
		/// @param deltaTime 進める時間。0 以上の有限値
		/// @return *this
		/// @see advance(double) const
		const EffectGroup& advance(const Duration& deltaTime) const;

		////////////////////////////////////////////////////////////////
		//
		//	update
		//
		////////////////////////////////////////////////////////////////

		/// @brief 時間を進め、最大継続時間に達していない各エフェクトを実行します。
		/// @param deltaSec 進める時間（秒）。0 以上の有限値。省略時は Scene::DeltaTime()
		/// @remark 呼ぶたびに指定した時間が加算されます。一時停止中や `update(0s)` でも実行と終了判定を行います。
		/// 最大継続時間に達したエフェクトと、実行時に false を返したエフェクトは取り除きます。
		/// @throws Error 時間が負の場合、または同じグループの update() の実行中に呼んだ場合
		/// @exception ... エフェクトが送出した例外を呼び出し元に伝えます。時間の進行や実行済みの処理は取り消しません。
		void update(double deltaSec = Scene::DeltaTime()) const;

		/// @brief 指定した時間だけ進めてエフェクトを実行します。
		/// @param deltaTime 進める時間。0 以上の有限値
		/// @see update(double) const
		void update(const Duration& deltaTime) const;

		////////////////////////////////////////////////////////////////
		//
		//	clear
		//
		////////////////////////////////////////////////////////////////

		/// @brief このエフェクトグループ内の全てのエフェクトを、経過時間に関わらず消去します。
		/// @remark 実行中に呼ぶと、その回の update() の終了時に実行待ちのエフェクトも含めて消去します。
		void clear() const;

		////////////////////////////////////////////////////////////////
		//
		//	swap
		//
		////////////////////////////////////////////////////////////////

		/// @brief 別の EffectGroup と内容を交換します。
		/// @param other 別の EffectGroup
		void swap(EffectGroup& other) noexcept;

		/// @brief 2 つの EffectGroup を入れ替えます。
		/// @param lhs 一方の EffectGroup
		/// @param rhs もう一方の EffectGroup
		friend void swap(EffectGroup& lhs, EffectGroup& rhs) noexcept
		{
			lhs.swap(rhs);
		}

	private:

		struct Data;

		std::shared_ptr<Data> m_data;
	};
}

# include "detail/EffectGroup.ipp"
