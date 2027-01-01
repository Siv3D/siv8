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
# include <string>
# include <string_view>
# include <system_error>
# include <utility>
# include "Array.hpp"
# include "Blob.hpp"
# include "HTTPStatusCode.hpp"
# include "JSON.hpp"
# include "MemoryViewReader.hpp"
# include "Optional.hpp"
# include "Result.hpp"
# include "URL.hpp"

namespace s3d
{
	namespace detail
	{
		struct HTTPTaskState;
	}

	////////////////////////////////////////////////////////////////
	//
	//	HTTPHeaders
	//
	////////////////////////////////////////////////////////////////

	/// @brief HTTP 応答ヘッダ。名前を検索するときは ASCII の大文字と小文字を区別しません。
	/// @remark 検索結果は fields 内の値を参照します。ヘッダの変更や破棄で無効になることがあります。
	struct HTTPHeaders
	{
		/// @brief 名前と値のバイト列。同名のヘッダも結合せず受信順に保持します。
		Array<std::pair<std::string, std::string>> fields;

		/// @brief 最初に一致するヘッダの値を返します。
		/// @param name ヘッダ名（例 `"Retry-After"`）
		/// @return 値へのビュー。該当するヘッダがなければ none
		[[nodiscard]]
		Optional<std::string_view> first(std::string_view name) const& noexcept SIV3D_LIFETIMEBOUND;

		void first(std::string_view) const&& = delete;

		/// @brief 一致するすべてのヘッダの値を返します。
		/// @param name ヘッダ名（例 `"Set-Cookie"`）
		/// @return 受信順のビューの配列。該当するヘッダがなければ空
		[[nodiscard]]
		Array<std::string_view> all(std::string_view name) const& SIV3D_LIFETIMEBOUND;

		void all(std::string_view) const&& = delete;
	};

	////////////////////////////////////////////////////////////////
	//
	//	HTTPError
	//
	////////////////////////////////////////////////////////////////

	/// @brief HTTP リクエストの失敗の原因
	enum class HTTPErrorCode : uint8
	{
		InvalidRequest,       //!< メソッドや設定が不正
		InvalidURL,           //!< 接続先が不正または許可されていない
		InvalidHeader,        //!< ヘッダや認証情報が不正
		InvalidBody,          //!< 送信する本文が不正
		QueueFull,            //!< 受付上限に到達
		InitializationFailed, //!< 通信の初期化に失敗
		DNSFailed,            //!< 名前解決に失敗
		ConnectionFailed,     //!< 接続に失敗
		TLSFailed,            //!< TLS 接続または証明書の検証に失敗
		Timeout,              //!< 制限時間を超過
		Canceled,             //!< 通信を中止
		ProtocolError,        //!< 応答の形式が不正
		TransferFailed,       //!< 送受信が途中で失敗
		TooLarge,             //!< ヘッダまたは本文の上限を超過
		UnsupportedEncoding,  //!< 未対応の符号化
		OutputFailed,         //!< ファイルの保存に失敗
	};

	/// @brief HTTP リクエストが失敗した段階
	enum class HTTPErrorStage : uint8
	{
		Request,  //!< リクエストの準備
		Queue,    //!< 受付・待機
		Connect,  //!< 接続
		Transfer, //!< 送受信
		Output,   //!< ファイル保存
	};

	/// @brief HTTP リクエストの失敗。通信を完了できなかった場合でもサーバーで処理された可能性があります。
	struct HTTPError
	{
		HTTPErrorCode code = HTTPErrorCode::InvalidRequest;
		HTTPErrorStage stage = HTTPErrorStage::Request;

		/// @brief 最終応答のステータスコード。取得できなかった場合は none
		Optional<HTTPStatusCode> statusCode = none;

		/// @brief 失敗までに取得した最終応答のヘッダ
		HTTPHeaders headers{};

		/// @brief 一時ファイルの削除にも失敗した場合のエラー。通常はエラーなし
		std::error_code cleanupError{};
	};

	/// @brief HTTP リクエストの失敗の原因を表す列挙名を出力します。
	/// @param formatData 文字列バッファ
	/// @param value 失敗の原因
	void Formatter(FormatData& formatData, HTTPErrorCode value);

	/// @brief 応答本文の読み取りに失敗した原因
	enum class HTTPBodyError : uint8
	{
		Empty,       //!< 本文が空
		InvalidJSON, //!< JSON として解析できない
		NotInMemory, //!< 本文はファイルに保存済み
	};

	////////////////////////////////////////////////////////////////
	//
	//	HTTPResponse
	//
	////////////////////////////////////////////////////////////////

