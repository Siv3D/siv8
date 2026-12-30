# include <Siv3D.hpp>

// 星の窓  |  STAR WINDOW
// クライアントはこのファイルだけでビルドできます。追加の素材は使いません。
// ローカル対戦は app-dev/samples/StarWindow/worker/ で npm ci と npm run dev を実行し、
// リポジトリのルートから別々のターミナルで以下を 1 回ずつ実行します。
// python3 app-dev/run.py app-dev/samples/StarWindow/Main.cpp
// 1 人が部屋を作り、もう 1 人が招待コードで参加。空いたマスをクリックして交互に置く。
// 縦・横・斜めの 4 連か、隣り合う 2×2 の正方形を作れば勝ち。Esc で退出の確認。

namespace star
{
	using namespace s3d;

	// ── 接続先と通信

	// 1 台で試すときはこのまま。オンライン対戦では両者とも自分たちの Worker のホスト名だけを指定する。
	// https:// や末尾の / は付けない。設定手順は StarWindow/README.md を参照。
	constexpr StringView ServerHost = U"127.0.0.1:8787";
	constexpr StringView Loopback = U"127.0.0.1:";
	constexpr bool LocalServer = (ServerHost.starts_with(Loopback) && ServerHost.substr(Loopback.size()).all(IsDigit));
	constexpr StringView CodeAlphabet = U"ABCDEFGHJKLMNPQRSTUVWXYZ23456789";

	enum class Phase { Idle, Requesting, Connecting, Online, Reconnecting, Leaving, Ended };

	struct State
	{
		int32 revision = 0;
		String board = U"................";
		char32 turn = U'A';
		String winner;
		int32 lastMove = -1;
		std::array<bool, 2> connected{}, rematch{};
		std::array<int32, 2> ack{};
		String limit;
		int64 until = 0;

		bool both() const
		{
			return connected[0] && connected[1];
		}

		int32 secondsLeft() const
		{
			return Max(0, static_cast<int32>((until - Time::GetMillisec() + 999) / 1000));
		}

		String timeLeft() const
		{
			if (not until) return {};
			const int32 sec = secondsLeft();
			return Format(U"　残り ", sec / 60, U":", (sec % 60 < 10 ? U"0" : U""), sec % 60);
		}
	};

	class Connection
	{
	public:

		Phase phase = Phase::Idle;
		State state;
		String code;
		int32 seat = 0;
		String message, advice;
		bool pending = false, peerLeft = false, leaveConfirmed = false;
		int32 retries = 0;
		static constexpr int32 MaxRetries = 5;

		void create()
		{
			request(U"/rooms", JSON::EmptyObject());
		}

		void join(const String& invite)
		{
			if (not ValidCode(invite))
			{
				return fail(U"招待コードを確認してください");
			}

			JSON body = JSON::EmptyObject();
			body["code"] = invite;
			request(U"/join", body);
		}

		// 閉じる操作も退出ボタンと同じ手順で処理する。送信直後に破棄すると通知が届かない。
		// 入室リクエストと行き違った場合も、発行された参加券で部屋を閉じる。
		bool pollLeave()
		{
			if (phase == Phase::Requesting)
			{
				if (not m_request.isReady()) return false;
				finishRequest();
			}
			// 再接続を待っている間に退出したら、予定していた 1 回を通知に使う。
			if ((phase == Phase::Reconnecting) && (m_socket.status() == WebSocketStatus::Invalid)) connect();
			if ((phase == Phase::Ended) || (m_socket.status() == WebSocketStatus::Invalid)) return true;
			if ((phase != Phase::Leaving) && m_socket.isOpen())
			{
				if (not m_socket.sendText(UR"({"type":"leave"})")) return true;
				phase = Phase::Leaving;
			}
			while (const auto event = m_socket.pollEvent())
			{
				if (const auto* closed = event->closed())
				{
					leaveConfirmed = (closed->code == 4004);
					return true;
				}
				if (const auto text = event->textUTF8())
				{
					const JSON data = JSON::Parse(*text);
					if (data.contains("end"))
					{
						leaveConfirmed = true;
						return true;
					}
				}
			}
			return false;
		}

		void update()
		{
			if ((phase == Phase::Idle) || (phase == Phase::Ended))
			{
				return;
			}
			if (phase == Phase::Requesting)
			{
				if (m_request.isReady())
				{
					finishRequest();
				}
				return;
			}
			if ((phase == Phase::Reconnecting) && (m_socket.status() == WebSocketStatus::Invalid))
			{
				if (Time::GetMillisec() >= m_deadline)
				{
					connect();
				}
				return;
			}

			// 開通だけでは操作を許可せず、最初の盤面を待つ。
			for (int32 i = 0; i < 16; ++i)
			{
				const auto event = m_socket.pollEvent();
				if (not event)
				{
					break;
				}
				if (const auto* closed = event->closed())
				{
					return disconnected(*closed);
				}
				if (event->opened())
				{
					continue;
				}
				const auto text = event->textUTF8();
				if ((not text) || (not receive(JSON::Parse(*text))))
				{
					return fail(U"盤面を読み取れませんでした", U"両者が同じバージョンのゲームを使っているか確認してください");
				}
				if (phase == Phase::Ended) return;
			}

			if ((phase == Phase::Online) && state.until && (Time::GetMillisec() > state.until + 5000))
			{
				// 終了通知が届かない場合も、古い接続で待ち続けない。
				return retry();
			}
			if (((phase != Phase::Online) || pending) && (Time::GetMillisec() >= m_deadline))
			{
				retry();
			}
		}

		void move(const int32 cell)
		{
			if (canSend() && state.winner.isEmpty() && (state.turn == (seat ? U'B' : U'A'))
				&& InRange(cell, 0, 15) && (state.board[cell] == U'.'))
			{
				send(U"move", cell);
			}
		}

