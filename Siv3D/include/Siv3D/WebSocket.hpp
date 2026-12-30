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
# include <span>
# include <string>
# include <string_view>
# include <utility>
# include <variant>
# include "Array.hpp"
# include "Blob.hpp"
# include "Duration.hpp"
# include "HTTPStatusCode.hpp"
# include "Optional.hpp"
# include "Result.hpp"
# include "URL.hpp"

namespace s3d
{
	class JSON;

	namespace detail
	{
		struct WebSocketState;
	}

	/// @brief WebSocket の接続状態
	enum class WebSocketStatus : uint8
	{
		Invalid,    //!< 空のハンドル
		Connecting, //!< 接続中
		Open,       //!< 開通
		Closing,    //!< 終了処理中
		Closed,     //!< 終了（接続失敗を含む）
	};

	/// @brief WebSocket の操作に失敗した原因
	enum class WebSocketErrorCode : uint8
	{
		InvalidURL,           //!< URL が不正、または許可されていない
		InvalidOptions,       //!< ヘッダ、サブプロトコル、期限、上限の設定が不正
		InitializationFailed, //!< 通信を初期化できない
		ConnectionLimit,      //!< 接続の受付上限に到達
		ConnectionFailed,     //!< 接続できない
		TLSFailed,            //!< TLS 接続または証明書の検証に失敗
		HandshakeFailed,      //!< ハンドシェイクまたはサブプロトコルの合意に失敗
		Timeout,              //!< 接続または終了の制限時間を超過
		ProtocolError,        //!< 受信データが不正
		ConnectionLost,       //!< 通信が途中で失敗
		MessageTooLarge,      //!< 1 通のサイズ上限を超過
		ReceiveQueueFull,     //!< 受信キューの上限を超過したため終了
		NotOpen,              //!< 送信時に開通していない
		InvalidText,          //!< 送信テキストが不正
		InvalidJSON,          //!< JSON を送信用に変換できない
		SendQueueFull,        //!< 送信キューに空きがない
	};

	/// @brief WebSocket の操作に失敗した原因の列挙名を出力します。
	void Formatter(FormatData& formatData, WebSocketErrorCode value);

	/// @brief WebSocket の終了のきっかけ
	enum class WebSocketCloseOrigin : uint8
	{
		Local,    //!< close() で終了
		Peer,     //!< 相手からの Close を受信
		Canceled, //!< 中止
		Error,    //!< 接続、通信または終了処理に失敗
	};

	/// @brief WebSocket の接続設定。時間とサイズ・件数の上限には正の値を指定します。
	/// @remark 各制限時間は 2,147,483,647 ミリ秒以下、追加ヘッダとサブプロトコルは区切りを含めて合計 64 KiB 以下です。
	struct WebSocketOptions
	{
		/// @brief 接続時に追加するヘッダ。印字可能な ASCII を使用し、同名の重複や Host、Cookie、Authorization、Sec-WebSocket-* などの予約ヘッダは指定できません。
		Array<std::pair<String, String>> headers;

		/// @brief 希望順のサブプロトコル。指定すると、相手が候補から 1 つ選ばなければ接続に失敗します。
		Array<String> protocols;

		/// @brief 受付から開通までの制限時間。接続後の無通信時間には適用しません。
		Duration connectTimeout{ 10 };

		/// @brief 先行する送信を含む終了処理の制限時間
		Duration closeTimeout{ 5 };

		/// @brief 送受信各 1 通の上限（バイト）。maxQueuedBytes 以下にします。
		size_t maxMessageBytes = (1024 * 1024);

		/// @brief 送信中を含む送信キューと完成した未読メッセージのそれぞれの上限（本文のバイト数）。最大 128 MiB
		size_t maxQueuedBytes = (4 * 1024 * 1024);

		/// @brief 送信・受信各キューの件数上限（最大 65,536 件、空のメッセージも 1 件）。受信上限を超えると ReceiveQueueFull で終了します。
		size_t maxQueuedMessages = 256;

		/// @brief 平文の ws:// 接続を許可するか。認証情報や機密データを送らないでください。
		bool allowWS = false;
	};

	/// @brief 接続成功の通知
	struct WebSocketOpened
	{
		/// @brief 合意したサブプロトコル。指定しなかった場合は none
		Optional<String> protocol;
	};

	/// @brief 接続の終了通知。接続に失敗した場合にも届きます。
	struct WebSocketClosed
	{
		WebSocketCloseOrigin origin = WebSocketCloseOrigin::Local;

		/// @brief 相手から先に Close を受け、コードを取得できた場合の値
		Optional<uint16> code;

		/// @brief 相手から受け取った終了理由。取得できなければ空
		String reason;

		/// @brief origin が Error のときの原因
		Optional<WebSocketErrorCode> error;

		/// @brief ハンドシェイク拒否時に取得できた HTTP ステータス
		Optional<HTTPStatusCode> httpStatus;
	};

	////////////////////////////////////////////////////////////////
	//
	//	WebSocketEvent
	//
	////////////////////////////////////////////////////////////////

	/// @brief 接続成功、テキスト、バイナリ、終了のいずれか 1 件を所有します。
	/// @remark 該当しない種類の取得結果は nullptr または none です。ポインタとビューはイベントを変更・破棄するまで有効です。
	class WebSocketEvent
	{
	public:

