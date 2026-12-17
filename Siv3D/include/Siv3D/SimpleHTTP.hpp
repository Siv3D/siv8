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
# include "AsyncHTTPTask.hpp"
# include "HTTPRequest.hpp"

/// @brief HTTP/1.1 の同期・非同期クライアント
/// @remark 通信はエンジンの動作中に開始します。別スレッドからの新規要求は Main() を終えるまでに停止してください。
/// @remark 既定では証明書とホスト名を検証する HTTPS を使い、リダイレクトには追従しません。
/// @remark プロキシ設定を使用せず直接接続します。Cookie を要求間で共有しません。
namespace s3d::SimpleHTTP
{
	////////////////////////////////////////////////////////////////
	//
	//	Send, SendAsync
	//
	////////////////////////////////////////////////////////////////

	/// @brief HTTP 要求を送ります。
	/// @param request 送信する要求。既定では絶対 HTTPS URL を指定します。
	/// @return 完全に受信した応答（4xx、5xx を含む）、または入力・通信エラー
	/// @remark 完了まで呼び出し元を止めます。フレーム更新中は SendAsync() を使ってください。
	/// @remark 通信に失敗してもサーバー側で処理された可能性があります。
	[[nodiscard]]
	HTTPResult Send(HTTPRequest request);

	/// @brief HTTP 要求を非同期で送ります。
	/// @param request 送信する要求。既定では絶対 HTTPS URL を指定します。
	/// @return 中止できるタスク。入力エラーもタスクの結果で返します。
	/// @remark 要求データはタスク側で保持します。破棄すると中止を要求します。
	/// @see Send
	[[nodiscard]]
	AsyncHTTPTask SendAsync(HTTPRequest request);

	////////////////////////////////////////////////////////////////
	//
	//	Get, GetAsync
	//
	////////////////////////////////////////////////////////////////

	/// @brief GET で本文を取得します。
	/// @param url 送信先の URL
	/// @param options 通信オプション
	/// @return HTTP 応答または入力・通信エラー
	/// @see Send
	[[nodiscard]]
	HTTPResult Get(URLView url, HTTPOptions options = {});

	/// @brief GET で本文を非同期に取得します。
	/// @param url 送信先の URL
	/// @param options 通信オプション
	/// @return 通信結果を取得するタスク
	/// @see SendAsync
	[[nodiscard]]
	AsyncHTTPTask GetAsync(URLView url, HTTPOptions options = {});

	////////////////////////////////////////////////////////////////
	//
	//	Post, PostAsync
	//
	////////////////////////////////////////////////////////////////

	/// @brief バイト列を POST します。
	/// @param url 送信先の URL
	/// @param body 送信するデータ。Content-Type の既定値は application/octet-stream です。
	/// @param options 通信オプション
	/// @return HTTP 応答または入力・通信エラー
	/// @see Send
	[[nodiscard]]
	HTTPResult Post(URLView url, Blob body, HTTPOptions options = {});

	/// @brief バイト列を非同期で POST します。
	/// @param url 送信先の URL
	/// @param body 送信するデータ。Content-Type の既定値は application/octet-stream です。
	/// @param options 通信オプション
	/// @return 通信結果を取得するタスク
	/// @see SendAsync
	[[nodiscard]]
	AsyncHTTPTask PostAsync(URLView url, Blob body, HTTPOptions options = {});

	////////////////////////////////////////////////////////////////
	//
	//	PostJSON, PostJSONAsync
	//
	////////////////////////////////////////////////////////////////

	/// @brief JSON を UTF-8 で POST します。
	/// @param url 送信先の URL
	/// @param json 送信する JSON。入れ子に無効な値があれば InvalidBody エラーです。
	/// @param options 通信オプション
	/// @return HTTP 応答または入力・通信エラー
	/// @see Send
	/// @remark 送信データへの変換は呼び出し時に行います。応答を JSON として読むには HTTPResponse::getAsJSON() を使います。
	[[nodiscard]]
	HTTPResult PostJSON(URLView url, const JSON& json, HTTPOptions options = {});

	/// @brief JSON を UTF-8 に変換し、非同期で POST します。
	/// @param url 送信先の URL
	/// @param json 送信する JSON。入れ子に無効な値があれば InvalidBody エラーです。
	/// @param options 通信オプション
	/// @return 通信結果を取得するタスク
	/// @see SendAsync
	/// @remark 送信データへの変換は呼び出し時に行います。応答を JSON として読むには HTTPResponse::getAsJSON() を使います。
	[[nodiscard]]
	AsyncHTTPTask PostJSONAsync(URLView url, const JSON& json, HTTPOptions options = {});
}