	/// @brief 受信が完了した HTTP 応答。4xx・5xx の場合もヘッダや本文を取得できます。
	class HTTPResponse
	{
	public:

		/// @brief 受信したデータを所有する応答を作成します。
		/// @param statusCode 最終応答のステータスコード
		/// @param headers 最終応答のヘッダ
		/// @param body 本文
		/// @param url 最終応答を返したリクエストの URL
		[[nodiscard]]
		HTTPResponse(HTTPStatusCode statusCode, HTTPHeaders headers, Blob body, URL url) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	Status
		//
		////////////////////////////////////////////////////////////////

		/// @brief ステータスコードを返します。列挙名がない値も保持します。
		[[nodiscard]]
		HTTPStatusCode getStatusCode() const noexcept;

		/// @brief ステータスコードを整数で返します。
		[[nodiscard]]
		int32 getStatusCodeInt() const noexcept;

		/// @brief ステータスコードが 200 かを返します。
		[[nodiscard]]
		bool isOK() const noexcept;

		/// @brief ステータスコードが 2xx かを返します。
		[[nodiscard]]
		bool isSuccessful() const noexcept;

		/// @brief ステータスコードが 3xx かを返します。304 も含みます。
		[[nodiscard]]
		bool isRedirect() const noexcept;

		/// @brief ステータスコードが 4xx かを返します。
		[[nodiscard]]
		bool isClientError() const noexcept;

		/// @brief ステータスコードが 5xx かを返します。
		[[nodiscard]]
		bool isServerError() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	Headers
		//
		////////////////////////////////////////////////////////////////

		/// @brief 最終応答のヘッダを参照します。中間応答とトレーラは含みません。
		[[nodiscard]]
		const HTTPHeaders& headers() const& noexcept SIV3D_LIFETIMEBOUND;

		void headers() const&& = delete;

		/// @brief 301・302・303・307・308 応答の Location を解決します。通信は行いません。
		/// @param allowedOrigin 許可する HTTPS オリジン（例 `U"https://example.com"`）
		/// @return オリジンが一致する転送先 URL。対象外の応答、Location の欠落・重複、不正な URL、オリジンの不一致では none
		[[nodiscard]]
		Optional<URL> getRedirectURL(URLView allowedOrigin) const;

		////////////////////////////////////////////////////////////////
		//
		//	Body
		//
		////////////////////////////////////////////////////////////////

		/// @brief 本文をファイルに保存できたかを返します。空のファイルを保存した場合も true です。
		[[nodiscard]]
		bool isSaved() const noexcept;

		/// @brief 保存したファイルの絶対パスを返します。未保存の場合は空の文字列です。
		[[nodiscard]]
		const FilePath& savedPath() const& noexcept SIV3D_LIFETIMEBOUND;

		void savedPath() const&& = delete;

		/// @brief メモリに受信した本文のバイト列を参照します。
		/// @remark isSaved() が true の場合、body() と bodyReader() のデータは空です。
		[[nodiscard]]
		const Blob& body() const& noexcept SIV3D_LIFETIMEBOUND;

		/// @brief 本文のバイト列をムーブして取り出します。
		[[nodiscard]]
		Blob body() && noexcept;

		void body() const&& = delete;

		/// @brief 本文をコピーせず先頭から読む Reader を返します。
		/// @remark Reader の使用中は応答を保持し、本文を移動しないでください。
		[[nodiscard]]
		MemoryViewReader bodyReader() const& noexcept SIV3D_LIFETIMEBOUND;

		void bodyReader() const&& = delete;

		/// @brief 本文を UTF-8 の JSON として解析します。
		/// @return 解析した JSON（null を含む）。ファイル保存済みの場合は NotInMemory、空の本文は Empty、解析できない場合は InvalidJSON
		/// @remark 呼び出すたびに解析します。複数の項目を読むときは戻り値を保持してください。
		/// @see JSON::Parse()
		[[nodiscard]]
		Result<JSON, HTTPBodyError> getAsJSON() const;

	private:

		friend struct detail::HTTPTaskState;

		HTTPStatusCode m_statusCode;
		HTTPHeaders m_headers;
		Blob m_body;
		URL m_url;
		FilePath m_savedPath;
	};

	/// @brief 受信を完了した応答、または完了できなかった原因。HTTP ステータスによる成功判定には HTTPResponse::isSuccessful() を使います。
	using HTTPResult = Result<HTTPResponse, HTTPError>;
}

# include "detail/HTTPResponse.ipp"
