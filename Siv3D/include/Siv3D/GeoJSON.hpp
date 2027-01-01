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
// Original author: torin (yurkth)
//-----------------------------------------------

# pragma once
# include "IReader.hpp"
# include "JSON.hpp"
# include "LineString.hpp"
# include "MultiPolygon.hpp"
# include "Result.hpp"

namespace s3d
{
	namespace detail
	{
		struct GeoJSONParser;
		struct GeoJSONConverter;
	}

	/// @brief GeoJSON オブジェクトの種類
	enum class GeoJSONType : uint8
	{
		Invalid,
		Point,
		MultiPoint,
		LineString,
		MultiLineString,
		Polygon,
		MultiPolygon,
		GeometryCollection,
		Feature,
		FeatureCollection,
	};

	void Formatter(FormatData& formatData, GeoJSONType value);

	/// @brief GeoJSON の読み込みまたは図形への変換に失敗した理由
	enum class GeoJSONErrorCode : uint8
	{
		/// @brief 入力の読み込みまたは JSON の解析に失敗
		LoadFailed,

		/// @brief オブジェクトの種類やメンバーが不正
		InvalidObject,

		/// @brief 座標の値や個数、リングの閉じ方が不正
		InvalidCoordinates,

		/// @brief GeometryCollection の入れ子が深すぎる
		TooDeep,

		/// @brief 座標変換や簡略化の設定が不正
		InvalidOptions,

		/// @brief 変換後の多角形が不正
		InvalidPolygon,

		/// @brief 外周とすべての穴の合計頂点数が上限を超えた
		TooManyVertices,

		/// @brief 三角形分割に失敗
		TriangulationFailed,

		/// @brief 描画用のインデックス数が上限を超えた
		TooManyIndices,
	};

	/// @brief GeoJSON の読み込み・変換時の診断情報
	/// @remark 入力データを破棄した後も利用できます。
	struct GeoJSONError
	{
		GeoJSONErrorCode code = GeoJSONErrorCode::InvalidObject;

		/// @brief 失敗理由
		String description;

		/// @brief 読み込んだファイルのパス。指定がないときは空文字列
		FilePath path;

		/// @brief 問題の箇所を示す JSON Pointer。ルートや位置が不明なときは空文字列
		String location;

		/// @brief 上限超過時の簡略化前の頂点数。閉じ点と連続重複点を除きます。
		size_t originalVertexCount = 0;

		/// @brief 上限超過時の簡略化後の頂点数
		size_t vertexCount = 0;

		/// @brief TooManyIndices の場合の三角形分割後のインデックス数
		size_t indexCount = 0;

		/// @brief 超過した頂点数またはインデックス数の上限
		size_t limit = 0;

		/// @brief 位置と理由をまとめたメッセージを返します。
		[[nodiscard]]
		String message() const;

		friend void Formatter(FormatData& formatData, const GeoJSONError& error);
	};

	/// @brief GeoJSON の座標から 2D 図形を作るときの設定
	/// @remark 各点を (経緯度 - origin) * scale で変換します。既定では北が上です。
	/// 変換後の各成分は Float2 の表現範囲に収まる必要があります。経度の折り返しは行いません。日付変更線をまたぐ図形は入力側で分割してください。
	struct GeoJSON2DOptions
	{
		/// @brief 原点にする経度と緯度。有限の値
		/// @remark 狭い地域を拡大する場合はその付近を原点にすると、描画用 Float2 の丸め誤差を抑えられます。
		Vec2 origin{ 0, 0 };

		/// @brief X, Y 方向の倍率。有限かつ各成分が 0 以外の値
		Vec2 scale{ 1, -1 };

		/// @brief 線や多角形の簡略化で許容する変換後の距離。有限の非負値。0 なら簡略化しません。
		/// @remark 面ごとに処理するため、隣接する面の境界がずれることがあります。
		double simplifyTolerance = 0.0;
	};

	/// @brief 1 本の線または 1 つのリングに対応する座標の範囲
	struct GeoJSONPart
	{
		/// @brief coordinates() での先頭位置
		size_t offset = 0;

		/// @brief 座標の個数。リングは閉じ点を含みます。
		size_t count = 0;

		/// @brief MultiPolygon 内の面のインデックス。それ以外は 0
		size_t polygonIndex = 0;

		/// @brief 各面の外周は 0、穴は 1 からの連番。線では 0
		size_t ringIndex = 0;
	};

	////////////////////////////////////////////////////////////////
	//
	//	GeoJSONGeometry
	//
	////////////////////////////////////////////////////////////////

	/// @brief GeoJSON の形状。座標と高度は入力順です。ビューはこの形状が有効な間だけ使用できます。
	class GeoJSONGeometry
	{
	public:

		/// @brief 形状の種類を返します。
		[[nodiscard]]
		GeoJSONType type() const noexcept;

		/// @brief 入力の bbox を元の軸順で返します。未指定なら空です。
		[[nodiscard]]
		std::span<const double> bbox() const noexcept SIV3D_LIFETIMEBOUND;

