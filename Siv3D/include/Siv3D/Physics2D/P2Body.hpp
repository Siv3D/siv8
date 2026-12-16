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
# include "P2BodyRef.hpp"

namespace s3d
{
	/// @brief 物体を所有する移動専用のハンドル
	/// @remark ハンドルを破棄すると、物体とその部品、接続していたジョイントがワールドから消えます。
	/// @remark 例えば `Array<P2Body>` から要素を削除すると、その物体も消えます。物体を所有せずに参照するには ID や P2BodyRef を使います。
	/// @remark 空間検索のコールバック中は、物体の破棄を列挙の終了まで延期します。
	/// @remark 生成後に `.setAngle(30_deg).setVelocity({ 100, 0 })` のように設定を続けられます。結果の物体を変数や配列に保持してください。
	/// @code
	/// P2World world;
	/// Array<P2Body> balls;
	/// balls << world.createDynamicCircle({ 400, 100 }, 20).setVelocity({ 100, 0 });
	/// const auto id = balls.back().id();
	/// Print << balls.back().localID(); // 1
	/// balls.clear();
	/// Print << world.findBody(id).has_value(); // false
	/// @endcode
	/// @see P2BodyRef, P2World::findBody()
	class [[nodiscard]]
	P2Body final : public P2BodyRef
	{
	public:

		/// @brief 物体を所有しない空のハンドルを作成します。
		[[nodiscard]]
		P2Body() noexcept = default;

		/// @brief 物体の所有権はコピーできません。
		P2Body(const P2Body&) = delete;

		/// @brief 物体の所有権はコピー代入できません。
		P2Body& operator =(const P2Body&) = delete;

		/// @brief 物体の所有権を移します。物体の ID や既存の参照は変わりません。
		/// @param other 移動元のハンドル。移動後は空になります。
		P2Body(P2Body&& other) noexcept;

		/// @brief 現在所有する物体を破棄し、別の物体の所有権を受け取ります。
		/// @param other 移動元のハンドル。移動後は空になります。自分自身からの移動では何もしません。
		/// @return `*this`
		P2Body& operator =(P2Body&& other) noexcept;

		/// @brief 所有している物体を破棄します。
		~P2Body();

		/// @brief 物体を破棄して空のハンドルにします。
		/// @remark すでに空の場合やワールドが破棄された後も呼び出せます。
		void reset() noexcept;

	private:

		friend class P2World;
		P2Body(const std::shared_ptr<detail::P2WorldState>& state, P2BodyID id) noexcept;
	};
}

# include "detail/P2Body.ipp"
