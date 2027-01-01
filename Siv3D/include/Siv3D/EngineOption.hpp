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
# include "Types.hpp"

namespace s3d
{
	/// @brief エンジンの起動時の設定
	/// @remark `Main.cpp` の名前空間スコープ（`Main()` の外）で、変更する項目ごとに 1 回だけ `SIV3D_SET()` で指定します。
	/// @remark 実行中には変更できません。
	struct EngineOption
	{
		/// @brief Direct3D 11 ドライバーの種類 (Windows 版)
		enum class D3D11Driver : uint8
		{
			/// @brief ハードウェア（デフォルト）
			Hardware,

			/// @brief ハードウェア (iGPU 優先)
			Hardware_FavorIntegrated,

			/// @brief WARP ドライバーを使用
			/// @remark やや実行が遅いですが、実行環境による影響を受けないドライバーです。
			WARP,

			/// @brief リファレンスドライバーを使用
			Reference
		};

		/// @brief 入力への反応とフレームの表示間隔の安定のどちらを優先するか
		/// @remark macOS 版では VSync が有効なときに適用されます。
		/// @remark 入力の反映を早めたい場合は `SIV3D_SET(EngineOption::FramePacing::LowLatency);` と指定します。
		enum class FramePacing : uint8
		{
			/// @brief 入力をすばやく画面に反映することを優先します。
			/// @remark 処理が急に重くなると、フレームの表示間隔が不均一になることがあります。
			/// @remark VSync が有効なときは、負荷が続くと表示間隔の安定を優先し、余裕が戻ると再び遅延を抑えます。
			LowLatency,

			/// @brief 処理が一時的に重くなったときも、表示間隔を一定に保つことを優先します（デフォルト）。
			/// @remark 入力が画面に反映されるまでの時間が長くなることがあります。
			Smooth
		};
	};

	namespace Internal
	{
		int32 SetEngineOption(EngineOption::D3D11Driver) noexcept;

		int32 SetEngineOption(EngineOption::FramePacing) noexcept;
	}
}

# define SIV3D_COMBINE_(X, Y) X##Y
# define SIV3D_COMBINE(X, Y) SIV3D_COMBINE_(X, Y)

// 空の名前空間定義で関数内・クラス内での使用を禁止し、変数宣言は呼び出し側の ; で終える。
# define SIV3D_SET(value) \
	namespace {} \
	[[maybe_unused]] const ::s3d::int32 SIV3D_COMBINE(siv3d_engine_option_, __COUNTER__) \
		= ::s3d::Internal::SetEngineOption(value)