		/// @brief 経度・緯度の配列を返します。GeometryCollection では空です。geometries() で子をたどります。
		[[nodiscard]]
		std::span<const Vec2> coordinates() const noexcept SIV3D_LIFETIMEBOUND;

		/// @brief 高度が 1 つでもあれば coordinates() と同じ長さの配列、なければ空を返します。高度のない点は none です。
		[[nodiscard]]
		std::span<const Optional<double>> altitudes() const noexcept SIV3D_LIFETIMEBOUND;

		/// @brief 線またはリングごとの範囲を返します。点と GeometryCollection では空です。
		[[nodiscard]]
		std::span<const GeoJSONPart> parts() const noexcept SIV3D_LIFETIMEBOUND;

		/// @brief GeometryCollection 直下の形状を返します。それ以外は空です。
		[[nodiscard]]
		std::span<const GeoJSONGeometry> geometries() const noexcept SIV3D_LIFETIMEBOUND;

		/// @brief Point と MultiPoint の点を入力順に取り出します。
		/// @remark 各変換は GeometryCollection の子も再帰的に調べます。対象がなければ空の結果、失敗時は最初の診断を返します。
		[[nodiscard]]
		Result<Array<Vec2>, GeoJSONError> toPoints(const GeoJSON2DOptions& options = {}) const;

		/// @brief LineString と MultiLineString の線を取り出します。
		/// @see toPoints()
		[[nodiscard]]
		Result<Array<LineString>, GeoJSONError> toLineStrings(const GeoJSON2DOptions& options = {}) const;

		/// @brief Polygon と MultiPolygon の面を取り出します。
		/// @remark 穴を含め 1 面 65,535 頂点まで。向きと連続重複点を整理し、自己交差などの不正な面は診断を返します。
		/// 三角形分割を伴うため、繰り返し描画するときは結果を保持してください。輪郭線の描画には別の点数制限があります。
		/// @see toPoints()
		[[nodiscard]]
		Result<MultiPolygon, GeoJSONError> toMultiPolygon(const GeoJSON2DOptions& options = {}) const;

	private:

		friend struct detail::GeoJSONParser;
		friend struct detail::GeoJSONConverter;

		GeoJSONType m_type = GeoJSONType::Invalid;
		Array<double> m_bbox;
		Array<Vec2> m_coordinates;
		Array<Optional<double>> m_altitudes;
		Array<GeoJSONPart> m_parts;
		Array<GeoJSONGeometry> m_geometries;
		std::shared_ptr<const FilePath> m_path;
		std::string m_location;
	};

	////////////////////////////////////////////////////////////////
	//
	//	GeoJSONFeature
	//
	////////////////////////////////////////////////////////////////

	/// @brief 属性と形状を持つ 1 件の地物
	class GeoJSONFeature
	{
	public:

		/// @brief 入力の bbox。未指定なら空です。
		[[nodiscard]]
		std::span<const double> bbox() const noexcept SIV3D_LIFETIMEBOUND;

		/// @brief 文字列または数値の ID。未指定なら none です。
		[[nodiscard]]
		const Optional<JSON>& id() const noexcept SIV3D_LIFETIMEBOUND;

		/// @brief 属性のオブジェクトまたは JSON の null を返します。
		[[nodiscard]]
		const JSON& properties() const noexcept SIV3D_LIFETIMEBOUND;

		/// @brief 形状を返します。geometry が null なら nullptr です。
		[[nodiscard]]
		const GeoJSONGeometry* geometry() const noexcept SIV3D_LIFETIMEBOUND;

		/// @brief 地物の点を取り出します。形状が null なら空です。
		/// @see GeoJSONGeometry::toPoints()
		[[nodiscard]]
		Result<Array<Vec2>, GeoJSONError> toPoints(const GeoJSON2DOptions& options = {}) const;

		/// @brief 地物の線を取り出します。形状が null なら空です。
		/// @see GeoJSONGeometry::toLineStrings()
		[[nodiscard]]
		Result<Array<LineString>, GeoJSONError> toLineStrings(const GeoJSON2DOptions& options = {}) const;

		/// @brief 地物の面を取り出します。形状が null なら空です。
		/// @see GeoJSONGeometry::toMultiPolygon()
		[[nodiscard]]
		Result<MultiPolygon, GeoJSONError> toMultiPolygon(const GeoJSON2DOptions& options = {}) const;

	private:

		friend struct detail::GeoJSONParser;

		Array<double> m_bbox;
		Optional<JSON> m_id;
		JSON m_properties;
		GeoJSONGeometry m_geometry;
	};

	////////////////////////////////////////////////////////////////
	//
	//	GeoJSON
	//
	////////////////////////////////////////////////////////////////

