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
# include <utility>
# include "Array.hpp"
# include "Blob.hpp"
# include "Duration.hpp"
# include "Optional.hpp"
# include "URL.hpp"

namespace s3d
{
	/// @brief HTTP リクエストのメソッド
	enum class HTTPMethod : uint8
	{
		Get,
		Head,
		Post,
		Put,
		Patch,
		Delete,
	};

	/// @brief リダイレクトの扱い
	enum class HTTPRedirect : uint8
	{
		None_,      //!< 転送先を取得せず、3xx 応答をそのまま返す
		SameOrigin, //!< GET・HEAD でスキーム・ホスト・実効ポートがすべて同じ場合に限り、最大 5 回追従する
	};

	/// @brief HTTP リクエストの設定
	struct HTTPOptions
	{
		/// @brief 追加するヘッダの名前と値の組。要求ヘッダの上限は 64 KiB です。
		/// @remark 改行や制御文字、Host や Content-Length など通信側が設定するヘッダは指定できません。
		/// @remark PostJSON() と PostJSONAsync() で Content-Type を指定する場合は `application/json` のみ使えます。
		Array<std::pair<String, String>> headers;

		/// @brief HTTPS 用の Bearer トークン。`Bearer ` を付けずに指定します。Authorization ヘッダとは併用できません。
		Optional<String> bearerToken = none;

		/// @brief 名前解決や TLS の処理を含む 1 回の接続の制限時間。0 より大きく 2,147,483,647 ミリ秒以下にします。
		Duration connectTimeout{ 10 };

		/// @brief 待ち行列やリダイレクトを含むリクエスト全体の制限時間。指定範囲は connectTimeout と同じです。
		Duration timeout{ 120 };

		/// @brief 受信する本文の上限（バイト）。HTTP エラーの応答にも適用します。
		uint64 maxResponseBytes = (16ull * 1024 * 1024);

		/// @brief リダイレクトの扱い
		HTTPRedirect redirects = HTTPRedirect::None_;

		/// @brief 暗号化されていない HTTP 接続を許可するか。認証情報や機密データを送らないでください。
		bool allowHTTP = false;
	};

	/// @brief URL・本文・設定を所有する HTTP リクエスト
	struct HTTPRequest
	{
		HTTPMethod method = HTTPMethod::Get;

		/// @brief 絶対 URL。通常は HTTPS を使います。ユーザー名やパスワードは含められません。
		URL url;

		/// @brief 送信するバイト列（上限 32 MiB）。GET・HEAD の場合は空にします。
		Blob body;

		HTTPOptions options;
	};
}
