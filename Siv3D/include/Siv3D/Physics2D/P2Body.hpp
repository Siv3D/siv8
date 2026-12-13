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
# include "P2Events.hpp"
# include "P2PreparedShape.hpp"
# include "P2Geometry.hpp"
# include "P2Chain.hpp"
# include "../Array.hpp"
# include "../ColorHSV.hpp"
# include <memory>

namespace s3d
{
	namespace detail
	{
		struct P2WorldState;
		struct P2WorldDetail;
	}

	class P2World;

	/// @brief 物体が所有する部品への参照。物体が消えると無効になります。
	/// @remark 無効な参照では ID と有効性の確認だけができます。その他の操作は Error を送出します。
	class P2Shape
	{
	public:

		/// @brief 部品の ID を返します。
		[[nodiscard]]
		P2ShapeID id() const noexcept;

		/// @brief 部品が存在するかを返します。
		[[nodiscard]]
		bool isValid() const noexcept;

		/// @brief センサーであるかを返します。
		[[nodiscard]]
		bool isSensor() const;

		/// @brief この部品を構成する衝突判定用の子形状の数を返します。
		[[nodiscard]]
		size_t numChildren() const;

		/// @brief 部品の密度（kg/m²）を返します。
		[[nodiscard]]
		double getDensity() const;

		/// @brief 部品全体の密度（kg/m²）を変更し、物体の質量と重心を更新します。
		/// @remark 値が変わると物体を起こします。原点の速度を保つため、回転中に重心が移ると重心の速度も変わります。
		/// @throws Error 密度が負、線に 0 以外の密度を指定、または動的物体の質量が 0 になる場合
		void setDensity(double density);

		/// @brief 現在の摩擦係数、反発係数、接線速度などを返します。
		[[nodiscard]]
		P2Surface getSurface() const;

		/// @brief 部品の表面の性質を変更し、接触している物体を起こします。
		/// @param surface 新しい表面の性質
		/// @remark 既存の接触にも次の物理更新で反映されます。変更自体による接触終了や開始の通知はありません。
		/// @throws Error 摩擦係数、反発係数、転がり抵抗のいずれかが負の場合
		void setSurface(const P2Surface& surface);

		/// @brief 衝突する組み合わせの設定を返します。
		[[nodiscard]]
		P2Filter getFilter() const;

		/// @brief 衝突する組み合わせを変更します。接触中の相手との End と Begin が次の更新で同時に届くことがあります。
		void setFilter(P2Filter filter);

		/// @brief センサーが直前の物理更新で検出した相手を出力します。高速で通過した相手や既に破棄された相手も含みます。
		/// @remark 子形状の組ごとに出力するため、同じ相手が複数回現れることがあります。センサー以外では空になります。
		void getOverlaps(Array<P2ShapeInfo>& dst) const;

		/// @brief 部品の接触を出力します。
		void getContacts(Array<P2Contact>& dst) const;

	private:

		friend class P2BodyRef;

		P2Shape(const std::shared_ptr<detail::P2WorldState>& state, P2ShapeID id) noexcept;

		[[nodiscard]]
		detail::P2WorldDetail& world() const;

		std::shared_ptr<detail::P2WorldState> m_state;
		P2ShapeID m_id;
	};

	/// @brief 寿命を延ばさずに物体を操作する参照
	/// @remark 無効な参照では ID と有効性の確認だけができます。その他の操作は Error を送出します。
	/// @remark 部品の追加には P2World::createBody() と同じ形状の条件が適用されます。無効な形状や設定には Error を送出します。
	/// @remark 位置は cm、速度は cm/s、角度は rad、角速度は rad/s です。入力は有限で物理演算の範囲内とします。
	class P2BodyRef
	{
	public:

		P2BodyRef(const P2BodyRef&) noexcept = default;

		/// @brief 物体の ID を返します。
		[[nodiscard]]
		P2BodyID id() const noexcept;