		void rematch()
		{
			if (canSend() && (not state.winner.isEmpty()) && (not state.rematch[seat]))
			{
				send(U"rematch");
			}
		}

	private:

		AsyncHTTPTask m_request;
		WebSocket m_socket;
		String m_ticket;
		int64 m_deadline = 0;

		static bool ValidCode(const String& value)
		{
			return ((value.size() == 8) && value.all([](char32 ch)
			{
				return CodeAlphabet.contains(ch);
			}));
		}

		// 終了後も自分の席・最後の盤面・確定した勝敗を表示できるようにする。
		void fail(StringView reason, StringView guide = U"新しい部屋を作って、もう一度お試しください")
		{
			m_request = {};
			m_socket = {};
			m_ticket.clear();
			phase = Phase::Ended;
			pending = false;
			message = reason;
			advice = guide;
		}

		void finish(StringView reason)
		{
			if (reason == U"left")
			{
				peerLeft = true;
				return fail(U"相手が退出しました", U"もう一度遊ぶには、新しい部屋を作ってください");
			}
			if (reason == U"reconnect") return fail(U"再接続の待ち時間が過ぎました", U"部屋を閉じました。もう一度遊ぶには新しい部屋を作ってください");
			if (reason == U"invite") return fail(U"招待コードの期限が切れました", U"新しい部屋を作り、招待コードを送り直してください");
			if (reason == U"rematch") return fail(U"再戦の受付を終了しました");
			fail(U"部屋の利用時間が終了しました", U"続けて遊ぶには新しい部屋を作ってください");
		}

		void request(const StringView path, const JSON& body)
		{
			*this = Connection{};
			phase = Phase::Requesting;
			const URL url = Format((LocalServer ? U"http://" : U"https://"), ServerHost, path);
			m_request = SimpleHTTP::PostJSONAsync(url, body, {
				.headers = { { U"User-Agent", U"StarWindow/1.0" } },
				.connectTimeout = Duration{ 5 },
				.timeout = Duration{ 10 },
				.maxResponseBytes = 4096,
				.allowHTTP = LocalServer,
			});
		}

		void finishRequest()
		{
			// 応答が届かなくても入室済みの場合があるため、POST は自動で繰り返さない。
			const auto response = m_request.get();
			if (not response)
			{
				return fail(U"サーバーに接続できませんでした", LocalServer
					? U"ローカルサーバーを起動してからお試しください"
					: U"インターネット接続を確認してからお試しください");
			}
			if (not response->isSuccessful())
			{
				switch (response->getStatusCode())
				{
				case HTTPStatusCode::NotFound:        return fail(U"部屋が見つかりません", U"コードが違うか、すでに部屋が閉じられています");
				case HTTPStatusCode::Conflict:        return fail(U"この部屋は満室です", U"相手に新しい招待コードを送ってもらってください");
				case HTTPStatusCode::Gone:            return fail(U"招待コードの期限が切れました", U"相手に新しい招待コードを送ってもらってください");
				case HTTPStatusCode::TooManyRequests: return fail(U"アクセスが集中しています", U"1 分ほど待ってからお試しください");
				default:                              return fail(U"入室できませんでした", U"時間をおいてからお試しください");
				}
			}

			const auto data = response->getAsJSON();
			if ((not data) || (not data->contains("roomId")) || (not data->contains("code"))
				|| (not data->contains("seat")) || (not data->contains("ticket")))
			{
				return fail(U"入室情報を読み取れません");
			}
			const String player = (*data)["seat"].getOr<String>(U"");
			code = (*data)["code"].getOr<String>(U"");
			m_ticket = (*data)["ticket"].getOr<String>(U"");
			if ((not ValidCode(code)) || ((*data)["roomId"].getOr<String>(U"") != code)
				|| ((player != U"A") && (player != U"B")) || (m_ticket.size() != 32)
				|| (not m_ticket.all([](char32 ch) { return (IsDigit(ch) || InRange(ch, U'a', U'f')); })))
			{
				return fail(U"入室情報を読み取れません");
			}
			seat = (player == U"A") ? 0 : 1;
			phase = Phase::Connecting;
			connect();
		}

		void connect()
		{
			// このサーバーでは roomId は招待コードと同じ。チケットは URL に含めない。
			const URL url = Format((LocalServer ? U"ws://" : U"wss://"), ServerHost, U"/rooms/", code, U"/ws");
			m_socket = WebSocket::ConnectAsync(url, {
				.headers = { { U"User-Agent", U"StarWindow/1.0" }, { U"X-Room-Ticket", m_ticket } },
				.connectTimeout = Duration{ 5 },
				.maxMessageBytes = 4096,
				.maxQueuedBytes = 65536,
				.maxQueuedMessages = 64,
				.allowWS = LocalServer,
			});
			m_deadline = (Time::GetMillisec() + 10000);
		}

		void disconnected(const WebSocketClosed& closed)
		{
			if (closed.code == 4004) return finish(U"left");
			if (closed.code == 4005) return finish(U"reconnect");
			if (closed.code == 4002) return finish(state.limit);
			if (closed.code == 4001)
			{
				return fail(U"別の接続に切り替わりました");
			}
			if ((closed.httpStatus == HTTPStatusCode::Gone)
				|| (closed.httpStatus == HTTPStatusCode::NotFound) || (closed.httpStatus == HTTPStatusCode::Unauthorized))
			{
				if (state.until && !state.secondsLeft()) return finish(state.limit);
				return fail(U"この部屋には入れません", U"部屋が閉じられたか、参加券が無効になりました");
			}
			if ((closed.code == 4003) && (closed.reason == U"invalid")) return fail(U"操作を受け付けられませんでした");
			if ((closed.code == 4003) || (closed.httpStatus == HTTPStatusCode::TooManyRequests))
			{
				return fail(U"通信回数の上限に達しました", U"1 分ほど待ってからお試しください");
			}
			if ((closed.code == 1009) || (closed.error == WebSocketErrorCode::MessageTooLarge))
			{
				return fail(U"通信データのサイズが上限を超えました");
			}
			// サーバー再起動時の切断が ProtocolError として届く場合も、対戦中なら一度は復帰を試す。
			if ((closed.error == WebSocketErrorCode::ProtocolError) && (phase != Phase::Online))
			{
				return fail(U"サーバーと正常に通信できませんでした");
			}
			if (closed.error == WebSocketErrorCode::TLSFailed)
			{
				return fail(U"安全な接続を確立できません");
			}
			retry();
		}

