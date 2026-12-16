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
# include "Common.hpp"
# include "Optional.hpp"
# include "Mat3x2.hpp"
# include "PredefinedYesNo.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	Transformer2D
	//
	////////////////////////////////////////////////////////////////

	/// @brief 2D 座標変換スコープオブジェクト
	/// @remark スコープ内の 2D 描画を変換し、必要に応じてカーソル座標を補正します。破棄時に以前の状態を復元します。
	/// @see @ref cursor_noninvertible_transform "逆変換できない場合のカーソル位置"
	class Transformer2D
	{
	public:

		/// @brief 座標変換の適用方法
		enum class Target : uint8
		{
			/// @brief ローカル座標変換行列スタックにプッシュ
			PushLocal,
			
			/// @brief カメラ座標変換行列スタックにプッシュ
			PushCamera,
			
			/// @brief ローカル座標変換行列を上書き
			SetLocal,
			
			/// @brief カメラ座標変換行列を上書き
			SetCamera,
		};

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief デフォルトコンストラクタ
		[[nodiscard]]
		Transformer2D() = default;

		/// @brief 2D 座標変換スコープオブジェクトを作成します。
		/// @param transform 2D 描画に適用する座標変換行列
		/// @param target 適用方法
		[[nodiscard]]
		Transformer2D(const Mat3x2& transform, Target target);

		/// @brief 2D 座標変換スコープオブジェクトを作成します。
		/// @param transform 2D 描画に適用する座標変換行列
		/// @param transformCursor カーソル座標を transform の変換前の座標系で取得する場合 `TransformCursor::Yes`, カーソル変換を変更しない場合 `TransformCursor::No`
		/// @param target 適用方法
		[[nodiscard]]
		explicit Transformer2D(const Mat3x2& transform, TransformCursor transformCursor = TransformCursor::No, Target target = Target::PushLocal);

		/// @brief 2D 座標変換スコープオブジェクトを作成します。
		/// @param graphics2DTransform 2D 描画に適用する座標変換行列
		/// @param cursorTransform カーソル補正に使う順方向の座標変換行列。座標取得時は合成行列の逆変換を使用します。
		/// @param target 適用方法
		[[nodiscard]]
		Transformer2D(const Mat3x2& graphics2DTransform, const Mat3x2& cursorTransform, Target target = Target::PushLocal);

		/// @brief ムーブコンストラクタ
		/// @param other 別の 2D 座標変換スコープオブジェクト
		[[nodiscard]]
		Transformer2D(Transformer2D&& other) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	(destructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief デストラクタ
		~Transformer2D();

		////////////////////////////////////////////////////////////////
		//
		//	(deleted)
		//
		////////////////////////////////////////////////////////////////

		Transformer2D(const Transformer2D&) = delete;

		Transformer2D& operator =(const Transformer2D&) = delete;

	private:

		Target m_target = Target::PushLocal;

		Optional<Mat3x2> m_oldTransform;
		
		Optional<Mat3x2> m_oldCursorTransform;

		void clear() noexcept;

		bool isPush() const noexcept;

		bool isLocal() const noexcept;

		bool isCamera() const noexcept;

		const Mat3x2& getGraphics2DTransform() const noexcept;

		const Mat3x2& getCursorTransform() const noexcept;

		void setGraphics2DTransform(const Mat3x2& transform) const;

		void setCursorTransform(const Mat3x2& transform) const;
	};
}