		/// @brief 物体が存在するかを返します。
		[[nodiscard]]
		bool isValid() const noexcept;

		/// @brief 物体の種類を返します。
		[[nodiscard]]
		P2BodyType getType() const;

		/// @brief 物体の原点の世界座標を返します。
		[[nodiscard]]
		Vec2 getPos() const;

		/// @brief 回転を保って物体の原点を指定した位置へ瞬間移動します。
		/// @see setTransform()
		void setPos(Vec2 pos);

		/// @brief 時計回りの回転角を [−π, π] の範囲で返します。
		[[nodiscard]]
		double getAngle() const;

		/// @brief 物体の原点と回転角を変更します。移動経路上の衝突は判定しません。
		/// @remark 通常の速度は保ちます。目標追従中は追従を解除し、速度と角速度を 0 にします。
		/// @remark 移動前の接触相手を起こします。静的物体の移動時は移動先で接触する可能性のある動的物体も起こします。
		void setTransform(Vec2 pos, double angle);

		/// @brief 運動学的物体が物理更新ごとに追従する目標を設定します。
		/// @param pos 物体原点の目標位置（世界座標、cm）
		/// @param angle 目標の回転角（rad）
		/// @remark 目標の変更時に物体を起こします。速度制限や移動のロックなどで、1 回の更新では到達しないことがあります。
		/// @remark 目標は到着後も保持します。停止、瞬間移動、無効化、速度や角速度の設定で追従を解除します。
		/// @throws Error 有効な運動学的物体でない場合
		void setTargetTransform(Vec2 pos, double angle);

		/// @brief 目標追従を解除し、速度と角速度を 0 にします。追従中でなければ何もしません。
		void stopTarget();

		/// @brief 追従する目標が設定されているかを返します。
		[[nodiscard]]
		bool hasTarget() const;

		/// @brief 物体の重心の世界座標を返します。
		[[nodiscard]]
		Vec2 getWorldCenter() const;

		/// @brief 物体の重心の局所座標を返します。
		[[nodiscard]]
		Vec2 getLocalCenter() const;

		/// @brief 局所座標を世界座標に変換します。
		[[nodiscard]]
		Vec2 getWorldPoint(Vec2 localPoint) const;

		/// @brief 世界座標を局所座標に変換します。
		[[nodiscard]]
		Vec2 getLocalPoint(Vec2 worldPoint) const;

		/// @brief 重心の速度を返します。
		[[nodiscard]]
		Vec2 getVelocity() const;

		/// @brief 重心の速度を設定します。目標追従中は追従を解除して角速度も 0 にします。
		void setVelocity(Vec2 velocity);

		/// @brief 世界座標で指定した点での速度を返します。
		[[nodiscard]]
		Vec2 getVelocityAt(Vec2 worldPoint) const;

		/// @brief 角速度を返します。
		[[nodiscard]]
		double getAngularVelocity() const;

		/// @brief 角速度を設定します。目標追従中は追従を解除して重心の速度も 0 にします。
		void setAngularVelocity(double angularVelocity);

		/// @brief 質量（kg）を返します。
		[[nodiscard]]
		double getMass() const;

		/// @brief 重心回りの慣性モーメント（kg·cm²）を返します。
		[[nodiscard]]
		double getInertia() const;

		/// @brief 動的物体の重心に次の物理更新の間だけ力（kg·cm/s²）を加えます。
		void applyForce(Vec2 force);

		/// @brief 世界座標で指定した点に次の物理更新の間だけ力（kg·cm/s²）を加えます。
		void applyForceAt(Vec2 force, Vec2 point);

		/// @brief 次の物理更新の間だけトルク（kg·cm²/s²）を加えます。
		void applyTorque(double torque);

		/// @brief 動的物体の重心に力積（kg·cm/s）を加えます。
		void applyLinearImpulse(Vec2 impulse);

		/// @brief 世界座標で指定した点に力積（kg·cm/s）を加えます。
		void applyLinearImpulseAt(Vec2 impulse, Vec2 point);

