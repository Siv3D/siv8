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
# include "P2ID.hpp"
# include "../PointVector.hpp"
# include <memory>

namespace s3d
{
	namespace detail
	{
		struct P2WorldState;
		struct P2WorldDetail;
	}

	/// @brief 物体を接続するときの共通設定
	struct P2JointSettings
	{
		/// @brief 接続した物体同士の衝突を許可する場合は true
		/// @remark センサーの検出も除外するには、部品の衝突フィルターを使用してください。
		bool collideConnected = false;
	};

	/// @brief ジョイントの寿命を延ばさずに接続先や反力を調べる参照
	/// @remark ジョイント、接続先のいずれか、またはワールドを破棄すると失効します。
	/// @remark 派生クラスを含め、無効な参照からの状態取得（`id()`、`isValid()` を除く）や設定変更は Error を送出します。
	/// @remark 同じワールドの空間検索中に設定を変更しようとすると Error を送出します。
	/// @remark モーター、ばね、制限の設定が変わると両端の物体を起こします。同じ設定を繰り返しても休眠を維持します。
	/// @remark 長さは cm、角度は時計回りを正とする rad、力は kg·cm/s²、トルクは kg·cm²/s² です。入力は物理演算の範囲内の有限値とします。
	class P2JointRef
	{
	public:

		/// @brief 同じジョイントへの参照をコピーします。
		P2JointRef(const P2JointRef&) noexcept = default;

		/// @brief 参照先の ID を返します。
		/// @return 失効後も元の ID を返します。空のハンドルでは `P2JointID{}` です。
		[[nodiscard]]
		P2JointID id() const noexcept;

		/// @brief 参照が有効かを調べます。
		/// @return 参照先のジョイントがワールドに存在する場合は true
		[[nodiscard]]
		bool isValid() const noexcept;

		/// @brief 接続先 A の ID を返します。
		/// @return ドラッグの支点には無効な ID `P2BodyID{}` を返します。
		[[nodiscard]]
		P2BodyID getBodyA() const;

		/// @brief 接続先 B の ID を返します。ドラッグでは掴んだ物体の ID です。
		[[nodiscard]]
		P2BodyID getBodyB() const;

		/// @brief A 側の接続点の現在の世界座標（cm）を返します。
		[[nodiscard]]
		Vec2 getAnchorA() const;

		/// @brief B 側の接続点の現在の世界座標（cm）を返します。
		[[nodiscard]]
		Vec2 getAnchorB() const;

		/// @brief B に働く反力を世界座標で返します。
		/// @return 反力（kg·cm/s²）。スライダーの軸方向のばね力は含みません。
		/// @remark 反力と反トルクは直近の計算値です。更新中の最大値は保持せず、設定変更時にリセットされる場合があります。
		[[nodiscard]]
		Vec2 getReactionForce() const;

		/// @brief B に働く反トルクを返します。
		/// @return 反トルク（kg·cm²/s²）。支点ジョイントのばねトルクを含み、接続点の力によるモーメントは含みません。
		/// @see getReactionForce()
		[[nodiscard]]
		double getReactionTorque() const;

		/// @brief このジョイントの衝突設定を調べます。
		/// @return 接続先同士の衝突を許可している場合は true
		[[nodiscard]]
		bool getCollideConnected() const;

		/// @brief 接続先同士の衝突を許可するかを設定します。変更時に両端の物体を起こします。
		/// @param enabled 衝突を許可する場合は true
		/// @remark 許可しても、他のジョイントや衝突フィルターによる除外は有効です。センサーの検出には影響しません。
		void setCollideConnected(bool enabled);

	protected:

		/// @brief ジョイントが属するワールドを取得します。
		/// @throws Error ハンドルが空、またはワールドがすでに破棄されている場合
		[[nodiscard]]
		detail::P2WorldDetail& world() const;

		/// @brief 参照先のジョイントの ID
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

		/// @brief ジョイントの所有者はコピーできません。
		P2Joint(const P2Joint&) = delete;

		/// @brief ジョイントの所有者はコピー代入できません。
		P2Joint& operator =(const P2Joint&) = delete;

		/// @brief 接続を解除し、空のハンドルにします。既に失効していても呼び出せます。
		/// @remark 空間検索中はハンドルだけが直ちに空になり、最も外側の検索の終了時にジョイントが破棄されます。
		void reset() noexcept;

	protected:

		/// @brief 接続先を持たないジョイントを作成します。
		P2Joint() noexcept = default;

		/// @brief ジョイントの所有権を移します。
		/// @param other 移動元。移動後は空になります。
		P2Joint(P2Joint&& other) noexcept;

		/// @brief 現在の接続を解除し、別のジョイントの所有権を受け取ります。
		/// @param other 移動元。自身を代入した場合を除き、移動後は空になります。
		/// @return `*this`
		P2Joint& operator =(P2Joint&& other) noexcept;

		/// @brief 所有するジョイントの接続を解除します。
		/// @see reset()
		~P2Joint();

	private:

		friend class P2World;

		P2Joint(const std::shared_ptr<detail::P2WorldState>& state, P2JointID id) noexcept;
	};
}