		void retry()
		{
			if (retries >= MaxRetries)
			{
				return fail(U"再接続できませんでした", U"通信環境を確認して、新しい部屋でお試しください");
			}
			m_socket = {};
			phase = Phase::Reconnecting;
			message.clear();
			m_deadline = (Time::GetMillisec() + (500 << retries) + Random(0, 250));
			++retries;
		}

		bool canSend() const
		{
			return ((phase == Phase::Online) && (not pending) && state.both()
				&& (not state.until || state.secondsLeft()) && m_socket.isOpen());
		}

		void send(const StringView type, const int32 cell = -1)
		{
			JSON command = JSON::EmptyObject();
			command["type"] = type;
			command["id"] = (state.ack[seat] + 1);
			command["base"] = state.revision;
			if (cell >= 0)
			{
				command["cell"] = cell;
			}
			if (not m_socket.sendJSON(command))
			{
				return retry();
			}
			message.clear();
			pending = true;
			m_deadline = (Time::GetMillisec() + 10000);
		}

		static bool ReadNumber(const JSON& value, int32& out)
		{
			// 次の操作番号を +1 できる範囲の非負整数だけを読み込む。
			const auto number = value.getOr<uint64>(std::numeric_limits<uint64>::max());
			if ((not value.isInt()) || (number >= std::numeric_limits<int32>::max()))
			{
				return false;
			}
			out = static_cast<int32>(number);
			return true;
		}

		bool receive(const JSON& data)
		{
			for (const char* key : { "type", "revision", "board", "turn", "winner", "lastMove", "connected", "rematch", "ack" })
			{
				if (not data.contains(key))
				{
					return false;
				}
			}

			State next;
			next.board = data["board"].getOr<String>(U"");
			const String turn = data["turn"].getOr<String>(U"");
			if ((data["type"].getOr<String>(U"") != U"state") || (not ReadNumber(data["revision"], next.revision))
				|| (next.revision < state.revision) || ((turn != U"A") && (turn != U"B"))
				|| (next.board.size() != 16) || (not next.board.all([](char32 ch) { return StringView{ U".AB" }.contains(ch); })))
			{
				return false;
			}
			next.turn = turn[0];
			if (not data["winner"].isNull())
			{
				next.winner = data["winner"].getOr<String>(U"");
				if ((next.winner != U"A") && (next.winner != U"B") && (next.winner != U"draw"))
				{
					return false;
				}
			}
			if ((not data["lastMove"].isNull()) && ((not ReadNumber(data["lastMove"], next.lastMove)) || (next.lastMove >= 16)))
			{
				return false;
			}

			for (const char* key : { "connected", "rematch", "ack" })
			{
				if ((not data[key].isArray()) || (data[key].size() != 2))
				{
					return false;
				}
			}
			for (size_t i = 0; i < 2; ++i)
			{
				if ((not data["connected"][i].isBool()) || (not data["rematch"][i].isBool())
					|| (not ReadNumber(data["ack"][i], next.ack[i])) || (next.ack[i] < state.ack[i]))
				{
					return false;
				}
				next.connected[i] = data["connected"][i].get<bool>();
				next.rematch[i] = data["rematch"][i].get<bool>();
			}

			// 残り時間はサーバーが通知した時点からの目安。終了はサーバーの通知で確定する。
			if (data.contains("remainingMs"))
			{
				int32 ms = 0;
				if (not data.contains("limit") || not ReadNumber(data["remainingMs"], ms) || (ms > 3600000)) return false;
				next.limit = data["limit"].getOr<String>(U"");
				if ((next.limit != U"invite") && (next.limit != U"room")
					&& (next.limit != U"rematch") && (next.limit != U"reconnect")) return false;
				next.until = Time::GetMillisec() + ms;
			}
			if (data.contains("end"))
			{
				const String reason = data["end"].getOr<String>(U"");
				if (reason.isEmpty() || ((reason != U"left") && (reason != next.limit))) return false;
				state = std::move(next);
				finish(reason);
				return true;
			}

			// 相手の入退室だけでは送信確認にならない。再接続時は再送せず、最新の ack に従う。
			message.clear();
			if (data.contains("error"))
			{
				const String reason = data["error"].getOr<String>(U"");
				if (reason != U"waiting") message = U"操作は反映されませんでした。盤面を確認してください";
			}
			if ((phase == Phase::Reconnecting) && pending && (next.ack[seat] == state.ack[seat]))
			{
				message = next.winner.isEmpty() ? U"直前の手は届きませんでした。もう一度置いてください"
					: U"再戦の希望が届きませんでした。もう一度選んでください";
			}
			if ((phase != Phase::Online) || (next.ack[seat] > state.ack[seat]) || data.contains("error"))
			{
				pending = false;
			}
			state = std::move(next);
			phase = Phase::Online;
			return true;
		}
	};

	// ── 星空と駒の描画

	constexpr Size Screen{ 1280, 720 };
	const ColorF Ink{ U"#071530" }, Paper{ U"#FFF5D9" }, Gold{ U"#FFD27A" }, Ice{ U"#85E3FF" };
	const ColorF Mist{ U"#B1CBE3" };

	void glow(Vec2 p, double r, ColorF c)
	{
		Circle{ p, r }.draw(c, c.withAlpha(0));
	}