		/// @brief 角力積（kg·cm²/s）を加えます。
		void applyAngularImpulse(double impulse);

		/// @brief 物体が起きているかを返します。
		[[nodiscard]]
		bool isAwake() const;

		/// @brief 物体を起こすか、休眠させます。接触でつながった物体にも影響します。
		void setAwake(bool awake);

		/// @brief 物理演算に参加しているかを返します。
		[[nodiscard]]
		bool isEnabled() const;

		/// @brief 物理演算への参加を切り替えます。
		void setEnabled(bool enabled);

		/// @brief 取り付けた部品の数を返します。1 つの部品に属する子形状はまとめて数えます。
		[[nodiscard]]
		size_t numShapes() const;

		/// @brief 追加順に部品を取得します。
		/// @param index 部品の番号（0 から）
		/// @throws Error 部品の番号が範囲外の場合
		/// @remark 先頭から順にたどります。繰り返し操作するときは返された P2Shape または ID を保持できます。
		[[nodiscard]]
		P2Shape shape(size_t index) const;

		/// @brief 最初に取り付けた部品を返します。
		/// @throws Error 部品がない場合
		[[nodiscard]]
		P2Shape shape() const;

		/// @brief 指定した部品を返します。
		/// @throws Error この物体の部品ではない場合
		[[nodiscard]]
		P2Shape shape(P2ShapeID id) const;

		/// @brief 局所座標で指定した円を追加し、部品の ID を返します。
		P2ShapeID addShape(const Circle& circle, const P2ShapeDef& def = {});

		/// @brief 局所座標で指定した長方形を追加し、部品の ID を返します。
		P2ShapeID addShape(const RectF& rect, const P2ShapeDef& def = {});

		/// @brief 局所座標で指定したカプセルを追加し、部品の ID を返します。
		P2ShapeID addShape(const P2Capsule& capsule, const P2ShapeDef& def = {});

		/// @brief 局所座標で指定した角丸長方形を追加し、部品の ID を返します。
		P2ShapeID addShape(const RoundRect& rect, const P2ShapeDef& def = {});

		/// @brief 局所座標で指定した三角形を追加し、部品の ID を返します。
		P2ShapeID addShape(const Triangle& triangle, const P2ShapeDef& def = {});

		/// @brief 局所座標で指定した四角形を追加し、部品の ID を返します。
		P2ShapeID addShape(const Quad& quad, const P2ShapeDef& def = {});

		/// @brief 局所座標で指定した両面の線分を追加し、部品の ID を返します。
		P2ShapeID addShape(const Line& line, const P2ShapeDef& def = {});

		/// @brief 局所座標で指定した折れ線を追加し、部品の ID を返します。
		P2ShapeID addShape(const P2Chain& chain, const P2ShapeDef& def = {});

		/// @brief 局所座標の多角形を 1 つの部品として追加します。
		/// @throws Error 形状または設定が不正な場合。物体の構成は変わりません。
		P2ShapeID addShape(const Polygon& polygon, const P2ShapeDef& def = {});

		/// @brief 局所座標の複数の多角形を 1 つの部品として追加します。
		/// @throws Error 形状または設定が不正な場合。物体の構成は変わりません。
		P2ShapeID addShape(const MultiPolygon& polygons, const P2ShapeDef& def = {});

		/// @brief 準備済みの形状を 1 つの部品として追加します。
		/// @throws Error 形状または設定が不正な場合。物体の構成は変わりません。
		P2ShapeID addShape(const P2PreparedShape& prepared, const P2ShapeDef& def = {});

		/// @brief 局所座標で指定した円形のセンサーを追加します。既定の密度は 0 です。
		P2ShapeID addSensor(const Circle& circle, P2ShapeDef def = {});

		/// @brief 局所座標で指定した長方形のセンサーを追加します。既定の密度は 0 です。
		P2ShapeID addSensor(const RectF& rect, P2ShapeDef def = {});

