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
# include "P2Types.hpp"
# include <memory>

namespace s3d
{
	namespace detail
	{
		struct P2WorldState;
		struct P2WorldDetail;
	}

	/// @brief ジョイントを所有せずに識別します。既定値は無効です。
	struct P2JointID
	{
		uint64 world = 0;
		uint32 index = 0;
		uint32 generation = 0;

		friend bool operator ==(const P2JointID&, const P2JointID&) = default;
	};

	/// @brief 物体を接続するときの共通設定
	struct P2JointSettings
	{
		/// @brief 接続した物体同士の衝突を許可します。
		/// @remark センサーの検出も除外するには、部品の衝突フィルターを使用してください。
		bool collideConnected = false;
	};

	/// @brief ジョイントの寿命を延ばさずに接続先や反力を調べる参照
	/// @remark 接続先のどちらかやジョイントを破棄すると失効します。無効な参照では ID と有効性の確認以外の操作で Error を送出します。
	/// @remark 長さは cm、角度は時計回りに rad、力は kg·cm/s²、トルクは kg·cm²/s² です。入力は有限で物理演算の範囲内とします。
	/// @remark モーターやばね、制限の設定を変えると両端を起こします。同じ設定を繰り返しても休眠を維持します。
	class P2JointRef
	{
	public:

		P2JointRef(const P2JointRef&) noexcept = default;

		/// @brief ジョイントの ID を返します。
		[[nodiscard]]
		P2JointID id() const noexcept;

		/// @brief ジョイントが存在するかを返します。
		[[nodiscard]]
		bool isValid() const noexcept;

		/// @brief 接続先 A の ID を返します。ドラッグの支点には無効な ID を返します。
		[[nodiscard]]
		P2BodyID getBodyA() const;

		/// @brief 接続先 B の ID を返します。ドラッグでは掴んだ物体の ID です。
		[[nodiscard]]
		P2BodyID getBodyB() const;

		/// @brief A 側の接続点の現在の世界座標を返します。
		[[nodiscard]]
		Vec2 getAnchorA() const;

		/// @brief B 側の接続点の現在の世界座標を返します。
		[[nodiscard]]
		Vec2 getAnchorB() const;

		/// @brief 更新後に B に働く反力を世界座標で返します。スライダーの軸方向のばね力は含みません。
		/// @remark 反力と反トルクは直近の解決時の値で、更新中の最大値ではありません。設定変更時にリセットされる場合があります。
		[[nodiscard]]
		Vec2 getReactionForce() const;

		/// @brief 更新後に B に働く反トルクを返します。支点ジョイントのばねトルクを含みます。接続点の力によるモーメントは含みません。
		/// @see getReactionForce()
		[[nodiscard]]
		double getReactionTorque() const;

		/// @brief このジョイントが接続先同士の衝突を許可しているかを返します。
		[[nodiscard]]
		bool getCollideConnected() const;

		/// @brief 接続先同士の衝突を許可するかを設定します。変更時に両端を起こします。
		/// @remark 許可しても、他のジョイントや衝突フィルターによる除外は有効です。
		void setCollideConnected(bool enabled);

	protected:

		[[nodiscard]]
		detail::P2WorldDetail& world() const;

		P2JointID m_id;

	private:

		friend class P2World;
		friend class P2Joint;

		P2JointRef() noexcept = default;
		P2JointRef(const std::shared_ptr<detail::P2WorldState>& state, P2JointID id) noexcept;
		P2JointRef& operator =(const P2JointRef&) = delete;

		std::shared_ptr<detail::P2WorldState> m_state;
	};

	/// @brief ジョイントを所有する型の共通操作
	/// @remark 所有者は移動専用です。破棄すると接続を解除します。接続先の物体の寿命は延ばしません。
	class P2Joint : public P2JointRef
	{
	public:

		P2Joint(const P2Joint&) = delete;
		P2Joint& operator =(const P2Joint&) = delete;

		/// @brief 接続を解除し、空のハンドルにします。既に失効していても呼び出せます。
		void reset() noexcept;

	protected:

		P2Joint() noexcept = default;
		P2Joint(P2Joint&& other) noexcept;
		P2Joint& operator =(P2Joint&& other) noexcept;
		~P2Joint();

	private:

		friend class P2World;

		P2Joint(const std::shared_ptr<detail::P2WorldState>& state, P2JointID id) noexcept;
	};

	/// @brief ドラッグの追従設定
	struct P2DragJointSettings
	{
		/// @brief 正のばね周波数（Hz）
		double frequency = 7.5;

		/// @brief 減衰比。0 以上で、1 が臨界減衰です。
		double dampingRatio = 1.0;

		/// @brief 正の最大ばね力（kg·cm/s²）。省略時は作成時の質量 × 12,000 cm/s² です。
		Optional<double> maxForce;
	};

	/// @brief 動的物体の掴んだ点を目標に追従させるジョイント
	/// @remark 目標は変更するまで維持します。`reset()` や物体の破棄により支点も消えます。
	class P2DragJoint final : public P2Joint
	{
	public:

		[[nodiscard]]
		P2DragJoint() noexcept = default;

		/// @brief 目標の世界座標を設定します。変更時に掴んだ物体を起こします。
		void setTarget(Vec2 target);

		/// @brief 最後に指定した目標の世界座標を返します。初期値は掴んだ点です。
		[[nodiscard]]
		Vec2 getTarget() const;

	private:

		friend class P2World;
		using P2Joint::P2Joint;
	};
}

template <>
struct std::hash<s3d::P2JointID>
{
	[[nodiscard]]
	size_t operator ()(const s3d::P2JointID& id) const noexcept
	{
		return s3d::Hash(id);
	}
};
