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
# include <memory>
# include "Metal.hpp"

namespace s3d
{
	// GPU で処理中のフレーム数と、再利用するフレームの番号を管理する。
	// フレームは同一の command queue に順番に送信すること。
	class MetalFrameContext
	{
	public:

		static constexpr size_t MaxInflightFrames = 3;

		MetalFrameContext();

		~MetalFrameContext();

		MetalFrameContext(const MetalFrameContext&) = delete;

		MetalFrameContext& operator =(const MetalFrameContext&) = delete;

		// 空き枠を取得し、このフレームで使用できるバッファ番号を返す。
		// 未送信の枠を保持していないときに呼ぶ。
		[[nodiscard]]
		size_t waitForFrame();

		// waitForFrame() の後に一度呼び、記録用のコマンドバッファを作成する。
		// 作成に失敗した場合は枠を返し、InternalEngineError を送出する。
		void beginFrame(MTL::CommandQueue* commandQueue);

		// 記録中のコマンドバッファを借用する。記録中でなければ nullptr。
		// 借用は送信・読み戻し・取消で終了する。送信は Context に任せること。
		[[nodiscard]]
		MTL::CommandBuffer* getCommandBuffer() const noexcept;

		// 記録中のフレームに完了通知を登録し、送信する。すべての encoder を終了してから呼ぶ。
		void submit();

		// 現在の記録を待機せず送信し、同じフレームを next で継続する。
		// next は同じ queue に確保済みの未使用バッファ。全 encoder を終了してから呼ぶ。
		// フレーム枠・番号・アップロード領域は進めない。現在のバッファの借用は終了する。
		void submitAndContinue(NS::SharedPtr<MTL::CommandBuffer> next);

		// 記録済みの GPU 操作を送信して完了を待ち、同じフレームの記録を継続する。
		// 全 encoder を終了してから呼ぶ。フレーム番号・取得枠・アップロード領域は進めない。
		// getCommandBuffer() の借用はこの呼び出しでも終了する。
		bool flushAndWait(MTL::CommandQueue* commandQueue);

		// 途中送信や同期読み戻しがあると、最後のバッファだけでは負荷を計れない。
		[[nodiscard]]
		bool hasIntermediateSubmission() const noexcept;

		// 未送信部分を破棄し、途中送信した部分の完了を待って枠を返す。
		// 取得した枠がなければ何もしない。
		// すべての encoder を終了してから呼ぶ。次の waitForFrame() は取り消した番号を返す。
		void cancel() noexcept;

		// 最後に送信したフレームの完了を待ち、正常完了なら true を返す。
		// 一度も送信していない場合は待機せず false を返す。
		bool waitForLastSubmittedFrame() const;

		// 未送信のフレームを取り消し、全フレームの GPU 完了とエラー記録を待つ。
		// 描画スレッドから、すべての encoder を終了し、新たな送信を停止して呼ぶこと。
		// Context 外で送信した転送などは待たない。ログ出力は reportErrors() で行う。
		void drain() noexcept;

		// 描画スレッドから呼び、完了通知が記録したエラーをログに出力する。
		// 前回の回収以降に記録された先頭のエラーと件数をまとめ、一度だけ出力する。
		void reportErrors();

		[[nodiscard]]
		dispatch_semaphore_t getSemaphore() const noexcept;

	private:

		void commit(bool releaseFrameSlot);

		struct CompletionState;

		std::shared_ptr<CompletionState> m_completionState;

		NS::SharedPtr<MTL::CommandBuffer> m_commandBuffer;

		NS::SharedPtr<MTL::CommandBuffer> m_lastSubmittedCommandBuffer;

		// 現在のフレームで最後に途中送信したバッファ。取消時の早すぎる再利用を防ぐ。
		NS::SharedPtr<MTL::CommandBuffer> m_lastPartialCommandBuffer;

		// 番号は送信時に進める。取り消した番号は次回も再利用する。
		size_t m_frameIndex = 1;

		uint64 m_submissionCount = 0;

		bool m_frameAcquired = false;

		bool m_hasIntermediateSubmission = false;
	};
}
