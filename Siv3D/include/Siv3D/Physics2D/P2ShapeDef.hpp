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
# include "../Optional.hpp"

namespace s3d
{
	/// @brief 固体同士の接触時に受け取る通知を選ぶビットマスク。`|` で併用できます。
	enum class P2EventMask : uint8
	{
		/// @brief 固体の接触と衝撃の通知を要求しません。
		None = 0,

		/// @brief 接触の開始と終了を通知します。
		Contact = 1,

		/// @brief 接近速度が `P2WorldSettings::hitEventThreshold` を超える衝撃を通知します。
		Hit = 2,
	};

	/// @brief 受け取る通知の種類を組み合わせます。
	/// @param a 通知の種類
	/// @param b 追加する通知の種類
	/// @return 両方の種類を含む設定
	[[nodiscard]]
	constexpr P2EventMask operator |(const P2EventMask a, const P2EventMask b) noexcept
	{
		return static_cast<P2EventMask>(static_cast<uint8>(a) | static_cast<uint8>(b));
	}

	/// @brief 衝突を許可するカテゴリとグループ
	/// @remark 通常は `(a.category & b.mask)` と `(b.category & a.mask)` がともに 0 以外のときに許可します。
	struct P2Filter
	{
		/// @brief この部品が属するカテゴリのビット集合
		uint64 category = 1;

		/// @brief 衝突を許可する相手のカテゴリのビット集合
		uint64 mask = ~uint64{ 0 };

		/// @brief 衝突グループ。固体同士が同じ正の値ならマスクにかかわらず許可し、同じ負の値なら拒否します。
		int32 group = 0;
	};

	/// @brief 部品の表面の性質
	/// @remark 例として `constexpr P2Surface rubber{ .friction = 0.8, .restitution = 0.6 };` を作ると、
	/// 作成時の `{ .surface = rubber }` と作成後の `shape.setSurface(rubber)` の両方に使えます。
	struct P2Surface
	{
		/// @brief 摩擦係数（0 以上）
		double friction = 0.6;

		/// @brief 反発係数（0 以上）
		double restitution = 0.0;

		/// @brief 転がり抵抗（0 以上）
		double rollingResistance = 0.0;

		/// @brief 接線方向の速度（cm/s）。両側の値を加算します。水平な床では正の値で上の物体を左へ運びます。
		double tangentSpeed = 0.0;

		/// @brief 摩擦・反発の合成関数に渡す材質 ID
		uint64 materialID = 0;

		/// @brief 反発を適用する法線方向の接近速度の閾値（cm/s、0 以上）
		/// @remark 接近速度が閾値を超えた接触点にだけ反発係数を適用します。衝撃の通知閾値には影響しません。
		/// 片側だけが指定した場合はその値、両側が指定した場合は小さい方を使います。
		/// 両側とも `none` の場合は `P2WorldSettings::restitutionThreshold` を使います。
		/// @remark 例えば `{ .restitution = 1.0, .restitutionThreshold = 10 }` で低速でも跳ね返すバンパーを作れます。
		Optional<double> restitutionThreshold;
	};

	/// @brief 部品の生成設定
	/// @remark 同じ設定を複数の物体の作成や部品の追加に使えます。
	/// 例えば `constexpr P2ShapeDef solid{ .density = 2, .surface = { .friction = 0.8 } };` を用意し、
	/// `world.createDynamicCircle({ 400, 100 }, 20, solid)` のように渡します。
	struct P2ShapeDef
	{
		/// @brief 密度（kg/m²、0 以上）。省略時は固体で 1、センサー・線分・折れ線で 0 です。
		/// @remark 線分と折れ線に指定できる密度は 0 のみです。
		/// @remark 密度 1 の 100 cm 四方の箱の質量は 1 kg です。
		Optional<double> density;

		/// @brief 摩擦、反発などの表面の性質
		P2Surface surface;

		/// @brief 衝突やセンサーの検出を許可する相手の条件
		P2Filter filter;

		/// @brief 受け取る通知の種類。固体の少なくとも片側で指定した種類が通知されます。
		/// @remark 接触と衝撃を両方受け取るには `P2EventMask::Contact | P2EventMask::Hit` を指定します。
		P2EventMask events = P2EventMask::None;

		/// @brief イベントや判定関数で参照できる任意の値
		uint64 tag = 0;

		/// @brief 他の物体を押し返さず、重なりを検出します。
		bool isSensor = false;

		/// @brief センサーによる検出を有効にします。センサーと検出される側の両方で有効にしてください。
		bool enableSensorEvents = true;

		/// @brief 衝突候補の絞り込みに `P2World::setCustomFilter()` で登録した関数を使います。
		bool enableCustomFiltering = false;

		/// @brief 密度だけを変更した生成設定を返します。
		/// @param newDensity 密度（kg/m²、0 以上）。`none` で部品の種類に応じた既定値に戻します。
		/// @return 表面の性質や衝突条件などを引き継いだ設定
		[[nodiscard]]
		constexpr P2ShapeDef withDensity(Optional<double> newDensity) const noexcept;

		/// @brief 表面の性質だけを差し替えた生成設定を返します。
		/// @param newSurface 新しい表面の性質。省略した項目には P2Surface の既定値を使います。
		/// @return 密度や衝突条件などを引き継いだ設定
		[[nodiscard]]
		constexpr P2ShapeDef withSurface(const P2Surface& newSurface) const noexcept;

		/// @brief 衝突フィルターだけを差し替えた生成設定を返します。
		/// @param newFilter 新しい衝突フィルター。省略した項目には P2Filter の既定値を使います。
		/// @return 密度や表面の性質、タグなどを引き継いだ設定
		[[nodiscard]]
		constexpr P2ShapeDef withFilter(const P2Filter& newFilter) const noexcept;

		/// @brief タグだけを変更した生成設定を返します。
		/// @param newTag イベントや判定関数で参照する値。0 でタグを既定値に戻します。
		/// @return 密度や表面の性質、衝突条件などを引き継いだ設定
		/// @remark 例えば `base.addCircle(pos, 56, solid.withTag(i + 1))` で、同じ材質の部品をタグで区別できます。
		[[nodiscard]]
		constexpr P2ShapeDef withTag(uint64 newTag) const noexcept;
	};
}

# include "detail/P2ShapeDef.ipp"
