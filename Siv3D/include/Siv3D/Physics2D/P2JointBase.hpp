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
# include "../Colors.hpp"
# include "../Hertz.hpp"
# include "../PointsAndVectors.hpp"
# include <concepts>
# include <memory>
# include <type_traits>
# include <utility>

namespace s3d
{
	class P2JointRef;

	namespace detail
	{
		struct P2WorldState;
		struct P2WorldDetail;

		template <class Type>
		concept P2MutableJoint = (std::derived_from<Type, P2JointRef> && std::same_as<Type, std::remove_cv_t<Type>>);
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
	/// @remark 派生クラスを含め、無効な参照からの状態取得（`id()`、`localID()`、`isValid()`、`bool` への変換を除く）や設定変更は Error を送出します。
	/// @remark 同じワールドの空間検索中に設定を変更しようとすると Error を送出します。
	/// @remark モーター、ばね、制限の設定が変わると両端の物体を起こします。同じ設定を繰り返しても休眠を維持します。
	/// @remark ばねの周波数には `3.5_Hz` のような Hertz または Hz 単位の数値を指定できます。単精度で保持するため、取得値には丸め誤差が生じることがあります。
	/// @remark 長さは cm、角度は時計回りを正とする rad、力は kg·cm/s²、トルクは kg·cm²/s² です。入力は物理演算の範囲内の有限値とします。
	///
	/// @par 支点・スライダー・車輪・距離ジョイントのモーター
	/// `setMotor(speed, limit)` で正の上限を指定すると駆動を開始します。目標速度 0 は上限の範囲で制動します。
	/// `setMotorSpeed(speed)` は上限と有効状態を保って目標速度を変えます。支点と車輪では角速度（rad/s）、スライダーと距離では速度（cm/s）を指定します。
	/// 設定を保って駆動を止めるには `setMotorEnabled(false)`、再開には `setMotorEnabled(true)` を使います。
	/// 作成直後や `setMotor(speed, 0)` の後は上限が 0 です。この状態で有効化すると、設定や休眠状態を変えずに Error を送出します。
	///
	/// @par 設定のチェーン
	/// `slider.setSpring(4_Hz, 0.7).setLimits(-5, 5)` のように、ジョイントの種類を保ったまま設定を続けられます。
	/// 設定関数は左辺値に対して同じオブジェクトへの参照を、右辺値に対して同じ型の値を返します。
	/// 作成直後のジョイントは結果に所有権を移します。`P2JointRef` は非所有のままです。
	/// 設定は記述順に適用されます。途中で例外が発生しても、それまでの変更は取り消されません。
	class P2JointRef
	{
	public:

		/// @brief 同じジョイントへの参照をコピーします。
		P2JointRef(const P2JointRef&) noexcept = default;

		/// @brief 参照先の ID を返します。
		/// @return 失効後も元の ID を返します。空のハンドルでは `P2JointID{}` です。
		[[nodiscard]]
		P2JointID id() const noexcept;

		/// @brief ワールド内でのジョイントの生成番号を返します。
		/// @return `id().localID()` と同じ値。失効後も元の番号を返します。空のハンドルでは 0 です。
		/// @remark ジョイントの比較や検索には `id()` を使います。
		[[nodiscard]]
		uint64 localID() const noexcept;

		/// @brief 参照が有効かを調べます。
		/// @return 参照先のジョイントがワールドに存在する場合は true
		[[nodiscard]]
		bool isValid() const noexcept;

		/// @brief 参照が有効かを調べます。
		/// @return isValid() と同じ結果
		[[nodiscard]]
		explicit operator bool() const noexcept;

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
		/// @return 反力（kg·cm/s²）。スライダーの軸方向のばね力を含みます。
		/// @remark 反力と反トルクは直近の計算値です。更新途中の一時的な負荷を見逃すことがあるため、最大負荷による破断判定には使えません。
		/// 設定変更時にリセットされる場合があります。
		[[nodiscard]]
		Vec2 getReactionForce() const;

		/// @brief B に働く反トルクを返します。
		/// @return 反トルク（kg·cm²/s²）。支点ジョイントのばねトルクを含み、接続点の力によるモーメントは含みません。
		/// @remark 回転を固定して両端ともトルクで回転できなくなると、直前の値を 0 に戻します。
		/// スライダーでは、固定後も接続時の相対角からずれていると、次の更新で角度を戻そうとするトルクが報告されることがあります。
		/// @see getReactionForce(), P2BodyRef::setFixedRotation()
		[[nodiscard]]
		double getReactionTorque() const;

		/// @brief このジョイントの衝突設定を調べます。
		/// @return 接続先同士の衝突を許可している場合は true
		[[nodiscard]]
		bool getCollideConnected() const;

		/// @brief 接続先同士の衝突を許可するかを設定します。変更時に両端の物体を起こします。
		/// @param enabled 衝突を許可する場合は true
		/// @remark 許可しても、他のジョイントや衝突フィルターによる除外は有効です。センサーの検出には影響しません。
		/// @return `*this`
		template <detail::P2MutableJoint Self>
		Self& setCollideConnected(this Self& self SIV3D_LIFETIMEBOUND, bool enabled);

		/// @brief 接続先同士の衝突を許可するかを設定します。
		/// @param enabled 衝突を許可する場合は true
		/// @return 設定後のジョイントまたは非所有参照
		template <detail::P2MutableJoint Self> requires std::move_constructible<Self>
		Self setCollideConnected(this Self&& self, bool enabled);

		/// @brief ジョイントを太さ 1 cm で描画します。
		/// @param color ジョイントの色
		/// @return `*this`
		/// @see @ref p2joint_draw
		const P2JointRef& draw(const ColorF& color = Palette::White) const& SIV3D_LIFETIMEBOUND;

		/// @anchor p2joint_draw
		/// @brief ジョイントの接続点を円で示し、2 点を線で結びます。接続点間の距離が線の太さ以下なら円を 1 つだけ描きます。
		/// @param thickness 線の太さ（cm）。円の半径は太さの 2 倍です。0 以下では描画しません。
		/// @param color ジョイントの色
		/// @remark 可動範囲を設定したスライダーと車輪は範囲を線で、B 側の接続点を円で示します。ドラッグでは掴んだ点と現在の目標位置を結びます。
		/// @return `*this`
		/// @throws Error 描画時にジョイントが無効な場合
		/// @see P2DistanceJoint::drawSpring()
		const P2JointRef& draw(double thickness, const ColorF& color = Palette::White) const& SIV3D_LIFETIMEBOUND;

		/// @brief 一時オブジェクトのジョイントを太さ 1 cm で描画します。
		/// @param color ジョイントの色
		/// @see @ref p2joint_draw
		void draw(const ColorF& color = Palette::White) const&&;

		/// @brief 一時オブジェクトのジョイントを描画します。
		/// @param thickness 線の太さ（cm）。0 以下では描画しません。
		/// @param color ジョイントの色
		/// @see @ref p2joint_draw
		void draw(double thickness, const ColorF& color = Palette::White) const&&;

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

		void setCollideConnectedImpl(bool enabled);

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

# include "detail/P2JointBase.ipp"
