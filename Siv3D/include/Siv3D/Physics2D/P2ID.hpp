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
		struct P2IDAccess;
	}

	/// @brief 物体を所有せずに識別する ID。既定値は無効です。
	/// @remark `Format(id)` は `B1:2` のようにワールド識別子と物体の生成番号を表示します。
	/// @remark `body.draw(HSV{ body.localID() * 137.5 })` で物体を色分けできます。
	/// @see P2World::findBody()
	struct P2BodyID
	{
		/// @brief 物体を作成したワールドの識別子を返します。
		/// @return `P2World::clear()` の前後で異なる識別子。既定値では 0 です。
		[[nodiscard]]
		constexpr uint32 worldID() const noexcept;

		/// @brief ワールド内での物体の生成番号を返します。
		/// @return 物体ごとに 1 から単調増加する番号。既定値では 0 です。
		/// @remark 番号には欠番があり得ます。`P2World::clear()` で 1 から振り直します。
		[[nodiscard]]
		constexpr uint64 localID() const noexcept;

		/// @brief 同じワールドの同じ物体を識別する ID かを調べます。
		friend bool operator ==(const P2BodyID&, const P2BodyID&) noexcept = default;

	private:

		friend struct detail::P2IDAccess;

		uint32 m_low = 0;
		uint32 m_high = 0;
		uint32 m_world = 0;
	};

	/// @brief 物体 ID を文字列に変換します。
	/// @param formatData 文字列バッファ
	/// @param id 物体 ID
	void Formatter(FormatData& formatData, const P2BodyID& id);

	/// @brief 部品を所有せずに識別する ID。既定値は無効です。
	/// @remark `Format(id)` は `S1:2` のようにワールド識別子と部品の生成番号を表示します。
	/// @see P2World::findShape()
	struct P2ShapeID
	{
		/// @brief 部品を作成したワールドの識別子を返します。
		/// @return `P2World::clear()` の前後で異なる識別子。既定値では 0 です。
		[[nodiscard]]
		constexpr uint32 worldID() const noexcept;

		/// @brief ワールド内での部品の生成番号を返します。
		/// @return 部品ごとに 1 から単調増加する番号。既定値では 0 です。
		/// @remark 番号には欠番があり得ます。`P2World::clear()` で 1 から振り直します。
		[[nodiscard]]
		constexpr uint64 localID() const noexcept;

		/// @brief 同じワールドの同じ部品を識別する ID かを調べます。
		friend bool operator ==(const P2ShapeID&, const P2ShapeID&) noexcept = default;

	private:

		friend struct detail::P2IDAccess;

		uint32 m_low = 0;
		uint32 m_high = 0;
		uint32 m_world = 0;
	};

	/// @brief 部品 ID を文字列に変換します。
	/// @param formatData 文字列バッファ
	/// @param id 部品 ID
	void Formatter(FormatData& formatData, const P2ShapeID& id);

	/// @brief ジョイントを所有せずに識別する ID。既定値は無効です。
	/// @remark `Format(id)` は `J1:2` のようにワールド識別子とジョイントの生成番号を表示します。
	/// @see P2World::findJoint()
	struct P2JointID
	{
		/// @brief ジョイントを作成したワールドの識別子を返します。
		/// @return `P2World::clear()` の前後で異なる識別子。既定値では 0 です。
		[[nodiscard]]
		constexpr uint32 worldID() const noexcept;

		/// @brief ワールド内でのジョイントの生成番号を返します。
		/// @return ジョイントごとに 1 から単調増加する番号。既定値では 0 です。
		/// @remark 番号には欠番があり得ます。`P2World::clear()` で 1 から振り直します。
		[[nodiscard]]
		constexpr uint64 localID() const noexcept;

		/// @brief 同じワールドの同じジョイントを識別する ID かを調べます。
		friend bool operator ==(const P2JointID&, const P2JointID&) noexcept = default;

	private:

		friend struct detail::P2IDAccess;

		uint32 m_low = 0;
		uint32 m_high = 0;
		uint32 m_world = 0;
	};

	/// @brief ジョイント ID を文字列に変換します。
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

		uint32 m_world = 0;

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

# include "detail/P2ID.ipp"
