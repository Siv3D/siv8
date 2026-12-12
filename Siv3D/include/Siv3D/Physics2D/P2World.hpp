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
# include "P2Body.hpp"
# include "P2StepClock.hpp"
# include <functional>
# include <type_traits>
# include <utility>

namespace s3d
{
	namespace detail
	{
		template <class F, class Context>
		concept P2Callback = (std::is_copy_constructible_v<std::decay_t<F>>
			&& std::is_nothrow_invocable_r_v<bool, const std::decay_t<F>&, const Context&>);
	}

	/// @brief m・kg・s・rad を使う 2D 物理ワールド
	/// @remark 同じワールドの更新、照会、物体の操作と破棄は直列に行ってください。
	/// @remark 作成した P2Body を保持している間だけ物体が存在します。ワールドを破棄すると全物体が無効になります。
	class P2World
	{
	public:

		/// @brief 指定した設定で物理ワールドを作成します。
		/// @throws Error 設定が範囲外、またはワールドを作成できない場合
		[[nodiscard]]
		explicit P2World(const P2WorldSettings& settings = {});

		P2World(const P2World&) = delete;
		P2World& operator =(const P2World&) = delete;
		P2World(P2World&&) noexcept;
		P2World& operator =(P2World&&) noexcept;
		~P2World();

		/// @brief 全物体と通知を破棄します。重力などの設定と登録した判定関数を維持します。
		void clear();

		/// @brief ワールド内の物体数を返します。
		[[nodiscard]]
		size_t numBodies() const;

		/// @brief ID を使って物体を参照します。
		/// @return 対象が存在しない場合や別のワールドの ID の場合は `none`
		[[nodiscard]]
		Optional<P2BodyRef> findBody(P2BodyID id) const;

		/// @brief 重力加速度（m/s²）を返します。
		[[nodiscard]]
		Vec2 getGravity() const;

		/// @brief 重力加速度（m/s²）を設定します。休眠中の物体は起こしません。
		void setGravity(Vec2 gravity);

		/// @brief ワールドと同じ周波数の時計を作成します。
		/// @param maxSteps 描画 1 フレームで追い付く物理更新回数の上限
		[[nodiscard]]
		P2StepClock makeClock(int32 maxSteps = 4) const;

		/// @brief 固定時間だけ物理演算を進め、今回の通知を返します。
		/// @return 次の更新、全消去、ワールドの移動または破棄まで有効な通知
		/// @throws Error 通知のコールバック中に再び更新した場合
		P2StepEvents step();

		/// @brief 固定時間だけ物理演算を進め、移動した物体の情報も出力します。
		/// @param moves 今回の移動と入眠の通知で上書きされる配列
		P2StepEvents step(Array<P2MoveEvent>& moves);

		/// @brief 接触の詳細を取得します。失効した ID には `none` を返します。
		[[nodiscard]]
		Optional<P2Contact> getContact(P2ContactID id) const;

		/// @brief 接触への応答を許可するかを決める関数を、最初の更新前に登録します。
		/// @param rule 通常の接触と連続衝突の候補に対し、応答する場合に true を返す関数
		/// @remark `useContactRule` を有効にした動的物体が対象です。休眠中は必要に応じて物体を起こしてください。
		/// @remark 関数はワールドが保持し、並列に実行することがあります。物理 API の呼び出しや外部状態の変更はできません。
		/// @remark コピー可能で、const オブジェクトから例外を送出せずに呼び出せる関数を指定してください。
		/// @throws Error ヌル関数ポインタを渡した場合、または最初の更新後に登録した場合
		template <class F> requires detail::P2Callback<F, P2ContactContext>
		void setContactRule(F&& rule);

		/// @brief 衝突候補を絞り込む関数を最初の更新前に登録します。
		/// @param filter 少なくとも片側で `enableCustomFiltering` を指定した候補について、許可する場合に true を返す関数
		/// @remark 既存の固体の接触は再評価されません。判定関数の制約は `setContactRule()` と同じです。
		/// @throws Error ヌル関数ポインタを渡した場合、または最初の更新後に登録した場合
		template <class F> requires detail::P2Callback<F, P2FilterContext>
		void setCustomFilter(F&& filter);

		/// @brief 世界座標の円から静的物体を作成します。
		[[nodiscard]]
		P2Body createStatic(const Circle& circle, const P2ShapeDef& def = {});

		/// @brief 世界座標の長方形から静的物体を作成します。
		[[nodiscard]]
		P2Body createStatic(const RectF& rect, const P2ShapeDef& def = {});

		/// @brief 世界座標の円から運動学的物体を作成します。
		[[nodiscard]]
		P2Body createKinematic(const Circle& circle, const P2ShapeDef& def = {});

		/// @brief 世界座標の長方形から運動学的物体を作成します。
		[[nodiscard]]
		P2Body createKinematic(const RectF& rect, const P2ShapeDef& def = {});

		/// @brief 世界座標の円の中心を原点とする動的物体を作成します。
		[[nodiscard]]
		P2Body createDynamic(const Circle& circle, const P2ShapeDef& def = {});

		/// @brief 世界座標の長方形の中心を原点とする動的物体を作成します。
		[[nodiscard]]
		P2Body createDynamic(const RectF& rect, const P2ShapeDef& def = {});

		/// @brief 局所座標で指定した円を持つ物体を作成します。
		/// @throws Error 半径が正でない、動的物体の質量が正でない、または設定が不正な場合
		[[nodiscard]]
		P2Body createBody(const P2BodyDef& body, const Circle& circle, const P2ShapeDef& shape = {});

		/// @brief 局所座標で指定した長方形を持つ物体を作成します。
		/// @throws Error 幅または高さが正でない、動的物体の質量が正でない、または設定が不正な場合
		[[nodiscard]]
		P2Body createBody(const P2BodyDef& body, const RectF& rect, const P2ShapeDef& shape = {});

	private:

		std::shared_ptr<detail::P2WorldDetail> m_detail;

		[[nodiscard]]
		detail::P2WorldDetail& world() const;
		void registerContactRule(std::function<bool(const P2ContactContext&)> rule);
		void registerCustomFilter(std::function<bool(const P2FilterContext&)> filter);
	};
}

# include "detail/P2World.ipp"
