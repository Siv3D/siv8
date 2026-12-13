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

namespace s3d
{
	struct FormatData;

	namespace detail
	{
		struct P2EventCodec;
	}

	/// @brief 物体を所有せずに識別する ID。既定値は無効です。
	/// @remark `Format(id)` は `B1:2:3` のようにワールド、インデックス、世代番号を表示します。
	/// `body.draw(HSV{ Hash(body.id()) % 360 })` で物体を色分けできます。色は重なることがあるため、物体の比較には ID を使います。
	/// @see P2World::findBody()
	struct P2BodyID
	{
		/// @brief 物体を作成したワールドの識別子。`P2World::clear()` の前後で異なります。
		uint64 world = 0;

		/// @brief ワールド内の物体のインデックス
		uint32 index = 0;

		/// @brief 同じインデックスを再利用した物体を区別する世代番号
		uint32 generation = 0;

		/// @brief ワールド、インデックス、世代番号がすべて等しいかを調べます。
		friend bool operator ==(const P2BodyID&, const P2BodyID&) = default;
	};

	/// @brief 物体 ID を文字列に変換します。
	/// @param formatData 文字列バッファ
	/// @param id 物体 ID
	void Formatter(FormatData& formatData, const P2BodyID& id);

	/// @brief 部品を所有せずに識別する ID。既定値は無効です。
	/// @see P2BodyRef::shape()
	struct P2ShapeID
	{
		/// @brief 部品を作成したワールドの識別子。`P2World::clear()` の前後で異なります。
		uint64 world = 0;

		/// @brief ワールド内の部品のインデックス
		/// @remark 部品を取得するには `body.shape(id)` を使います。`body.shape(id.index)` は物体内の番号として扱われます。
		uint32 index = 0;

		/// @brief 同じインデックスを再利用した部品を区別する世代番号
		uint32 generation = 0;

		/// @brief ワールド、インデックス、世代番号がすべて等しいかを調べます。
		friend bool operator ==(const P2ShapeID&, const P2ShapeID&) = default;
	};

	/// @brief 部品 ID を `S1:2:3` のようにワールド、インデックス、世代番号の順で文字列に変換します。
	/// @param formatData 文字列バッファ
	/// @param id 部品 ID
	void Formatter(FormatData& formatData, const P2ShapeID& id);

	/// @brief ジョイントを所有せずに識別する ID。既定値は無効です。
	/// @see P2World::findJoint()
	struct P2JointID
	{
		/// @brief ジョイントを作成したワールドの識別子。`P2World::clear()` の前後で異なります。
		uint64 world = 0;

		/// @brief ワールド内のジョイントのインデックス
		uint32 index = 0;

		/// @brief 同じインデックスを再利用したジョイントを区別する世代番号
		uint32 generation = 0;

		/// @brief ワールド、インデックス、世代番号がすべて等しいかを調べます。
		friend bool operator ==(const P2JointID&, const P2JointID&) = default;
	};

	/// @brief ジョイント ID を `J1:2:3` のようにワールド、インデックス、世代番号の順で文字列に変換します。
	/// @param formatData 文字列バッファ
	/// @param id ジョイント ID
	void Formatter(FormatData& formatData, const P2JointID& id);

	/// @brief 接触を識別する非所有 ID
	/// @remark 同じ形状の対でも、接触が作り直されると ID は変わります。詳細の取得には `P2World::getContact()` を使います。
	struct P2ContactID
	{
		/// @brief ワールドと接触の識別情報が等しいかを調べます。
		friend bool operator ==(const P2ContactID&, const P2ContactID&) noexcept = default;

		/// @brief 接触 ID を `C` で始まる表示用の文字列に変換します。
		/// @param formatData 文字列バッファ
		/// @param id 接触 ID
		friend void Formatter(FormatData& formatData, const P2ContactID& id);

	private:

		friend struct detail::P2EventCodec;
		friend struct std::hash<P2ContactID>;

		uint64 m_world = 0;

		uint32 m_values[3]{};
	};
}

/// @brief 物体 ID のハッシュ関数
template <>
struct std::hash<s3d::P2BodyID>
{
	/// @brief 物体 ID からハッシュ値を計算します。
	/// @param id 物体 ID
	/// @return ハッシュ値
	[[nodiscard]]
	size_t operator ()(const s3d::P2BodyID& id) const noexcept
	{
		return s3d::Hash(id);
	}
};

/// @brief 部品 ID のハッシュ関数
template <>
struct std::hash<s3d::P2ShapeID>
{
	/// @brief 部品 ID からハッシュ値を計算します。
	/// @param id 部品 ID
	/// @return ハッシュ値
	[[nodiscard]]
	size_t operator ()(const s3d::P2ShapeID& id) const noexcept
	{
		return s3d::Hash(id);
	}
};

/// @brief ジョイント ID のハッシュ関数
template <>
struct std::hash<s3d::P2JointID>
{
	/// @brief ジョイント ID からハッシュ値を計算します。
	/// @param id ジョイント ID
	/// @return ハッシュ値
	[[nodiscard]]
	size_t operator ()(const s3d::P2JointID& id) const noexcept
	{
		return s3d::Hash(id);
	}
};

/// @brief 接触 ID のハッシュ関数
template <>
struct std::hash<s3d::P2ContactID>
{
	/// @brief 接触 ID からハッシュ値を計算します。
	/// @param id 接触 ID
	/// @return ハッシュ値
	[[nodiscard]]
	size_t operator ()(const s3d::P2ContactID& id) const noexcept
	{
		return s3d::MixHash(id.m_world, s3d::Hash(id.m_values));
	}
};
