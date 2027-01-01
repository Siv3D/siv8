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
# include "AsyncTaskStatus.hpp"
# include "HTTPProgress.hpp"
# include "HTTPResponse.hpp"

namespace s3d
{
	namespace detail
	{
		struct HTTPTaskState;
		struct HTTPTaskFactory;
	}

	////////////////////////////////////////////////////////////////
	//
	//	AsyncHTTPTask
	//
	////////////////////////////////////////////////////////////////

	/// @brief 非同期 HTTP 通信と、1 回だけ取得できる結果を持つタスク
	/// @remark コピーはできません。同じタスクへの操作は直列に行ってください。
	class AsyncHTTPTask
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 通信を持たないタスクを作成します。
		[[nodiscard]]
		AsyncHTTPTask() = default;

		[[nodiscard]]
		AsyncHTTPTask(AsyncHTTPTask&&) noexcept = default;

		AsyncHTTPTask(const AsyncHTTPTask&) = delete;

		////////////////////////////////////////////////////////////////
		//
		//	(destructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 未完了なら中止を要求します。通信の完了を待ちません。
		~AsyncHTTPTask();

		////////////////////////////////////////////////////////////////
		//
		//	operator =
		//
		////////////////////////////////////////////////////////////////

		AsyncHTTPTask& operator =(const AsyncHTTPTask&) = delete;

		/// @brief 現在の通信の中止を要求し、別のタスクを受け取ります。
		/// @param other 移動元
		/// @return *this
		AsyncHTTPTask& operator =(AsyncHTTPTask&& other) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isValid
		//
		////////////////////////////////////////////////////////////////

		/// @brief 結果をまだ取得していない通信を持っているかを返します。
		/// @return 待機中、通信中、ファイル保存中、または結果を取得できる場合 true
		[[nodiscard]]
		bool isValid() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	status
		//
		////////////////////////////////////////////////////////////////

		/// @brief タスクの状態を返します。
		/// @return 空なら Invalid、待機中・通信中・ファイル保存中は Running、結果を取得できれば Ready
		[[nodiscard]]
		AsyncTaskStatus status() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isReady
		//
		////////////////////////////////////////////////////////////////

		/// @brief 待機せずに結果を取得できるかを返します。
		/// @return 失敗や中止を含め、未取得の結果があれば true
		[[nodiscard]]
		bool isReady() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	getProgress
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在の転送の進捗を返します。
		/// @return 追従先では新しい転送の進捗。空のタスクでは初期値
		/// @remark 受信完了後もファイル保存中の場合があります。結果の取得には isReady() を確認してください。
		[[nodiscard]]
		HTTPProgress getProgress() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	cancel
		//
		////////////////////////////////////////////////////////////////

		/// @brief 完了を待たずに中止を要求します。空のタスクや確定済みの結果には影響しません。
		/// @remark サーバーがすでに行った処理は取り消せません。
		/// @remark ファイル保存の確定開始後は中止できず、get() は保存の成否を反映した結果を返します。
		void cancel() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	get
		//
		////////////////////////////////////////////////////////////////

		/// @brief 完了を待って結果を取り出し、タスクを空にします。
		/// @return 通信結果。中止が成立した場合は Canceled、空のタスクでは InvalidRequest エラー
		/// @remark フレーム更新中は先に isReady() を確認してください。
		[[nodiscard]]
		HTTPResult get();

	private:

		friend struct detail::HTTPTaskFactory;

		std::shared_ptr<detail::HTTPTaskState> m_state;
	};
}