	void spark(Vec2 p, double r, ColorF c)
	{
		Quad{ p.movedBy(0, -r), p.movedBy(r * 0.25, 0), p.movedBy(0, r), p.movedBy(-r * 0.25, 0) }.draw(c);
		Quad{ p.movedBy(-r * 0.78, 0), p.movedBy(0, -r * 0.18), p.movedBy(r * 0.78, 0), p.movedBy(0, r * 0.18) }.draw(c);
	}

	// 盤上とプレイヤー表示に共通の駒。星は面ごとに光の向きを変える。
	void jewel(Vec2 p, double r, bool moon, double alpha = 1.0)
	{
		glow(p, r * 1.7, (moon ? Ice : Gold).withAlpha(alpha * 0.26));
		if (not moon)
		{
			const ColorF core{ Gold, alpha }, highlight{ Paper, alpha }, outline{ Paper, alpha * 0.85 };
			const ColorF colors[] = { highlight, core, ColorF{ U"#FFA441", alpha }, ColorF{ U"#FFCD5A", alpha } };
			const auto corner = [=](int32 i)
			{
				return p + Vec2{ 0, -r * ((i % 2) ? 0.47 : 1.0) }.rotated(i * 36_deg);
			};
			for (int32 i = 0; i < 10; ++i)
			{
				const Vec2 a = corner(i), b = corner(i + 1);
				const ColorF& edge = colors[(i + (i / 4)) % 4];
				Triangle{ p, a, b }.draw(core, edge, edge);
				Line{ a, b }.draw(1.1, outline);
			}
			spark(p, r * 0.38, highlight);
			return;
		}

		// 三日月の内外の円弧を根元で合わせる。背景を塗りつぶさずハイライトを重ねられる。
		const auto polar = [](double angle) { return Vec2{ Math::Cos(angle), Math::Sin(angle) }; };
		const Vec2 center = p.movedBy(r * 0.06, -r * 0.06);
		const Vec2 offset = polar(-42_deg) * (r * 0.68);
		const double a = Math::Acos(0.34);
		const auto rim = [&](double t, bool inner)
		{
			const double arc = inner ? a : (Math::Pi - a);
			return center + (inner ? offset : Vec2{ 0, 0 }) + r * polar(138_deg + arc * (2 * t - 1));
		};
		const ColorF bright{ U"#DDFFFF", alpha }, blue{ U"#43ADFE", alpha };
		for (int32 i = 0; i < 40; ++i)
		{
			const double t = i / 40.0, u = (i + 1) / 40.0;
			Quad{ rim(t, false), rim(u, false), rim(u, true), rim(t, true) }.draw(bright, bright, blue, blue);
		}
		spark(p.movedBy(r * 0.39, -r * 0.33), r * 0.34, bright);
	}

	// 星雲、山並み、湖畔の天文台を最初の 1 回だけ描く。
	void landscape()
	{
		DefaultRNG rng{ 812 };
		Rect{ Screen }.draw(Arg::top = ColorF{ U"#080F2B" }, Arg::bottom = ColorF{ U"#29457B" });
		glow({ 186, 545 }, 570, ColorF{ U"#2575B6", 0.5 });
		glow({ 1070, 496 }, 530, ColorF{ U"#487ED7", 0.36 });
		glow({ 647, 320 }, 500, Ink.withAlpha(0.83));
		const ColorF hazeBlue{ Ice, 0.055 }, hazePurple{ U"#A978FF", 0.055 };
		for (int32 i = 0; i < 70; ++i)
		{
			const double x = Random(-100, 1360, rng);
			const double y = 372 - 0.27 * x + Random(-88, 88, rng);
			glow({ x, y }, Random(36.0, 157.0, rng), (i % 3) ? hazeBlue : hazePurple);
		}
		for (int32 i = 0; i < 1150; ++i)
		{
			const Vec2 p{ Random(0, 1280, rng), Random(0, 560, rng) };
			const ColorF c = ((i % 4) ? Ice : Paper).withAlpha(Random(0.18, 0.85, rng));
			Circle{ p, Random(0.32, 1.24, rng) }.draw(c);
			if (i % 39 == 0) spark(p, Random(3.0, 7.0, rng), c);
		}

		const auto constellation = [](std::initializer_list<Vec2> points)
		{
			Vec2 last = *points.begin();
			for (const auto p : points)
			{
				Line{ last, p }.draw(1, Ice.withAlpha(0.22));
				Circle{ p, 2 }.draw(Paper);
				glow(p, 11, Ice.withAlpha(0.55));
				last = p;
			}
		};
		constellation({ { 61, 188 }, { 144, 100 }, { 222, 130 }, { 268, 225 }, { 185, 212 }, { 144, 100 } });
		constellation({ { 901, 156 }, { 984, 128 }, { 1052, 154 }, { 1126, 125 }, { 1189, 210 }, { 1087, 233 }, { 1052, 154 } });

		RectF{ 0, 354, 1280, 222 }.draw(Arg::top = Ice.withAlpha(0), Arg::bottom = ColorF{ U"#56A2C6" });
		glow({ 818, 554 }, 264, ColorF{ U"#FFBF97", 0.72 });
		for (int32 layer = 0; layer < 3; ++layer)
		{
			const ColorF c[] = { ColorF{ U"#42689B" }, ColorF{ U"#284878" }, ColorF{ U"#142D53" } };
			Vec2 prev{ -120, 486 };
			for (int32 i = 0; i <= 21; ++i)
			{
				const double x = (i * 67 + Random(-22, 22, rng));
				const double y = 527 - Abs(x - 680) * 0.12 + layer * 24 + Random(-65, 23, rng);
				const Vec2 next{ x, Min(y, 574.0) };
				Quad{ prev, next, { x, 576 }, { prev.x, 576 } }.draw(c[layer]);
				prev = next;
			}
		}
		RectF{ 0, 576, 1280, 144 }.draw(Arg::top = ColorF{ U"#386992" }, Arg::bottom = Ink);
		for (int32 i = 0; i < 185; ++i)
		{
			const double y = Random(577.0, 688.0, rng);
			const double x = Random(0, 1280, rng);
			Ellipse{ x, y, Random(3.0, 59.0, rng), Random(0.25, 1.2, rng) }
				.draw((Abs(x - 818) < 94 ? Gold : Ice).withAlpha((690 - y) / 480));
		}

		const ColorF cliff{ U"#081831" }, pine{ U"#040F24" };
		Quad{ 0, 492, 195, 578, 516, 683, 0, 720 }.draw(cliff);
		Quad{ 824, 681, 1160, 550, 1280, 502, 1280, 720 }.draw(cliff);
		for (int32 i = 0; i < 106; ++i)
		{
			const double x = Random(0.0, 405.0, rng), y = 542 + x * 0.40;
			const double h = Random(16.0, 112.0 - 0.19 * x, rng);
			const double px = (i % 2) ? x : (1280 - x);
			for (int32 j = 0; j < 4; ++j)
			{
				const double w = h * (0.08 + j * 0.035), top = y - h + h * j * 0.19;
				Triangle{ px, top, px + w, top + h * 0.48, px - w, top + h * 0.48 }.draw(cliff);
			}
		}
		// 山の稜線から突き出す望遠鏡と、丸屋根の観測室。
		Line{ 204, 535, 263, 482 }.draw(15, pine);
		Line{ 255, 489, 262, 482 }.draw(22, pine);
		Circle{ 194, 544, 51 }.draw(pine).drawArc(-80_deg, 149_deg, 1.8, 0, Ice.withAlpha(0.66));
		Rect{ 136, 543, 116, 64 }.draw(pine);
		Rect{ 125, 543, 137, 6 }.draw(pine);
		for (int32 i = 0; i < 5; ++i)
		{
			const Vec2 p{ 155 + 19 * i, 568 };
			glow(p, 20, Gold.withAlpha(0.38));
			RectF{ Arg::center = p, 7, 15 }.draw(Gold);
		}
		Quad{ 0, 574, 220, 588, 582, 720, 0, 720 }.draw(pine);
		Quad{ 704, 720, 1090, 632, 1280, 566, 1280, 720 }.draw(pine);
		Rect{ 0, 580, 1280, 140 }.draw(Arg::top = Ink.withAlpha(0), Arg::bottom = Ink.withAlpha(0.88));
	}

