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
# include "../PointsAndVectors.hpp"
# include "../Optional.hpp"
# include "../Result.hpp"
# include <memory>

namespace s3d
{
	namespace detail
	{
		struct P2PreparedData;
		struct P2Geometry;
	}

	/// @brief 物理形状を準備できなかった理由
	enum class P2ErrorCode : uint8
	{
		/// @brief 空の入力
		Empty,

		/// @brief 不正な輪郭
		InvalidPolygon,

		/// @brief 不正な穴
		InvalidHole,

		/// @brief 島の面積の重複
		OverlappingIslands,

		/// @brief 物理演算の精度に変換すると輪郭が変わる
		PrecisionLoss,

		/// @brief 三角形分割に失敗
		TriangulationFailed,

		/// @brief 分割後の境界または面積が不正
		InvalidPartition,

		/// @brief 物理演算で扱える凸片に分割できない
		Unrepresentable,

		/// @brief 1 つの島の頂点が多すぎる
		TooManyVertices,

		/// @brief 凸片が多すぎる
		TooManyPieces,
	};

	/// @brief 物理形状の準備に失敗した理由と、特定できた問題箇所
	struct P2Error
	{
		/// @brief 物理形状を準備できなかった理由
		P2ErrorCode code = P2ErrorCode::Empty;

		/// @brief 入力の多角形の番号（0 から）
		size_t island = 0;

		/// @brief 輪郭の番号（外周が 0、穴が 1 から）
		Optional<size_t> ring = none;

		/// @brief 輪郭内の頂点番号（0 から）。重複終点や直線上の中間点を整理した後の番号になることがあります。
		Optional<size_t> vertex = none;

		/// @brief 失敗した理由を説明する文字列を返します。
		/// @return 失敗理由と特定できた問題箇所を含むメッセージ
		[[nodiscard]]
		String message() const;
	};

	/// @brief 複数の物体やワールドで共有できる、描画用の輪郭と衝突判定用の凸片
	/// @remark コピー先と準備済みのデータを共有します。元の多角形を変更しても反映されません。
	/// @remark 局所座標は単精度で物理演算に使われます。寸法や質量の丸め誤差を小さくするには、輪郭の近くに原点を置いてください。
	/// @remark 1 つの島の頂点数は、外周と穴の合計で整理後 65,536 個までです。細い突起などは分割できない場合があります。
	/// @remark 世界座標の多角形を一度だけ配置する `world.createDynamicPolygon(polygon)` は穴を除いた面積重心を原点にします。
	/// 繰り返し配置する場合は、例えば次のように原点を指定して一度だけ準備し、その原点の配置先を `pos` に渡します。
	/// @code
	/// const Polygon block{ { 0, 0 }, { 100, 0 }, { 100, 50 }, { 50, 50 }, { 50, 100 }, { 0, 100 } };
	/// const auto piece = P2PreparedShape::Prepare(block, { 50, 50 });
	/// if (!piece) { throw Error{ piece.error().message() }; }
	///
	/// P2World world;
	/// Array<P2Body> blocks;
	/// for (int32 i = 0; i < 5; ++i)
	/// {
	///     blocks << world.createBody({ .type = P2Dynamic, .pos = { 100.0 + 120 * i, 100 } }, *piece);
	/// }
	/// @endcode
	/// @see P2World::createBody(), P2BodyRef::addShape(), P2BodyRef::addSensor()
	class P2PreparedShape
	{
	public:

		/// @brief 多角形の外周と穴から物理形状を準備します。
		/// @param polygon 入力の多角形（cm）
		/// @param origin 各頂点から引いて物体の局所原点とする位置（cm）
		/// @return 準備した形状。輪郭を保ったまま分割できない場合は `P2Error`
		/// @remark 描画用メッシュの頂点・インデックスは使用しません。原点の移動は単精度に変換する前に行います。
		[[nodiscard]]
		static Result<P2PreparedShape, P2Error> Prepare(const Polygon& polygon, Vec2 origin = { 0, 0 });

		/// @brief 面積が重ならない複数の多角形を、共通の原点を持つ 1 つの部品として準備します。
		/// @param polygons 各島の多角形（cm）
		/// @param origin すべての島の頂点から引く位置（cm）
		/// @return 準備した形状。1 つでも準備できなければ `P2Error`
		[[nodiscard]]
		static Result<P2PreparedShape, P2Error> Prepare(const MultiPolygon& polygons, Vec2 origin = { 0, 0 });

		/// @brief 衝突判定用の子形状の数を返します。
		[[nodiscard]]
		size_t numChildren() const noexcept;

		/// @brief 入力の多角形の数を返します。
		[[nodiscard]]
		size_t numIslands() const noexcept;

		/// @brief 指定した子形状が属する多角形の番号を返します。
		/// @param child 子形状の番号（0 から）
		/// @return 入力の多角形の番号（0 から）
		/// @throws Error 子形状の番号が範囲外の場合
		[[nodiscard]]
		size_t islandIndex(size_t child) const;

	private:

		friend struct detail::P2Geometry;

		explicit P2PreparedShape(std::shared_ptr<const detail::P2PreparedData> data) noexcept;

		std::shared_ptr<const detail::P2PreparedData> m_data;
	};
}