	/// @brief GeoJSON（RFC 7946）の読み取り専用の文書。座標と属性は入力から独立して保持します。
	/// @remark 位置は 2 または 3 成分、bbox は 4 または 6 成分を受け付けます。空の coordinates は空形状です。
	/// GeometryCollection の入れ子は 64 段まで。多角形の妥当性と頂点数は図形への変換時に検査します。
	/// @remark Load(), Parse(), FromJSON() は失敗時に無効な文書を返します。診断が必要な場合は各 Result 版を使います。
	/// @code
	/// const GeoJSON map = GeoJSON::Load(U"example/geojson/japan.geojson");
	/// for (const auto& feature : map.features())
	/// {
	///     Print << feature.properties()[U"name_ja"].getString();
	/// }
	/// @endcode
	class GeoJSON
	{
	public:

		/// @brief 無効な文書を作成します。
		[[nodiscard]]
		GeoJSON() = default;

		/// @brief 有効な文書かを返します。
		[[nodiscard]]
		bool isValid() const noexcept;

		/// @brief 無効な文書かを返します。
		[[nodiscard]]
		bool isInvalid() const noexcept;

		/// @brief isValid() の結果を返します。
		[[nodiscard]]
		explicit operator bool() const noexcept;

		/// @brief ルートの種類。無効な文書では Invalid です。
		[[nodiscard]]
		GeoJSONType type() const noexcept;

		/// @brief 入力の bbox。未指定なら空です。日付変更線をまたぐ場合は西端の経度が東端より大きくなります。
		[[nodiscard]]
		std::span<const double> bbox() const noexcept SIV3D_LIFETIMEBOUND;

		/// @brief FeatureCollection の地物を入力順で返します。単体の Feature なら 1 件、それ以外は空です。
		/// @remark 戻り値はこの文書を参照します。
		[[nodiscard]]
		std::span<const GeoJSONFeature> features() const noexcept SIV3D_LIFETIMEBOUND;

		/// @brief ルートが単体の Geometry のときだけその形状を返します。それ以外は nullptr です。
		[[nodiscard]]
		const GeoJSONGeometry* geometry() const noexcept SIV3D_LIFETIMEBOUND;

		////////////////////////////////////////////////////////////////
		//
		//	Load
		//
		////////////////////////////////////////////////////////////////

		/// @brief ファイルを読み込みます。文字コードと構文は JSON::Load() に従います。
		[[nodiscard]]
		static GeoJSON Load(FilePathView path);

		/// @brief リーダーの現在位置から末尾まで読み込みます。失敗時も位置が進むことがあります。
		[[nodiscard]]
		static GeoJSON Load(IReader& reader);

		/// @brief リーダーの所有権を受け取って読み込みます。
		[[nodiscard]]
		static GeoJSON Load(std::unique_ptr<IReader> reader);

		/// @brief 一時リーダーから読み込みます。
		template <ReaderObject Reader>
		[[nodiscard]]
		static GeoJSON Load(Reader&& reader);

		/// @brief ファイルを読み込み、失敗時は最初の診断を返します。
		[[nodiscard]]
		static Result<GeoJSON, GeoJSONError> LoadResult(FilePathView path);

		/// @brief リーダーから読み込み、失敗時は最初の診断を返します。
		/// @see Load(IReader&)
		[[nodiscard]]
		static Result<GeoJSON, GeoJSONError> LoadResult(IReader& reader);

		/// @brief リーダーの所有権を受け取って読み込み、失敗時は最初の診断を返します。
		[[nodiscard]]
		static Result<GeoJSON, GeoJSONError> LoadResult(std::unique_ptr<IReader> reader);

		/// @brief 一時リーダーから読み込み、失敗時は最初の診断を返します。
		template <ReaderObject Reader>
		[[nodiscard]]
		static Result<GeoJSON, GeoJSONError> LoadResult(Reader&& reader);

		////////////////////////////////////////////////////////////////
		//
		//	Parse, FromJSON
		//
		////////////////////////////////////////////////////////////////

		/// @brief UTF-8 の JSON テキストを解析します。受け付ける構文は JSON::Parse() と同じです。
		[[nodiscard]]
		static GeoJSON Parse(std::string_view content);

		/// @brief UTF-32 の JSON テキストを解析します。
		[[nodiscard]]
		static GeoJSON Parse(StringView content);

		/// @brief UTF-8 の JSON テキストを解析し、失敗時は最初の診断を返します。
		[[nodiscard]]
		static Result<GeoJSON, GeoJSONError> ParseResult(std::string_view content);

		/// @brief UTF-32 の JSON テキストを解析し、失敗時は最初の診断を返します。
		[[nodiscard]]
		static Result<GeoJSON, GeoJSONError> ParseResult(StringView content);

		/// @brief 既存の JSON データから文書を作成します。
		[[nodiscard]]
		static GeoJSON FromJSON(const JSON& data);

		/// @brief 既存の JSON データから文書を作成し、失敗時は最初の診断を返します。
		[[nodiscard]]
		static Result<GeoJSON, GeoJSONError> FromJSONResult(const JSON& data);

	private:

		friend struct detail::GeoJSONParser;

		GeoJSONType m_type = GeoJSONType::Invalid;
		Array<double> m_bbox;
		Array<GeoJSONFeature> m_features;
		GeoJSONGeometry m_geometry;
	};
}

# include "detail/GeoJSON.ipp"