	void stardust(double t)
	{
		for (int32 i = 0; i < 68; ++i)
		{
			const double x = Math::Fmod(i * 139.7 + t * 2, 1280.0);
			const double y = 28 + (i * 193 % 505) + 9 * Math::Sin(t + i);
			spark({ x, y }, 2.7 + 2 * Math::Sin(i + t * 1.7), Paper.withAlpha(0.55));
		}
		const double f = Math::Fmod(t + 1.5, 6.0);
		if (f < 1.5)
		{
			const Vec2 p{ 1340 - f * 421, f * 206 };
			Line{ p, p.movedBy(144, -70.5) }.draw(2, Paper, Ice.withAlpha(0));
			spark(p, 5, Paper);
		}
	}

	// ── 盤面と勝ち筋の表示

	constexpr double Step = 116.0;

	Vec2 cellPos(int32 i)
	{
		return { 640 + (i % 4 - 1.5) * Step, 345 + (i / 4 - 1.5) * Step };
	}

	// サーバーが決めた勝者の駒を線で結ぶためにだけ使う。
	void drawWinningLines(const State& state)
	{
		const auto color = (state.winner == U"A" ? Gold : Ice);
		const auto connect = [&](std::array<int32, 4> cells, bool square)
		{
			for (const auto i : cells)
			{
				if (state.board[i] != state.winner[0]) return;
			}
			for (int32 i = 0; i < (square ? 4 : 3); ++i)
			{
				const Line line{ cellPos(cells[i]), cellPos(cells[(i + 1) % 4]) };
				line.draw(16, color.withAlpha(0.15)).draw(6, color.withAlpha(0.6)).draw(2, Paper);
			}
		};
		for (int32 i = 0; i < 4; ++i)
		{
			const int32 k = i * 4;
			connect({ k, k + 1, k + 2, k + 3 }, false);
			connect({ i, i + 4, i + 8, i + 12 }, false);
		}
		connect({ 0, 5, 10, 15 }, false);
		connect({ 3, 6, 9, 12 }, false);
		for (int32 i : { 0, 1, 2, 4, 5, 6, 8, 9, 10 })
		{
			connect({ i, i + 1, i + 5, i + 4 }, true);
		}
	}

	String formattedCode(String code)
	{
		if (code.size() > 4) code.insert(4, U"-");
		return code;
	}

	// ── タイトル、入室、対戦の進行

	struct Game
	{
		const Font text{ FontMethod::MSDF, 38, Typeface::Bold };
		const Font title{ FontMethod::MSDF, 76, Typeface::Black };
		const Font digits{ FontMethod::MSDF, 42, Typeface::Oxanium_ExtraBold };
		Layer2D sky{ Screen };
		Connection room;
		String invite;
		bool joining = false, started = false;
		enum class Exit { None, Title, Quit };
		Exit dialog = Exit::None, departing = Exit::None;
		int64 leaveDeadline = 0;
		int32 revision = 0;
		double placedAt = 0, copiedUntil = 0, feedbackUntil = 0;
		String notice;

		Game()
		{
			sky.render(landscape);
		}

		void reset()
		{
			room = Connection{};
			joining = started = false;
			dialog = departing = Exit::None;
			revision = 0;
			placedAt = copiedUntil = feedbackUntil = 0;
			invite.clear();
			notice.clear();
		}