		/// @brief 接続成功の情報を参照します。
		[[nodiscard]]
		const WebSocketOpened* opened() const& noexcept SIV3D_LIFETIMEBOUND;

		const WebSocketOpened* opened() const&& = delete;

		/// @brief テキストを UTF-8 のまま参照します。長さ 0 のテキストも有効です。
		[[nodiscard]]
		Optional<std::string_view> textUTF8() const& noexcept SIV3D_LIFETIMEBOUND;

		void textUTF8() const&& = delete;

		/// @brief テキストを String に変換します。
		/// @remark JSON::Parse() に渡すときは textUTF8() で変換を省けます。
		[[nodiscard]]
		Optional<String> text() const;

		/// @brief バイナリを参照します。長さ 0 のバイナリも有効です。
		[[nodiscard]]
		const Blob* binary() const& noexcept SIV3D_LIFETIMEBOUND;

		const Blob* binary() const&& = delete;

		/// @brief 終了の情報を参照します。
		[[nodiscard]]
		const WebSocketClosed* closed() const& noexcept SIV3D_LIFETIMEBOUND;

		const WebSocketClosed* closed() const&& = delete;

	private:

		friend struct detail::WebSocketState;
		using Value = std::variant<WebSocketOpened, std::string, Blob, WebSocketClosed>;
		explicit WebSocketEvent(Value&& value) noexcept;

		Value m_value;
	};

	////////////////////////////////////////////////////////////////
	//
	//	WebSocket
	//
	////////////////////////////////////////////////////////////////

	/// @brief 1 回の接続を表す非同期 WebSocket クライアント。同じハンドルの操作は直列に行ってください。
	/// @remark 破棄やムーブ代入では旧接続の中止を要求し、通信の完了を待ちません。
	class WebSocket
	{
	public:

		/// @brief 空のハンドルを作成します。
		[[nodiscard]]
		WebSocket() = default;

		WebSocket(const WebSocket&) = delete;
		WebSocket& operator =(const WebSocket&) = delete;
		WebSocket(WebSocket&&) noexcept = default;
		WebSocket& operator =(WebSocket&& other) noexcept;
		~WebSocket();

		/// @brief WebSocket の接続を開始します。リダイレクトは追いません。
		/// @param url wss:// で始まる ASCII の絶対 URL（最大 64 KiB）。ws:// は allowWS で許可できます。ユーザー情報とフラグメントは指定できません。
		/// @param options 接続設定
		/// @return 接続ハンドル。入力不備を含む失敗は pollEvent() の終了通知で確認できます。
		/// @remark 接続処理中と終了処理中を含めて最大 32 接続です。全接続の (2 × maxQueuedBytes + maxMessageBytes) の合計が 384 MiB を超える場合も ConnectionLimit になります。
		[[nodiscard]]
		static WebSocket ConnectAsync(URLView url, WebSocketOptions options = {});

		/// @brief 現在の状態を返します。空またはムーブ元では Invalid です。
		[[nodiscard]]
		WebSocketStatus status() const noexcept;

		/// @brief 現在の状態が Open かを返します。
		[[nodiscard]]
		bool isOpen() const noexcept;

		/// @brief 最古のイベントを待たずに取り出します。
		/// @return イベントがなければ none。接続成功、メッセージ、終了の順で、接続失敗の場合は終了だけが届きます。
		/// @remark 切断後も未読イベントが残ります。isOpen() にかかわらず呼び出してください。
		[[nodiscard]]
		Optional<WebSocketEvent> pollEvent();

		/// @anchor websocket_send
		/// @brief テキスト 1 通を送信キューに追加します。空のテキストも送れます。
		/// @return 受付成功、または NotOpen、SendQueueFull、MessageTooLarge、入力不備の原因。失敗しても接続は閉じません。
		/// @remark 送信元は呼び出し後に再利用できます。受付成功は相手への到達を保証しません。
		[[nodiscard]]
		Result<void, WebSocketErrorCode> sendText(StringView text);

		/// @brief バイナリ 1 通を送信キューに追加します。空のバイナリも送れます。
		/// @see @ref websocket_send
		[[nodiscard]]
		Result<void, WebSocketErrorCode> sendBinary(std::span<const Byte> bytes);

		/// @brief JSON を UTF-8 のテキスト 1 通として送信キューに追加します。入れ子に無効な値があれば InvalidJSON です。
		/// @remark 呼び出し時に変換します。formatMinified() を sendText() に渡すよりも文字コードの変換を省けます。
		/// @see @ref websocket_send
		[[nodiscard]]
		Result<void, WebSocketErrorCode> sendJSON(const JSON& value);

		/// @brief 送信中を含む、未完了の送信本文の合計バイト数を返します。
		[[nodiscard]]
		size_t pendingSendBytes() const noexcept;

		/// @brief 新規の送信を止め、先行分の送信後に通常終了を試みます。開通前は cancel() と同じです。
		/// @remark 直ちに戻ります。終了通知を受け取る前に破棄すると、未送信分が失われる場合があります。
		void close() noexcept;

		/// @brief 未送信分を破棄して中止を要求します。未読イベントは残ります。完了を待ちません。
		void cancel() noexcept;

	private:

		std::shared_ptr<detail::WebSocketState> m_state;
	};
}

# include "detail/WebSocket.ipp"