		/// @brief 局所座標で指定したカプセルをセンサーとして追加し、部品の ID を返します。
		P2ShapeID addSensor(const P2Capsule& capsule, P2ShapeDef def = {});

		/// @brief 局所座標で指定した角丸長方形をセンサーとして追加し、部品の ID を返します。
		P2ShapeID addSensor(const RoundRect& rect, P2ShapeDef def = {});

		/// @brief 局所座標で指定した三角形をセンサーとして追加し、部品の ID を返します。
		P2ShapeID addSensor(const Triangle& triangle, P2ShapeDef def = {});

		/// @brief 局所座標で指定した四角形をセンサーとして追加し、部品の ID を返します。
		P2ShapeID addSensor(const Quad& quad, P2ShapeDef def = {});

		/// @brief 局所座標で指定した両面の線分をセンサーとして追加し、部品の ID を返します。
		P2ShapeID addSensor(const Line& line, P2ShapeDef def = {});

		/// @brief 局所座標で指定した両面の折れ線をセンサーとして追加し、部品の ID を返します。
		P2ShapeID addSensor(const P2Chain& chain, P2ShapeDef def = {});

		/// @brief 局所座標の多角形を 1 つのセンサーとして追加します。既定の密度は 0 です。
		/// @throws Error 形状または設定が不正な場合。物体の構成は変わりません。
		P2ShapeID addSensor(const Polygon& polygon, P2ShapeDef def = {});

		/// @brief 局所座標の複数の多角形を 1 つのセンサーとして追加します。既定の密度は 0 です。
		/// @throws Error 形状または設定が不正な場合。物体の構成は変わりません。
		P2ShapeID addSensor(const MultiPolygon& polygons, P2ShapeDef def = {});

		/// @brief 準備済みの形状を 1 つのセンサーとして追加します。既定の密度は 0 です。
		/// @throws Error 形状または設定が不正な場合。物体の構成は変わりません。
		P2ShapeID addSensor(const P2PreparedShape& prepared, P2ShapeDef def = {});

		/// @brief 物体の接触を出力します。通知を有効にしていない部品も含みます。
		void getContacts(Array<P2Contact>& dst) const;

		/// @brief センサーを除く部品を現在の姿勢で描画します。線分と折れ線は画面上で約 1 ピクセルの幅になります。
		void draw(const ColorF& color = Palette::White) const;

		/// @brief センサーを除く部品の輪郭を描画します。
		/// @param thickness 線幅（cm）
		/// @param color 線の色
		void drawFrame(double thickness, const ColorF& color = Palette::White) const;

	private:

		friend class P2Body;
		friend class P2World;

		P2BodyRef() noexcept = default;
		P2BodyRef(const std::shared_ptr<detail::P2WorldState>& state, P2BodyID id) noexcept;
		P2BodyRef& operator =(const P2BodyRef&) = delete;
		[[nodiscard]]
		detail::P2WorldDetail& world() const;
		void drawShapes(double thickness, const ColorF& color) const;

		std::shared_ptr<detail::P2WorldState> m_state;
		P2BodyID m_id;
	};

	/// @brief 物体を所有する移動専用のハンドル
	/// @remark ハンドルを破棄すると物体もワールドから消えます。一時的な参照には ID や P2BodyRef を使えます。
	class P2Body final : public P2BodyRef
	{
	public:

		/// @brief 物体を所有しない空のハンドルを作成します。
		[[nodiscard]]
		P2Body() noexcept = default;

		P2Body(const P2Body&) = delete;
		P2Body& operator =(const P2Body&) = delete;
		P2Body(P2Body&& other) noexcept;
		P2Body& operator =(P2Body&& other) noexcept;
		~P2Body();

		/// @brief 物体を破棄して空のハンドルにします。
		void reset() noexcept;

	private:

		friend class P2World;
		P2Body(const std::shared_ptr<detail::P2WorldState>& state, P2BodyID id) noexcept;
	};
}