		void leave(Exit destination)
		{
			dialog = Exit::None;
			departing = destination;
			leaveDeadline = Time::GetMillisec() + 2000;
		}

		String reconnecting() const
		{
			return Format(U"再接続しています（", room.retries, U" / ", Connection::MaxRetries, U" 回目）");
		}

		bool button(double x, double y, double w, StringView label, bool primary = false, bool enabled = true) const
		{
			const auto box = RectF{ Arg::center = Vec2{ x, y }, w, 54 }.rounded(12);
			const bool hot = (enabled && box.mouseOver());
			if (hot) Cursor::RequestStyle(CursorStyle::Hand);
			const ColorF accent = enabled ? Gold : Mist.withAlpha(0.4);
			const auto fill = primary ? accent : ColorF{ U"#10284C" };
			box.drawShadow({ 0, 4 }, 14, 1, Ink.withAlpha(0.35))
				.draw(hot ? (primary ? Paper : ColorF{ U"#22426A" }) : fill)
				.drawFrame(1.5, primary ? accent : Ice.withAlpha(hot ? 1.0 : 0.52));
			text(label).drawAt(21, x, y - 1, primary ? Ink : Paper);
			return hot && MouseL.down();
		}

		void logo() const
		{
			const Vec2 center{ 640, 163 };
			for (const double r : { 65.0, 71.0 })
			{
				Circle{ center, r }.drawFrame(1, Gold.withAlpha(0.55));
			}
			for (int32 i = 0; i < 24; ++i)
			{
				const auto dir = Vec2{ 0, -1 }.rotated(i * 15_deg);
				Line{ center + dir * 76, center + dir * ((i % 3) ? 79 : 86) }.draw(1.5, Gold.withAlpha(0.72));
			}
			jewel(center.movedBy(13, -11), 35, false);
			jewel(center.movedBy(-9, 8), 51, true);
			for (const int32 d : { -1, 1 })
			{
				Line{ center.movedBy(d * 94, 0), center.movedBy(d * 187, 0) }.draw(Gold, Gold.withAlpha(0));
				spark(center.movedBy(d * 115, 0), 8, Paper);
			}
			title(U"星").drawAt(88, 542, 300, Paper);
			title(U"の").drawAt(60, 640, 304, Gold);
			title(U"窓").drawAt(88, 738, 300, Paper);
			text(U"S T A R    W I N D O W").drawAt(16, 640, 361, Gold);
		}

		void enterCode()
		{
			text(U"招待コードを入力").drawAt(24, 640, 194, Paper);
			const bool paste = button(784, 278, 128, U"貼り付け")
				|| ((KeyCommand.pressed() || KeyControl.pressed()) && KeyV.down());
			if (paste)
			{
				const String clip = Clipboard::GetText().value_or(U"");
				String code;
				for (char32 c : clip)
				{
					if (c == U'-' || IsSpace(c)) continue;
					c = ToUpper(c);
					if (not CodeAlphabet.contains(c) || code.size() == 8)
					{
						code.clear();
						break;
					}
					code.push_back(c);
				}
				if (code.size() == 8)
				{
					invite = code;
					notice.clear();
				}
				else notice = U"8 文字の招待コードをコピーしてください";
			}
			else
			{
				for (const auto& key : Keyboard::GetAllInputs())
				{
					if (not key.down() || (invite.size() == 8)) continue;
					char32 c = key.code();
					if (InRange(key.code(), KeyNum0.code(), KeyNum9.code())) c = U'0' + (c - KeyNum0.code());
					if (CodeAlphabet.contains(c))
					{
						notice.clear();
						invite.push_back(c);
					}
					else if (StringView{ U"IO01" }.contains(c)) notice = U"I・O・0・1 は招待コードに使われません";
				}
				if (KeyBackspace.down())
				{
					notice.clear();
					if (not invite.isEmpty()) invite.pop_back();
				}
			}
			RectF{ 432, 251, 274, 54 }.rounded(11).draw(Ink).drawFrame(1.4, Gold);
			String padded = invite;
			while (padded.size() < 8) padded.push_back(U'_');
			digits(formattedCode(padded)).drawAt(30, 569, 277, Paper);
			text(notice.isEmpty() ? U"英数字 8 文字  /  ハイフン不要" : notice).drawAt(16, 640, 336, Mist);
			if (button(640, 410, 328, U"参加する", true, invite.size() == 8)
				|| ((KeyEnter.down() || KeyNumEnter.down()) && invite.size() == 8))
			{
				room.join(invite);
				joining = false;
			}
			else if (button(640, 484, 328, U"戻る") || KeyEscape.down()) reset();
		}

		void lobby(double t)
		{
			if (room.phase == Phase::Idle)
			{
				if (joining) return enterCode();
				logo();
				if (button(640, 454, 330, U"部屋を作る", true)) room.create();
				if (button(640, 525, 330, U"招待コードで参加"))
				{
					joining = true;
					notice.clear();
				}
				if (t < feedbackUntil) text(notice).drawAt(19, 640, 627, Gold);
				else text(U"交互に置いて、先に一列か正方形をつくろう").drawAt(18, 640, 627, Paper);
				return;
			}

			if (room.phase == Phase::Ended)
			{
				text(room.message).drawAt(30, 640, 241, Gold);
				text(room.advice).drawAt(20, 640, 307, Paper);
				if (not invite.isEmpty() && button(640, 408, 304, U"コードを入力し直す", true))
				{
					reset();
					joining = true;
				}
				else if (button(640, 484, 304, U"タイトルへ戻る", invite.isEmpty()) || KeyEscape.down()) reset();
				return;
			}

			const auto& s = room.state;
			const bool online = (room.phase == Phase::Online);
			const bool expired = online && s.until && !s.secondsLeft();
			if (online && !expired && (room.seat == 0) && (s.limit != U"reconnect"))
			{
				text(U"友だちに招待コードを送ろう").drawAt(26, 640, 178, Paper);
				digits(formattedCode(room.code)).drawAt(60, 640, 266, Gold);
				if (button(640, 352, 324, t < copiedUntil ? U"コピーしました" : U"コードをコピー", true))
				{
					Clipboard::SetText(formattedCode(room.code));
					copiedUntil = t + 2;
				}
				text(U"相手の参加を待っています", s.timeLeft()).drawAt(19, 640, 429, Paper);
			}
			else
			{
				Circle{ 640, 258, 30 }.drawArc(t * 3, 260_deg, 3, 0, Gold);
				String status;
				if (expired) status = U"部屋の状態を確認しています";
				else if (online) status = Format(U"相手の接続を待っています", s.timeLeft());
				else if (room.phase == Phase::Reconnecting) status = reconnecting();
				else if (room.phase == Phase::Connecting) status = U"部屋に接続しています";
				else status = invite.isEmpty() ? U"部屋を作っています" : U"部屋に参加しています";
				text(status).drawAt(25, 640, 348, Paper);
			}
			if (button(640, 524, 282, online ? U"部屋を閉じる" : U"キャンセル") || KeyEscape.down()) leave(Exit::Title);
		}

