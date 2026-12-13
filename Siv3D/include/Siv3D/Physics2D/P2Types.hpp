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
# include "../Common.hpp"
# include "../Hash.hpp"
# include "../PointVector.hpp"
# include "../Optional.hpp"

namespace s3d
{
	namespace detail
	{
		struct P2WorldDetail;
	}

	/// @brief 物体を所有せずに識別します。既定値は無効です。
	struct P2BodyID
	{
		uint64 world = 0;
		uint32 index = 0;
		uint32 generation = 0;

		friend bool operator ==(const P2BodyID&, const P2BodyID&) = default;
	};

	/// @brief 物体に取り付けた部品を識別します。既定値は無効です。
	struct P2ShapeID
	{
		uint64 world = 0;
		uint32 index = 0;
		uint32 generation = 0;

		friend bool operator ==(const P2ShapeID&, const P2ShapeID&) = default;
	};

	/// @brief 物体の種類
	enum class P2BodyType : uint8
	{
		/// @brief 動かない地形など
		Static,

		/// @brief 速度を指定して動かす床など
		Kinematic,

		/// @brief 力や衝突で動く物体
		Dynamic,
	};

	inline constexpr P2BodyType P2Static = P2BodyType::Static;
	inline constexpr P2BodyType P2Kinematic = P2BodyType::Kinematic;
	inline constexpr P2BodyType P2Dynamic = P2BodyType::Dynamic;

	/// @brief 固体の接触時に受け取る通知。`|` で併用できます。
	enum class P2Event : uint8
	{
		None = 0,
		Contact = 1,
		Hit = 2,
	};

	[[nodiscard]]
	constexpr P2Event operator |(const P2Event a, const P2Event b) noexcept
	{
		return static_cast<P2Event>(static_cast<uint8>(a) | static_cast<uint8>(b));
	}

	/// @brief 衝突する組み合わせ。互いの category と相手の mask に共通のビットがあるときに許可します。
	struct P2Filter
	{
		uint64 category = 1;
		uint64 mask = ~uint64{ 0 };

		/// @brief 同じ非ゼロのグループの固体同士はマスクよりも優先して正なら許可、負なら拒否します。
		int32 group = 0;
	};

	/// @brief 部品の表面の性質
	struct P2Surface
	{
		/// @brief 摩擦係数
		double friction = 0.6;

		/// @brief 反発係数
		double restitution = 0.0;

		/// @brief 転がり抵抗
		double rollingResistance = 0.0;

		/// @brief 接線方向の速度（cm/s）。両側の値を加算します。水平な床では正の値で上の物体を左へ運びます。
		double tangentSpeed = 0.0;

		/// @brief 摩擦・反発の合成関数に渡す材質 ID
		uint64 materialID = 0;
	};

	/// @brief 部品の生成設定
	struct P2ShapeDef
	{
		/// @brief 密度（kg/m²）。省略時は固体で 1、センサーで 0 です。線分と折れ線には 0 だけを指定できます。
		/// @remark 密度 1 の 100 cm 四方の箱の質量は 1 kg です。
		Optional<double> density;
		P2Surface surface;
		P2Filter filter;

		/// @brief 固体の片側以上で有効にすると通知されます。
		P2Event events = P2Event::None;

		/// @brief イベントや判定関数で参照できる任意の値
		uint64 tag = 0;

		/// @brief 他の物体を押し返さず、重なりを検出します。
		bool isSensor = false;

		/// @brief センサー側と検出される側の両方で有効にしてください。
		bool enableSensorEvents = true;

		/// @brief 衝突候補の絞り込みにワールドのカスタムフィルターを使います。
		bool enableCustomFiltering = false;
	};

	/// @brief 物体の生成設定。座標は右向きが +X、下向きが +Y、角度は時計回りが正です。
	struct P2BodyDef
	{
		P2BodyType type = P2Static;

		/// @brief 物体の原点の世界座標（cm）
		Vec2 pos{ 0, 0 };

		/// @brief 回転角（rad）
		double angle = 0.0;

