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
# include "P2ShapeDef.hpp"
# include "P2Contact.hpp"
# include "../Array.hpp"
# include <memory>

namespace s3d
{
	namespace detail
	{
		struct P2WorldState;
		struct P2WorldDetail;
	}

	/// @brief 物体が所有する部品への参照。物体が消えると無効になります。
	/// @remark 無効な参照からの状態取得（`id()`、`isValid()` を除く）や設定変更は Error を送出します。
	/// @remark 空間検索のコールバック中に同じワールドの状態を変更しようとすると Error を送出します。
	class P2Shape
	{
	public:

		/// @brief 部品の ID を返します。
		/// @return 部品が失効した後も元の ID を返します。
		[[nodiscard]]
		P2ShapeID id() const noexcept;

		/// @brief 参照が有効かを調べます。
		/// @return 参照先の部品がワールドに存在する場合は true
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

		/// @brief 部品全体の密度を変更し、物体の質量と重心を更新します。
		/// @param density 新しい密度（kg/m²）
		/// @remark 値が変わると物体を起こします。原点の速度を保つため、回転中に重心が移ると重心の速度も変わります。
		/// @throws Error 密度が負の場合、線分や折れ線に 0 以外を指定した場合、または動的物体の質量が 0 になる場合
		void setDensity(double density);

		/// @brief 現在の摩擦係数、反発係数、接線速度などを返します。
		[[nodiscard]]
		P2Surface getSurface() const;

		/// @brief 部品の表面の性質を設定します。値が変わると接触している物体を起こします。
		/// @param surface 新しい表面の性質
		/// @remark 既存の接触にも次の物理更新で反映されます。変更自体による接触終了や開始の通知はありません。
		/// @throws Error 摩擦係数、反発係数、転がり抵抗のいずれかが負の場合
		void setSurface(const P2Surface& surface);

		/// @brief 衝突する組み合わせの設定を返します。
		[[nodiscard]]
		P2Filter getFilter() const;

		/// @brief 衝突する組み合わせを変更します。
		/// @param filter 部品全体に適用するフィルター
		/// @remark 接触中の相手との End と Begin が次の更新で同時に届くことがあります。
		void setFilter(P2Filter filter);

		/// @brief センサーが直前の物理更新で検出した相手を出力します。高速で通過した相手や既に破棄された相手も含みます。
		/// @param dst 検出した相手の情報で上書きする配列
		/// @remark 子形状の組ごとに出力するため、同じ相手が複数回現れることがあります。センサー以外では空になります。
		void getOverlaps(Array<P2ShapeInfo>& dst) const;

		/// @brief 部品の接触を出力します。
		/// @param dst 子形状ごとの接触情報で上書きする配列
		/// @remark 接触通知の設定にかかわらず取得できます。センサーの検出結果には getOverlaps() を使います。
		void getContacts(Array<P2Contact>& dst) const;

	private:

		friend class P2BodyRef;

		P2Shape(const std::shared_ptr<detail::P2WorldState>& state, P2ShapeID id) noexcept;

		[[nodiscard]]
		detail::P2WorldDetail& world() const;

		std::shared_ptr<detail::P2WorldState> m_state;
		P2ShapeID m_id;
	};
}