		void player(int32 seat, double t) const
		{
			const auto& s = room.state;
			const double x = seat ? 1042 : 238;
			const bool mine = room.seat == seat;
			const bool online = (room.phase == Phase::Online) && s.connected[seat];
			const bool active = online && s.both() && (!s.until || s.secondsLeft())
				&& s.winner.isEmpty() && (s.turn == (seat ? U'B' : U'A'));
			const ColorF color = seat ? Ice : Gold;
			const Vec2 p{ x, 308 };
			glow(p, 166, Ink.withAlpha(0.96));
			Circle{ p, 74 }.draw(Ink.withAlpha(0.53)).drawFrame(1.5, color.withAlpha(active ? 0.9 : 0.35));
			if (active)
			{
				for (double start : { 0.0, Math::Pi })
				{
					Circle{ p, 82 }.drawArc(t * 0.48 + start, 92_deg, 2, 0, color);
					spark(p + Vec2{ 0, -82 }.rotated(t * 0.48 + start), 7, color);
				}
			}
			jewel(p, 50, seat == 1);
			text(seat ? U"月" : U"星").drawAt(21, x, 194, color);
			title(mine ? U"あなた" : U"相手").drawAt(29, x, 427, Paper);
			RectF{ Arg::center = Vec2{ x, 473 }, 142, 35 }.rounded(18).draw(Ink.withAlpha(0.7));
			StringView badge = online ? U"接続中" : U"切断中";
			if (room.phase == Phase::Reconnecting) badge = mine ? U"再接続中" : U"確認中";
			if (room.phase == Phase::Ended) badge = (!mine && room.peerLeft) ? U"退出済み" : U"終了";
			Circle{ x - 42, 473, 4.5 }.draw(online ? ColorF{ U"#70F6CB" } : Mist);
			text(badge).drawAt(16, x + 10, 472, Paper);
		}

		void board(double t, bool canMove)
		{
			const State& s = room.state;
			const ColorF color = (s.turn == U'A' ? Gold : Ice);

			const auto frame = RectF{ 396, 101, 488, 488 }.rounded(24);
			frame.drawShadow({ 0, 9 }, 38, 2, Ink.withAlpha(0.7)).draw(Ink.withAlpha(0.94)).drawFrame(1.5, Gold.withAlpha(0.8));
			for (int32 i = 0; i < 16; ++i)
			{
				const auto p = cellPos(i);
				const auto tile = RectF{ Arg::center = p, Step - 6, Step - 6 }.rounded(13);
				const bool hot = canMove && (s.board[i] == U'.') && tile.mouseOver();
				tile.draw(Arg::top = ColorF{ U"#1D395F" }, Arg::bottom = ColorF{ U"#122647" });
				tile.drawFrame(1, Ice.withAlpha(0.18));
				if (s.lastMove == i)
				{
					const ColorF last = (s.board[i] == U'A') ? Gold : Ice;
					tile.draw(last.withAlpha(0.09)).drawFrame(1.8, last.withAlpha(0.8));
				}
				if (hot)
				{
					Cursor::RequestStyle(CursorStyle::Hand);
					tile.drawFrame(2, color);
					jewel(p, 32, room.seat == 1, 0.48);
					if (MouseL.down()) room.move(i);
				}
				else if (s.board[i] == U'.') spark(p, 4, Mist.withAlpha(0.36));
			}
			if (not s.winner.isEmpty() && s.winner != U"draw") drawWinningLines(s);
			for (int32 i = 0; i < 16; ++i)
			{
				if (s.board[i] == U'.') continue;
				const double f = (s.lastMove == i) ? Clamp((t - placedAt) / 0.32, 0.0, 1.0) : 1.0;
				const double radius = 39 * (1.0 - (1 - f) * (1 - f) * Math::Cos(f * 6.2));
				if (radius > 0) jewel(cellPos(i), radius, s.board[i] == U'B');
			}
		}