		/// @brief 重心の初速度（cm/s）
		Vec2 velocity{ 0, 0 };

		/// @brief 初期角速度（rad/s）
		double angularVelocity = 0.0;

		double linearDamping = 0.0;
		double angularDamping = 0.0;
		double gravityScale = 1.0;

		/// @brief 休眠の判定に使う速度の閾値（cm/s）
		double sleepThreshold = 5.0;

		/// @brief 連続衝突判定を開始する移動量の目安。物体の大きさに対する比率です。
		double safetyFactor = 0.5;

		bool lockX = false;
		bool lockY = false;
		bool lockRotation = false;
		bool enableSleep = true;
		bool isAwake = true;
		bool isEnabled = true;

		/// @brief ほかの動的物体や運動学的物体との高速な衝突も検査します。相手も bullet の場合を除きます。
		bool isBullet = false;

		/// @brief 静止中などの接触面の再計算を省きます。
		bool enableContactRecycling = true;

		/// @brief 動的物体の全固体部品で衝突応答の判定関数を使います。接触面は再利用しません。
		bool useContactRule = false;
	};

	/// @brief 両側の係数と材質 ID から非負の係数を返す関数。並列に呼ばれることがあります。
	using P2MixingFunction = float (*)(float, uint64, float, uint64) noexcept;

	/// @brief 同じ規模のワールドを再び作るときのメモリ予約の目安
	/// @remark 既定値は予約なしです。取得元の物体やワールドを保持せず、破棄後も使用できます。
	/// @see P2World::getCapacityHint()
	struct P2WorldCapacity
	{
		friend bool operator ==(const P2WorldCapacity&, const P2WorldCapacity&) = default;

	private:

		friend class P2World;
		friend struct detail::P2WorldDetail;

		int32 m_staticShapes = 0;
		int32 m_dynamicShapes = 0;
		int32 m_staticBodies = 0;
		int32 m_dynamicBodies = 0;
		int32 m_contacts = 0;
		int32 m_arenaBytes = 0;

		size_t m_bodies = 0;
		size_t m_parts = 0;
		size_t m_children = 0;
		size_t m_composites = 0;
		size_t m_joints = 0;
		size_t m_targets = 0;
		size_t m_contactBegins = 0;
		size_t m_contactEnds = 0;
		size_t m_sensorBegins = 0;
		size_t m_sensorEnds = 0;
		size_t m_hits = 0;
	};

	/// @brief 物理ワールドの生成設定
	struct P2WorldSettings
	{
		/// @brief 重力加速度（cm/s²）
		Vec2 gravity{ 0, 980 };

		/// @brief 1 秒あたりの物理更新回数
		int32 frequency = 60;

		/// @brief 1 回の物理更新を分割する回数
		int32 subSteps = 4;

		/// @brief 呼び出し元を含めた計算スレッド数（1～32）
		int32 workerCount = 1;

		/// @brief 反発を適用する接近速度の閾値（cm/s）
		double restitutionThreshold = 100.0;

		/// @brief Hit イベントの接近速度の閾値（cm/s）
		double hitEventThreshold = 100.0;

		bool enableSleep = true;
		bool enableContinuous = true;

		/// @brief 省略時は両側の摩擦係数の幾何平均を使います。
		P2MixingFunction mixFriction = nullptr;

		/// @brief 省略時は両側の反発係数の大きいほうを使います。
		P2MixingFunction mixRestitution = nullptr;

		/// @brief ワールド作成時に物体や接触、通知などの領域を予約します。必要に応じて自動で拡張されます。
		P2WorldCapacity capacity{};
	};
}

template <>
struct std::hash<s3d::P2BodyID>
{
	[[nodiscard]]
	size_t operator ()(const s3d::P2BodyID& id) const noexcept
	{
		return s3d::Hash(id);
	}
};

template <>
struct std::hash<s3d::P2ShapeID>
{
	[[nodiscard]]
	size_t operator ()(const s3d::P2ShapeID& id) const noexcept
	{
		return s3d::Hash(id);
	}
};