		void match(double t)
		{
			const State& s = room.state;
			const bool finished = (not s.winner.isEmpty());
			const bool ended = (room.phase == Phase::Ended);
			const bool confirming = (dialog != Exit::None);
			const bool myTurn = (s.turn == (room.seat ? U'B' : U'A'));
			const bool expired = s.until && !s.secondsLeft();
			const bool both = (room.phase == Phase::Online) && s.both() && !expired;

			title(U"星の窓").draw(28, 42, 28, Paper);
			bool exitHot = false;
			if (!ended)
			{
				const auto box = RectF{ 1114, 29, 120, 42 }.rounded(9);
				box.draw(Ink.withAlpha(0.6)).drawFrame(1, Mist.withAlpha(0.55));
				exitHot = box.mouseOver() && !confirming;
				if (exitHot) Cursor::RequestStyle(CursorStyle::Hand);
				text(U"退出する").drawAt(17, 1174, 49, exitHot ? Gold : Paper);
			}

			// 決着後は勝敗を常に上に残し、退出や再戦の案内だけを盤面の下で切り替える。
			String status, hint;
			if (ended)
			{
				status = room.message;
				hint = finished ? room.message : room.peerLeft ? U"対戦は終了しました。勝敗はつきません" : room.advice;
			}
			else if (room.phase == Phase::Reconnecting)
			{
				status = reconnecting();
				hint = finished ? status : U"通信環境を確認してください。復帰すると対戦を再開します";
			}
			else if (expired)
			{
				status = U"部屋の状態を確認しています";
				hint = finished ? status : U"サーバーからの応答を待っています";
			}
			else if (!both)
			{
				status = U"相手の再接続を待っています";
				hint = Format(finished ? status : U"相手が戻ると対戦を再開します", s.timeLeft());
			}
			else if (finished)
			{
				if (room.pending) hint = U"再戦の希望を送信しています";
				else if (s.rematch[room.seat]) hint = U"再戦を申し込みました。相手の返事を待っています";
				else if (room.message) hint = room.message;
				else if (s.rematch[1 - room.seat]) hint = U"相手が再戦を希望しています";
				else hint = U"再戦すると先手が交代します";
				hint += s.timeLeft();
			}
			else
			{
				status = room.pending ? U"着手を確認しています" : myTurn ? U"あなたの番です" : U"相手の番です";
				if (room.message) hint = room.message;
				else if (s.until && (s.secondsLeft() <= 60)) hint = Format(U"まもなく部屋が閉じます", s.timeLeft());
				else hint = U"一列に 4 つ  または  2 × 2 の正方形で勝ち";
			}
			if (finished)
			{
				status = s.winner == U"draw" ? U"引き分け" :
					(s.winner == (room.seat ? U"B" : U"A")) ? U"あなたの勝ち！" : U"相手の勝ち";
			}
			title(status).drawAt(30, 640, 52, (finished || ended) ? Gold : Paper);
			player(0, t);
			player(1, t);
			board(t, both && myTurn && !room.pending && !finished && !confirming);

			const bool offer = finished && both && !s.rematch[room.seat] && !room.pending;
			const double y = (ended || offer) ? 615 : 650;
			RectF{ Arg::center = Vec2{ 640, y }, 664, 40 }.rounded(20).draw(Ink.withAlpha(0.87));
			text(hint).drawAt(19, 640, y - 1, (ended || !both || room.message) ? Gold : Paper);
			if (ended)
			{
				if (button(640, 666, 274, U"タイトルへ戻る", true) || KeyEscape.down()) reset();
				return;
			}
			if (offer && button(640, 666, 274, s.rematch[1 - room.seat] ? U"再戦に応じる" : U"もう一度遊ぶ", true, !confirming))
			{
				room.rematch();
			}

			if (confirming)
			{
				const bool quit = (dialog == Exit::Quit);
				Rect{ Screen }.draw(Ink.withAlpha(0.76));
				RectF{ 374, 243, 532, 234 }.rounded(24).draw(Ink).drawFrame(1, Gold);
				text(quit ? U"ゲームを終了しますか？" : U"部屋を退出しますか？").drawAt(26, 640, 299, Paper);
				text(finished ? U"退出後はこの部屋で再戦できません" : U"退出すると対戦が終了し、勝敗はつきません").drawAt(18, 640, 348, Mist);
				if (button(535, 412, 180, U"戻る") || KeyEscape.down()) dialog = Exit::None;
				else if (button(745, 412, 180, quit ? U"終了する" : U"退出する", true)) leave(dialog);
			}
			else if ((exitHot && MouseL.down()) || KeyEscape.down()) dialog = Exit::Title;
		}

		void frame()
		{
			const double t = Scene::Time();
			sky.draw();
			stardust(t);
			text(LocalServer ? U"LOCAL" : U"ONLINE").draw(12, 26, 677, Mist);

			if (departing == Exit::None)
			{
				room.update();
				if (room.state.both() || room.state.revision) started = true;
				if (room.phase == Phase::Ended) dialog = Exit::None;
			}
			if (System::GetUserActions() & UserAction::CloseButtonClicked)
			{
				if (departing != Exit::None) departing = Exit::Quit;
				else if ((room.phase == Phase::Idle) || (room.phase == Phase::Ended)) return System::Exit();
				else if (started && room.state.winner.isEmpty()) dialog = Exit::Quit;
				else leave(Exit::Quit);
			}
			if (departing != Exit::None)
			{
				text(departing == Exit::Quit ? U"ゲームを終了しています" : U"退出しています").drawAt(25, 640, 348, Paper);
				if (room.pollLeave() || (Time::GetMillisec() >= leaveDeadline))
				{
					if (departing == Exit::Quit) return System::Exit();
					const bool confirmed = room.leaveConfirmed, inRoom = !room.code.isEmpty();
					reset();
					notice = confirmed ? U"部屋を退出しました" : inRoom ? U"退出しました。相手への通知は確認できませんでした" : U"入室をキャンセルしました";
					feedbackUntil = t + 4;
				}
				return;
			}
			if (revision != room.state.revision)
			{
				revision = room.state.revision;
				placedAt = t;
			}
			if (started) match(t);
			else lobby(t);
		}
	};
}

void Main()
{
	Window::SetTitle(U"星の窓  |  STAR WINDOW");
	Window::SetStyle(WindowStyle::Sizable);
	Scene::Configure(SceneConfig::Fixed(star::Screen));
	Window::ResizeToFit(1280, 720);
	System::SetTerminationTriggers(UserAction::NoAction);

	star::Game game;
	while (System::Update())
	{
		game.frame();
	}
}
