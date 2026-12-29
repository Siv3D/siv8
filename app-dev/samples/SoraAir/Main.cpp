# include <Siv3D.hpp>

// SORA AIR  |  島めぐり航空便
// python3 app-dev/run.py app-dev/samples/SoraAir/Main.cpp
//
// 7 日間で全 12 島をつなぎ、日ごとの輸送目標を 4 回以上達成するとクリア。
// 丸い空港マーカーから別の空港へドラッグ。途中の空港もなぞれば 1 機で最大 4 島を往復。
// 空港や路線を選ぶと下部に操作盤が出る。右クリック・Esc で解除、Space で一時停止、F1 で遊び方。
//
// クリアまでの操作を再生する（輸送 1,043 人、乗り継ぎ 1,228 回、スタンプ 6 個）。
// python3 app-dev/run.py app-dev/samples/SoraAir/Main.cpp --seed 42 --fixed-fps 12 --input app-dev/samples/SoraAir/replay.json --capture 0,455,795,870
namespace sora
{
	constexpr Size Screen{ 1600, 900 };

	// 運航は整数の tick で管理する。波や雲などの演出にはシーンの秒数を使う。
	constexpr int32 TicksPerSecond = 120;
	constexpr int32 TicksPerDay = 40 * TicksPerSecond;
	constexpr int32 TurnaroundTicks = 3 * TicksPerSecond / 4;
	constexpr int32 CongestionLimitTicks = 18 * TicksPerSecond;
	constexpr double FlightSpeed = 175.0; // 1 秒あたりの移動距離

	constexpr int32 Days = 7;
	constexpr int32 InitialPorts = 6;
	constexpr int32 RequiredStamps = 4;
	constexpr int32 MaxStops = 4;
	constexpr int32 MaxPlanes = 4;

	struct Island
	{
		StringView code, name;
		Vec2 pos;
	};

	// 開港順に並べる。いちばん新しく開港した島が、その日の輸送目標になる。
	constexpr Island Islands[] = {
		{ U"MIN", U"みなと", { 780, 445 } },
		{ U"FUJ", U"ふじ",   { 468, 228 } },
		{ U"SAK", U"みさき", { 184, 433 } },
		{ U"KYO", U"みやこ", { 1152, 237 } },
		{ U"SAN", U"さんご", { 1110, 671 } },
		{ U"KAZ", U"かぜ",   { 480, 658 } },
		{ U"AKI", U"あき",   { 1420, 434 } },
		{ U"HOS", U"ほし",   { 819, 208 } },
		{ U"TET", U"てつ",   { 158, 683 } },
		{ U"HAN", U"はな",   { 1095, 453 } },
		{ U"HIN", U"ひの",   { 1448, 684 } },
		{ U"YUK", U"ゆき",   { 142, 224 } },
	};
	constexpr int32 PortCount = std::size(Islands);
	static_assert(PortCount == InitialPorts + Days - 1);

	const ColorF Ink{ U"#132F54" }, Deep{ U"#092443" }, Paper{ U"#FFFCEF" }, White{ 1.0 };
	const ColorF Muted{ U"#507187" }, Coral{ U"#F34C46" }, Gold{ U"#FFCE42" }, Jade{ U"#00846D" };
	const ColorF LineColors[] = {
		ColorF{ U"#FF523E" }, ColorF{ U"#424CF3" }, ColorF{ U"#FFAC10" }, ColorF{ U"#A837CD" },
		ColorF{ U"#0CA258" }, ColorF{ U"#EE3889" }, ColorF{ U"#1068A4" }, ColorF{ U"#B1673F" },
		ColorF{ U"#7857FA" }, ColorF{ U"#006658" }, ColorF{ U"#CB2854" },
	};
	constexpr int32 MaxLines = std::size(LineColors);

	Vec2 pos(int32 id)
	{
		return Islands[id].pos;
	}

	RectF tag(int32 id)
	{
		return { Arg::center = pos(id).movedBy(0, 42), 104, 34 };
	}

	// 開港のたびに航路が動かないよう、未開港の島の空港とラベルも避ける。
	// 飛行には距離を測れる曲線、描画には同じ曲線から一度だけ作った折れ線を使う。
	struct Leg
	{
		Spline2DMeasure path;
		LineString stroke;
		int32 duration = 0;

		void prepare(int32 a, int32 b)
		{
			const Vec2 p = pos(a), q = pos(b);
			const Vec2 delta = q - p;
			const double lift = Min(105.0, delta.length() * 0.135);
			const Vec2 normal = delta.normalized().rotated90() * ((delta.x > 0) ? -1 : 1);
			double best = 1e9;
			Vec2 control;
			for (const double bend : { 1.0, -1.0, 0.55, -0.55, 1.6, -1.6, 2.2, -2.2, 0.0 })
			{
				const Vec2 c = ((p + q) * 0.5 + normal * (2 * lift * bend));
				const Bezier2 arc{ p, c, q };
				double cost = Abs(1 - bend) * 4 + Abs(bend) * 3;
				for (int32 i = 0; i < PortCount; ++i)
				{
					if (i == a || i == b) continue;
					cost += Max(0.0, 68 - Geometry2D::Distance(arc, pos(i)));
					cost += Max(0.0, 28 - Geometry2D::Distance(arc, tag(i))) * 4;
				}
				for (int32 i = 1; i < 16; ++i)
				{
					const Vec2 v = arc.pointAt(i / 16.0);
					if (v.x < 40 || v.x > 1560 || v.y < 114 || v.y > 763) cost += 200;
				}
				if (cost < best)
				{
					best = cost;
					control = c;
				}
			}
			path = Spline2DMeasure{ Spline2DBuilder{ p }.quadTo(control, q).build() };
			path.spline().toLineStringAdaptive(stroke, 0.22);
			duration = static_cast<int32>(Math::Round(path.length() * TicksPerSecond / FlightSpeed));
		}
	};

	struct Chart
	{
		Leg legs[PortCount][PortCount];

		Chart()
		{
			for (int32 a = 0; a < PortCount; ++a)
			{
				for (int32 b = a + 1; b < PortCount; ++b) legs[a][b].prepare(a, b);
			}
		}

		const Leg& operator ()(int32 a, int32 b) const
		{
			const auto [from, to] = MinMax(a, b);
			return legs[from][to];
		}
	};

	// 経由地でも降りずにそのまま乗れる。搭乗時に同じ便で行く最後の空港を決める。
	struct Guest
	{
		int32 dest;
		int32 exit = -1;
	};

	struct Port
	{
		Array<Guest> queue;
		int32 next = 0;
		int32 heat = 0;
		int32 delivered = 0;
		bool expanded = false;
		int32 arrivalTick = -TicksPerSecond;
		int32 arrivals = 0;

		int32 waiting() const { return static_cast<int32>(queue.size()); }
		int32 capacity() const { return expanded ? 32 : 19; }
	};

	struct Plane
	{
		// stop は路線内の位置。elapsed は出発前なら負、出発後は飛行中の経過 tick。
		int32 stop = 0, dir = 1;
		int32 elapsed = -TurnaroundTicks;
		Array<Guest> cabin;
	};

	using Stops = Array<int32>;

	struct Service
	{
		Stops stops;
		Array<Plane> planes;
		bool wide = false;
		int32 carried = 0;

		bool active() const { return !stops.empty(); }
		int32 seats() const { return wide ? 12 : 7; }
		int32 fleet() const { return static_cast<int32>(planes.size()); }
		int32 last() const { return static_cast<int32>(stops.size()) - 1; }
		int32 origin(const Plane& p) const { return stops[p.stop]; }
		int32 target(const Plane& p) const { return stops[p.stop + p.dir]; }
		bool canExtend() const { return active() && stops.ssize() < MaxStops; }
		bool canExtendFrom(int32 i) const { return canExtend() && (stops.front() == i || stops.back() == i); }

		std::array<int32, MaxStops> departureTimes(const Chart& chart) const
		{
			std::array<int32, MaxStops> times{};
			for (int32 i = 1; i <= last(); ++i)
			{
				times[i] = times[i - 1] + TurnaroundTicks + chart(stops[i - 1], stops[i]).duration;
			}
			return times;
		}
	};

	enum class Result { Flying, Complete, Jammed, Disconnected, TooFewStamps };

	struct Plan
	{
		int32 time = 10'000'000; // 未接続。2 区間分を加算しても int32 に収まる値。
		int32 line = -1, exit = -1, direction = 0;
	};

	// 運航と旅客のシミュレーション。入力・描画から独立させ、乱数もゲームごとに持つ。
	struct Game
	{
		const Chart& chart;
		DefaultRNG rng;
		Port ports[PortCount];
		Service lines[MaxLines];
		Plan plan[PortCount][PortCount];
		int32 tick = 0, day = 1, open = InitialPorts;
		int32 spare = 5, upgrades = 0, delivered = 0, transfers = 0;
		int32 today = 0, stamps = 0, stampTick = -2 * TicksPerSecond;
		bool earned[Days]{};
		Result result = Result::Flying;
		int32 failed = -1;

		int32 focus() const { return open - 1; }
		int32 quota() const { return 14 + day; }
		bool awarded() const { return earned[day - 1]; }
		bool connected(int32 id) const { return id == 0 || plan[id][0].line >= 0; }

		explicit Game(const Chart& map, uint64 seed) : chart{ map }, rng{ seed }
		{
			for (int32 i = 0; i < open; ++i)
			{
				ports[i].next = Random(40, 275, rng);
				for (int32 j = 0; j < 3 + (i % 3); ++j) spawn(i);
			}
			// 初期便は運航中。最初の 1 路線を引くまで時計は止めておく。
			startLine({ 2, 1, 0 });
			addPlane(0);
			startLine({ 0, 3 });
			startLine({ 0, 4 });
			for (int32 n = 0; n < MaxLines; ++n)
			{
				auto& line = lines[n];
				for (auto& plane : line.planes)
				{
					plane.elapsed = chart(line.origin(plane), line.target(plane)).duration * Random(30, 68, rng) / 100;
					board(n, plane);
				}
			}
		}

		void spawn(int32 from)
		{
			int32 to = Random(0, open - 2, rng);
			if (to >= from) ++to;
			if (from != focus() && Random(0, 99, rng) < 15) to = focus();
			ports[from].queue.push_back({ to });
		}

		// 同じ便に乗り続けられる区間を 1 辺として、飛行時間・寄港時間・平均待ち時間の和を比較。
		// 便数や経路が変わった時だけ再計算する。
		void timetable()
		{
			for (auto& row : plan)
			{
				for (Plan& p : row) p = {};
			}
			for (int32 i = 0; i < PortCount; ++i) plan[i][i].time = 0;
			for (int32 n = 0; n < MaxLines; ++n)
			{
				const Service& service = lines[n];
				if (!service.active()) continue;
				const auto times = service.departureTimes(chart);
				const int32 wait = times[service.last()] / service.fleet();
				for (int32 i = 0; i <= service.last(); ++i)
				{
					for (int32 j = 0; j <= service.last(); ++j)
					{
						Plan& p = plan[service.stops[i]][service.stops[j]];
						const int32 cost = wait + Abs(times[i] - times[j]);
						if (cost < p.time) p = { cost, n, service.stops[j], (i < j ? 1 : -1) };
					}
				}
			}

			// ワーシャル–フロイド法で乗り継ぎを含む最短時間を求める。
			// 乗り継ぐ空港で再び経路を選べるよう、最初の便とその降機地点だけを引き継ぐ。
			for (int32 k = 0; k < open; ++k)
			{
				for (int32 i = 0; i < open; ++i)
				{
					for (int32 j = 0; j < open; ++j)
					{
						const int32 cost = plan[i][k].time + plan[k][j].time;
						if (cost < plan[i][j].time)
						{
							plan[i][j] = plan[i][k];
							plan[i][j].time = cost;
						}
					}
				}
			}
		}

		int32 vacancy() const
		{
			for (int32 n = 0; n < MaxLines; ++n) if (!lines[n].active()) return n;
			return -1;
		}

		int32 link(int32 a, int32 b) const
		{
			for (int32 n = 0; n < MaxLines; ++n)
			{
				const auto& service = lines[n];
				for (int32 i = 0; i < service.last(); ++i)
				{
					if ((service.stops[i] == a && service.stops[i + 1] == b)
						|| (service.stops[i] == b && service.stops[i + 1] == a)) return n;
				}
			}
			return -1;
		}

		// 増便は周回中の最大の時間間隔に投入。既存の飛行機と乗客は移動させない。
		void addPlane(int32 n)
		{
			auto& service = lines[n];
			if (!spare || service.fleet() >= MaxPlanes) return;
			const auto time = service.departureTimes(chart);
			const int32 cycle = 2 * time[service.last()];
			const auto offset = [&](int32 i, int32 dir) { return dir == 1 ? time[i] : cycle - time[i]; };
			int32 best = -1;
			Plane extra;
			for (int32 i = 0; i <= service.last(); ++i)
			{
				for (int32 dir : { 1, -1 })
				{
					if (i + dir < 0 || i + dir > service.last()) continue;
					const int32 interval = chart(service.stops[i], service.stops[i + dir]).duration + TurnaroundTicks;
					for (int32 t = 0; t < interval; t += TurnaroundTicks / 2)
					{
						int32 gap = cycle;
						for (const Plane& p : service.planes)
						{
							const int32 d = Abs(offset(p.stop, p.dir) + p.elapsed + TurnaroundTicks - offset(i, dir) - t);
							gap = Min(gap, d, cycle - d);
						}
						if (gap > best)
						{
							best = gap;
							extra.stop = i;
							extra.dir = dir;
							extra.elapsed = t - TurnaroundTicks;
						}
					}
				}
			}
			service.planes.push_back(std::move(extra));
			--spare;
			timetable();
		}

		int32 startLine(Stops stops)
		{
			const int32 n = vacancy();
			if (!spare || n < 0) return -1;
			lines[n].stops = std::move(stops);
			addPlane(n);
			return n;
		}

		void extend(int32 n, const Stops& added)
		{
			auto& service = lines[n];
			if (service.stops.front() == added.front())
			{
				// 先頭側への延長では既存機の位置も、新しく挿入した島の数だけずらす。
				service.stops.insert(service.stops.begin(), added.rbegin(), added.rend() - 1);
				for (auto& p : service.planes) p.stop += static_cast<int32>(added.size()) - 1;
			}
			else
			{
				service.stops.append(added.begin() + 1, added.end());
			}
			timetable();
		}

		// 減便・廃止時は機内の乗客を直前の空港に戻す。時刻表の更新は全機の処理後に 1 回だけ。
		void removePlanes(int32 n, int32 count)
		{
			auto& service = lines[n];
			for (int32 i = 0; i < count; ++i)
			{
				const auto& plane = service.planes.back();
				ports[service.origin(plane)].queue.append(plane.cabin);
				service.planes.pop_back();
				++spare;
			}
			if (service.planes.empty())
			{
				if (service.wide) ++upgrades;
				service = {};
			}
			timetable();
		}

		void board(int32 n, Plane& plane)
		{
			const auto& service = lines[n];
			const int32 from = service.origin(plane);
			ports[from].queue.erase_all_if([&](const Guest& guest)
			{
				if (plane.cabin.ssize() >= service.seats()) return false;
				const auto& trip = plan[from][guest.dest];
				if (trip.line != n || trip.direction != plane.dir) return false;
				plane.cabin << Guest{ guest.dest, trip.exit };
				return true;
			});
		}

		void land(Service& service, Plane& p)
		{
			p.stop += p.dir;
			if (p.stop == 0 || p.stop == service.last()) p.dir = -p.dir;
			p.elapsed = -TurnaroundTicks;
			const int32 id = service.origin(p);
			auto& port = ports[id];
			int32 count = 0;
			p.cabin.erase_all_if([&](const Guest& g)
			{
				if (g.exit != id) return false;
				if (g.dest == id)
				{
					++delivered;
					++port.delivered;
					++count;
				}
				else
				{
					port.queue.push_back(g);
					++transfers;
				}
				++service.carried;
				return true;
			});
			if (count)
			{
				port.arrivals = count;
				port.arrivalTick = tick;
			}
			if (id == focus())
			{
				today += count;
				if (!awarded() && today >= quota())
				{
					++stamps;
					++upgrades;
					earned[day - 1] = true;
					stampTick = tick;
				}
			}
		}

		void step()
		{
			if (result != Result::Flying) return;
			++tick;
			for (int32 i = 0; i < open; ++i)
			{
				auto& port = ports[i];
				if (--port.next <= 0)
				{
					spawn(i);
					port.next = Random(250, 389, rng) - (day - 1) * 11;
				}
			}
			for (int32 n = 0; n < MaxLines; ++n)
			{
				auto& service = lines[n];
				for (Plane& p : service.planes)
				{
					if (++p.elapsed < 0) continue;
					if (p.elapsed == 0) board(n, p);
					else if (p.elapsed >= chart(service.origin(p), service.target(p)).duration) land(service, p);
				}
			}
			for (int32 i = 0; i < open; ++i)
			{
				auto& port = ports[i];
				if (port.waiting() > port.capacity()) ++port.heat;
				else port.heat = Max(0, port.heat - 3);
				if (port.heat >= CongestionLimitTicks)
				{
					failed = i;
					result = Result::Jammed;
					return;
				}
			}
			if (tick % TicksPerDay != 0) return;
			if (day == Days)
			{
				for (int32 i = 1; i < open; ++i)
				{
					if (connected(i)) continue;
					failed = i;
					result = Result::Disconnected;
					return;
				}
				result = stamps >= RequiredStamps ? Result::Complete : Result::TooFewStamps;
				return;
			}
			++day;
			++open;
			++spare;
			today = 0;
			for (int32 j = 0; j < 5; ++j) spawn(focus());
		}
	};

	namespace ui
	{
		constexpr RectF Pause{ 1260, 28, 53, 53 };
		constexpr RectF SpeedKey(int32 i) { return { 1320 + 58 * i, 28, 52, 53 }; }
		constexpr RectF Help{ 1515, 26, 57, 57 };
		constexpr RectF Mission{ 24, 786, 446, 92 };
		constexpr RectF Desk{ 489, 786, 1087, 92 };
		constexpr RectF Less{ 882, 809, 46, 46 };
		constexpr RectF More{ 999, 809, 46, 46 };
		constexpr RectF Upgrade{ 1070, 809, 246, 46 };
		constexpr RectF CloseLine{ 1332, 809, 158, 46 };
		constexpr RectF Clear{ 1508, 809, 46, 46 };
		constexpr RectF Back{ 852, 683, 330, 60 };
		constexpr RectF Restart{ 418, 683, 330, 60 };
		constexpr RectF Again{ 625, 635, 350, 64 };
		constexpr int32 Rates[]{ 1, 2, 4 };

		RectF badge(int32 n)
		{
			return { 669 + n * 77, 807, 66, 50 };
		}

		RectF firstTarget()
		{
			return { Arg::center = pos(InitialPorts - 1).movedBy(0, 82 + 3 * Math::Sin(4 * Scene::Time())), 116, 32 };
		}
	}

	// 地図の選択とドラッグ。ドラッグ中は draft に経由地を仮置きし、離したときに路線を確定する。
	struct Control
	{
		Vec2 cursor = Vec2::Zero(), press = Vec2::Zero();
		int32 speed = 1;
		bool paused = true, opening = true, help = false, dragging = false;
		int32 port = -1, line = -1, hot = -1, hotLine = -1, extension = -1;
		Stops draft;
		String message;
		double notice = 0, confirm = 0;
		bool restart = false;

		bool over(RectF r) const { return r.intersects(cursor); }
		bool click(RectF r) const { return MouseL.down() && over(r); }
		bool mapActive(const Game& g) const { return !help && g.result == Result::Flying && draft.empty(); }
		bool showFirstTarget(const Game& g) const
		{
			return opening && port < 0 && line < 0 && !g.connected(g.focus());
		}

		void say(StringView text)
		{
			message = text;
			notice = 2.4;
		}

		void clear()
		{
			port = line = extension = -1;
			draft.clear();
			dragging = false;
			confirm = 0;
			notice = 0;
		}

		void pickLine(int32 n)
		{
			clear();
			line = n;
		}

		void findTarget(const Game& g)
		{
			hot = hotLine = -1;
			if (over(ui::Desk))
			{
				if (port < 0 && line < 0 && draft.empty())
				{
					for (int32 i = 0; i < MaxLines; ++i)
					{
						if (g.lines[i].active() && over(ui::badge(i))) hotLine = i;
					}
				}
				return;
			}
			if (over(ui::Mission) || cursor.y < 96) return;
			if (showFirstTarget(g) && over(ui::firstTarget()))
			{
				hot = g.focus();
				return;
			}
			for (int32 i = 0; i < g.open; ++i)
			{
				if (cursor.distanceFromSq(pos(i)) < 32 * 32 || tag(i).stretched(4).intersects(cursor))
				{
					hot = i;
					return;
				}
			}
			if (!draft.empty()) return;
			double best = 17 * 17;
			for (int32 n = 0; n < MaxLines; ++n)
			{
				const auto& service = g.lines[n];
				for (int32 i = 0; i < service.last(); ++i)
				{
					const auto& leg = g.chart(service.stops[i], service.stops[i + 1]);
					if (const auto hit = leg.path.spline().computeClosestPoint(cursor); hit && hit->distanceSq < best)
					{
						hotLine = n;
						best = hit->distanceSq;
					}
				}
			}
		}

		void trace(const Game& g)
		{
			if (hot < 0 || hot == draft.back()) return;
			// 通った島に引き返すと、その島より先の経由地を取り消す。
			if (const auto index = draft.indexOf(hot))
			{
				draft.resize(*index + 1);
				return;
			}

			// 延長する路線と下書きは端の 1 島を共有する。
			const int32 previousStops = (extension < 0) ? 0 : g.lines[extension].last();
			if (previousStops + draft.ssize() < MaxStops) draft << hot;
		}

		void release(Game& g)
		{
			const int32 ext = extension;
			Stops stops = std::move(draft);
			const bool tapped = !dragging;
			clear();
			if (tapped && hot == stops.front())
			{
				port = hot;
				return;
			}
			if (hot < 0 || stops.size() < 2) return;
			if (hot != stops.back())
			{
				say(U"1 路線は 4 島までです");
				return;
			}
			for (size_t i = 1; i < stops.size(); ++i)
			{
				const int32 duplicate = g.link(stops[i - 1], stops[i]);
				if (duplicate >= 0)
				{
					line = duplicate;
					say(U"この区間は運航中です。増便は下の ＋ から");
					return;
				}
				if (ext >= 0 && g.lines[ext].stops.contains(stops[i]))
				{
					say(U"同じ島には 2 回寄れません");
					return;
				}
			}
			if (ext >= 0)
			{
				g.extend(ext, stops);
				line = ext;
			}
			else if (g.startLine(std::move(stops)) < 0)
			{
				say(g.spare ? U"路線は最大 11 本です" : U"予備機がありません。路線を選び、端からドラッグで延長できます");
				return;
			}
			if (opening)
			{
				opening = paused = false;
			}
		}

		void desk(Game& g)
		{
			if (click(ui::Mission))
			{
				clear();
				port = g.focus();
			}
			else if (port < 0 && line < 0)
			{
				for (int32 i = 0; i < MaxLines; ++i)
				{
					if (g.lines[i].active() && click(ui::badge(i))) pickLine(i);
				}
			}
			else if (click(ui::Clear)) clear();
			else if (line >= 0)
			{
				auto& service = g.lines[line];
				if (click(ui::Less) && service.fleet() > 1) g.removePlanes(line, 1);
				else if (click(ui::More) && service.fleet() < MaxPlanes)
				{
					if (g.spare) g.addPlane(line);
					else say(U"予備機がありません。ほかの路線を減便すると機体が戻ります");
				}
				else if (click(ui::Upgrade) && !service.wide)
				{
					if (g.upgrades > 0)
					{
						--g.upgrades;
						service.wide = true;
					}
					else say(U"今日の輸送目標を達成して、強化券を獲得しよう");
				}
				else if (click(ui::CloseLine))
				{
					if (confirm > 0)
					{
						g.removePlanes(line, service.fleet());
						clear();
					}
					else confirm = 2;
				}
			}
			else if (click(ui::Upgrade) && !g.ports[port].expanded)
			{
				if (g.upgrades > 0)
				{
					--g.upgrades;
					g.ports[port].expanded = true;
				}
				else say(U"今日の輸送目標を達成して、強化券を獲得しよう");
			}
		}

		void input(Game& g, double dt)
		{
			notice = Max(0.0, notice - dt);
			confirm = Max(0.0, confirm - dt);
			cursor = Cursor::PosF();
			const bool cancel = MouseR.down() || KeyEscape.down();
			if (g.result != Result::Flying)
			{
				if (KeyEnter.down() || click(ui::Again)) restart = true;
				return;
			}
			// この作例では固定フレーム実行を収録・再生用とし、ウィンドウを切り替えても進める。
			if (!Window::GetState().focused && !Scene::GetFixedDeltaTime())
			{
				paused = true;
				if (!draft.empty()) clear();
				return;
			}
			if (help)
			{
				if (KeyF1.down() || cancel || click(ui::Back))
				{
					help = false;
					confirm = 0;
				}
				else if (click(ui::Restart))
				{
					if (confirm > 0) restart = true;
					else confirm = 2;
				}
				return;
			}
			if (cancel)
			{
				clear();
				return;
			}
			findTarget(g);
			if (!draft.empty())
			{
				dragging |= cursor.distanceFromSq(press) >= 6 * 6 || (hot >= 0 && hot != draft.front());
				if (dragging) trace(g);
				if (MouseL.up()) release(g);
				else if (!MouseL.pressed()) clear();
				return;
			}
			if (KeyF1.down() || click(ui::Help))
			{
				help = true;
				hot = hotLine = -1;
				confirm = 0;
				return;
			}
			if (KeySpace.down() || click(ui::Pause))
			{
				opening = false;
				paused = !paused;
			}
			const Input keys[]{ Key1, Key2, Key3 };
			for (int32 i = 0; i < 3; ++i)
			{
				if (keys[i].down() || click(ui::SpeedKey(i)))
				{
					speed = ui::Rates[i];
					opening = paused = false;
				}
			}
			if (hot >= 0 || hotLine >= 0 || over(ui::Pause) || over(ui::Help)
				|| over(ui::SpeedKey(0)) || over(ui::SpeedKey(1)) || over(ui::SpeedKey(2)))
			{
				Cursor::RequestStyle(CursorStyle::Hand);
			}
			if (!MouseL.down()) return;
			if (over(ui::Desk) || over(ui::Mission)) desk(g);
			else if (hot >= 0)
			{
				extension = (line >= 0 && g.lines[line].canExtendFrom(hot)) ? line : -1;
				draft = { hot };
				press = cursor;
				notice = confirm = 0;
			}
			else if (cursor.y >= 96) pickLine(hotLine);
		}

		void advance(Game& g, FixedStepClock& timer, double dt)
		{
			if (paused || help || !draft.empty() || g.result != Result::Flying) return;
			const int32 before = g.day;
			for ([[maybe_unused]] auto step : timer.advance(dt * speed))
			{
				g.step();
			}
			if (g.day != before)
			{
				say(Format(Islands[g.focus()].name, U"島が開港！　予備機 ＋1"));
			}
			if (g.result != Result::Flying)
			{
				clear();
				hot = hotLine = -1;
			}
		}
	};

	// 島ごとの絵葉書。地面の原点を空港とし、奥から手前に描き重ねる。
	namespace scenery
	{
		constexpr ColorF Cream = Color{ 255, 248, 210 };
		constexpr ColorF Coral = Color{ 254, 89, 52 };
		constexpr ColorF Tile = Color{ 175, 53, 55 };
		constexpr ColorF Gold = Color{ 255, 194, 53 };
		constexpr ColorF Shade = Color{ 42, 78, 99 };
		constexpr ColorF Slate = Color{ 69, 119, 139 };
		constexpr ColorF Ice = Color{ 158, 208, 219 };
		constexpr ColorF Pine = Color{ 17, 104, 94 };
		constexpr ColorF Leaf = Color{ 42, 165, 93 };
		constexpr ColorF Lime = Color{ 158, 213, 70 };
		constexpr ColorF Cast{ 0.02, 0.23, 0.28, 0.30 };

		// 同じ輪郭を少しずつずらし、浅瀬、砂浜、斜面、草原を作る。
		void shore(int32 id)
		{
			const Vec2 rim[] = {
				{ -105, -4 }, { -87, -26 }, { -54, -37 }, { -33, -35 },
				{ 7, -49 }, { 42, -35 }, { 71, -35 }, { 100, -15 },
				{ 106, 6 }, { 91, 23 }, { 50, 29 }, { 22, 39 },
				{ -22, 35 }, { -52, 27 }, { -81, 29 }, { -99, 16 }
			};
			Array<Vec2> edge{ Arg::reserve = std::size(rim) };
			for (size_t i = 0; i < std::size(rim); ++i)
			{
				const double r = Math::Sin(5.7 * id + i * 7.8);
				const double s = Math::Cos(7.4 * id + i * 1.1);
				edge << (rim[i] * Vec2{ 1.0 + r * 0.09, 1.0 + s * 0.28 });
			}
			const auto beach = Spline2D::FromCatmullRom(edge, CloseRing::Yes).toPolygon(0.3);
			const bool frost = (id == 11);
			const bool sand = (id == 4);
			beach.drawFrame({ 0, 6 }, 28, ColorF{ 0.35, 1.0, 0.90, 0.21 });
			beach.drawFrame({ 0, 6 }, 16, ColorF{ 0.47, 1.0, 0.84, 0.37 });
			beach.drawFrame({ 0, 7 }, 5, ColorF{ 0.92, 1.0, 1.0, 0.90 });
			beach.draw({ 0, 7 }, frost ? Slate : ColorF{ Color{ 209, 143, 88 } });
			beach.draw({ 0, 4 }, frost ? Ice : ColorF{ Color{ 255, 215, 132 } });
			beach.draw(frost ? ColorF{ Palette::White } : Cream);
			const Transformer2D hill{ Mat3x2::Scale(sand ? 0.86 : 0.93, sand ? 0.67 : 0.82) };
			beach.draw({ 1, -3 }, frost ? Ice : Pine);
			beach.draw({ 0, -7 }, frost ? ColorF{ Palette::White } : Leaf);
			beach.draw({ 0, -10 }, Pattern::LinearGradient{ { -30, -30 }, { 24, 38 },
				frost ? ColorF{ Palette::White } : ColorF{ Color{ 218, 231, 78 } }, frost ? Ice : Leaf });
		}

		void rock(Vec2 pos, double s)
		{
			const Transformer2D at{ Mat3x2::Scale(s).translated(pos) };
			Ellipse{ 0, 1, 13, 5 }.draw(ColorF{ 0.65, 1, 0.91, 0.45 });
			Ellipse{ 0, 0, 11, 3 }.draw(Cream);
			Quad{ -9, 1, -5, -8, 3, -11, 9, 1 }.draw(Slate);
			Triangle{ -9, 1, -5, -8, 3, -11 }.draw(Ice);
			Triangle{ 0, 2, 3, -11, 9, 1 }.draw(Shade);
			Ellipse{ -1, -9, 5, 2 }.draw(Lime);
		}

		void tree(double x, double y, double s, bool blossom = false)
		{
			const Transformer2D at{ Mat3x2::Scale(s).translated(x, y) };
			Ellipse{ 3, 0, 8, 3 }.draw(Cast);
			RectF{ -1, -11, 2, 11 }.draw(Shade);
			Ellipse{ 0, -11, 7, 9 }.draw(blossom ? ColorF{ Color{ 222, 97, 123 } } : Pine);
			Ellipse{ -1.4, -13, 6, 7 }.draw(blossom ? ColorF{ Color{ 255, 150, 162 } } : Leaf);
			Circle{ -2, -16, 3.8 }.draw(blossom ? ColorF{ Color{ 255, 213, 207 } } : Lime);
		}

		void grove(double x, double y, bool blossom = false)
		{
			tree(x, y - 6, 1.35, blossom);
			tree(x - 10, y, 0.92, blossom);
			tree(x + 6, y + 3, 0.76);
			tree(x - 3, y + 5, 0.53, blossom);
		}

		void fir(double x, double y, double s)
		{
			const Transformer2D at{ Mat3x2::Scale(s).translated(x, y) };
			Ellipse{ 2, 1, 6, 2 }.draw(Cast);
			RectF{ -1, -5, 2, 6 }.draw(Shade);
			for (double b : { -3, -9, -14 })
			{
				const double w = 8 + b * 0.2;
				Triangle{ -w, b, 0, b - 15, w, b }.draw(Pine);
				Triangle{ -w, b, 0, b - 15, -1, b - 2 }.draw(Leaf);
			}
		}

		void cottage(double x, double y, double s = 1, ColorF roof = Coral)
		{
			const Transformer2D at{ Mat3x2::Scale(s).translated(x, y) };
			Ellipse{ 2, 0, 13, 3 }.draw(Cast);
			RectF{ -9, -9, 18, 9 }.draw(Cream);
			RectF{ 2, -9, 7, 9 }.draw(Ice);
			RectF{ -6, -6, 4, 6 }.draw(Shade);
			RectF{ 4, -6, 2, 3 }.draw(Slate);
			Quad{ -11, -8, -6, -15, 6, -15, 2, -8 }.draw(roof);
			Triangle{ 2, -8, 6, -15, 11, -8 }.draw(Tile);
			Line{ -6, -15, 6, -15 }.draw(1.5, Gold);
		}

		double tilt(int32 id)
		{
			return 4_deg * Math::Sin(id * 9.1 + 0.8);
		}

		void runway(double angle)
		{
			const Transformer2D at{ Mat3x2::Rotate(angle).translated(0, 7) };
			RectF{ -84, -5, 168, 10 }.draw(Shade).drawFrame(1.4, Cream);
			for (int32 dir : { -1, 1 })
			{
				for (int32 i = 2; i <= 7; ++i)
					RectF{ dir * 10.0 * i - 2, -0.55, 4, 1.1 }.draw(Cream);
				for (double y : { -3.0, -0.5, 2.0 })
					RectF{ dir * 78.0 - 3, y, 6, 1 }.draw(Cream);
				Circle{ dir * 84.0, 0, 1.4 }.draw(Coral);
			}
		}

		void city()
		{
			grove(-75, -15);
			grove(64, -18);
			for (int32 i = 0; i < 10; ++i)
			{
				const double x = i * 13 - 57;
				constexpr double heights[] = { 15, 37, 58, 31, 47, 20, 34, 21, 41, 27 };
				const double h = heights[i];
				const double y = -15 - h;
				RectF{ x - 9, y, 17, h }.draw(i % 2 ? Cream : Ice);
				RectF{ x + 2, y, 6, h }.draw(Slate);
				RectF{ x - 9, y, 17, 2 }.draw(Palette::White);
				for (double row = y + 4; row < -17; row += 5)
					RectF{ x - 7, row, 7, 2.5 }.draw(i % 2 ? Ice : Slate);
			}
			{
				const Transformer2D at{ Mat3x2::Translate(18, -10) };
				Line{ 0, -50, 0, -95 }.draw(2.5, Coral);
				for (double y : { -72, -80, -88 })
					Line{ 0, y, 0, y - 4 }.draw(2.8, Cream);
				for (double side : { -1, 1 })
				{
					Bezier2{ { side * 20, 0 }, { side * 6, -19 }, { 0, -69 } }.draw(5, Coral);
					Line{ side * 14, -9, -side * 9, -25 }.draw(2.5, Coral);
					Line{ side * 8, -25, -side * 5, -47 }.draw(2.5, Coral);
				}
				RectF{ -11, -32, 22, 6 }.draw(Cream);
				RectF{ -12, -33, 24, 2 }.draw(Coral);
				RectF{ -7, -61, 14, 6 }.draw(Cream);
				RectF{ -8, -62, 16, 2 }.draw(Coral);
			}
			cottage(-51, -6);
			tree(-38, -5, 1.1);
			cottage(49, -8);
		}

		void mountain(double x, double y, double s, bool volcano = false)
		{
			const Transformer2D at{ Mat3x2::Scale(s).translated(x, y) };
			const ColorF left = volcano ? Color{ 197, 106, 73 } : Color{ 82, 146, 191 };
			const ColorF right = volcano ? Color{ 108, 67, 82 } : Color{ 51, 83, 136 };
			Polygon{ { -71, 0 }, { -36, -24 }, { -9, -73 }, { 10, -73 }, { 38, -26 },
				{ 69, -5 }, { 34, 3 }, { -25, 6 } }.draw(left);
			Polygon{ { -4, -28 }, { 7, -72 }, { 10, -73 }, { 38, -26 }, { 69, -5 },
				{ 34, 3 }, { 13, -4 }, { 3, -42 } }.draw(right);
			Triangle{ -60, -4, -8, -65, -23, -21 }.draw(volcano ? Coral : Ice);
			Triangle{ -17, -1, 0, -60, -9, -6 }.draw(right);
			Polygon{ { -33, -30 }, { -9, -73 }, { 10, -73 }, { 32, -36 }, { 16, -49 },
				{ 19, -30 }, { 5, -52 }, { -8, -37 }, { -9, -51 } }.draw(volcano ? Coral : Cream);
			Triangle{ 4, -73, 10, -73, 32, -36 }.draw(volcano ? Gold : Ice);
			if (volcano)
			{
				Ellipse{ 0, -73, 10, 3 }.draw(Gold);
				Circle{ 0, -83, 5 }.draw(Cream);
				Circle{ 6, -90, 7 }.draw(Cream);
				Circle{ 16, -94, 9 }.draw(Cream);
				Circle{ 25, -96, 6 }.draw(Cream);
			}
			else
			{
				Line{ -63, -32, -17, -32 }.draw(LineCap::Round, LineCap::Round, 4, ColorF{ 1, 0.82 });
				Line{ -48, -37, -31, -37 }.draw(LineCap::Round, LineCap::Round, 2, Cream);
			}
		}

		void beacon()
		{
			grove(-59, -12);
			grove(75, -12);
			tree(6, -8, 0.84);
			cottage(-30, -15, 1.3);
			cottage(-8, -19);
			const Transformer2D at{ Mat3x2::Translate(42, -12) };
			Ellipse{ 8, 0, 31, 6 }.draw(Cast);
			Quad{ -18, 0, -10, -57, 10, -57, 18, 0 }.draw(Cream);
			Quad{ -16, -14, -14, -29, 14, -29, 16, -14 }.draw(Coral);
			Quad{ -12, -42, -10, -56, 10, -56, 12, -42 }.draw(Coral);
			Quad{ 6, 0, 2, -57, 10, -57, 18, 0 }.draw(Cast);
			RectF{ -4, -11, 7, 11 }.rounded(2).draw(Shade);
			RectF{ -15, -60, 30, 5 }.draw(Shade);
			RectF{ -9, -76, 18, 16 }.draw(Gold);
			RectF{ -5, -74, 8, 10 }.draw(Cream);
			for (double x : { -9, 0, 9 })
				Line{ x, -76, x, -60 }.draw(2, Shade);
			Triangle{ -14, -75, 0, -86, 14, -75 }.draw(Coral);
			Line{ 0, -87, 0, -93 }.draw(1.8, Shade);
		}

		void pagoda()
		{
			grove(57, -18, true);
			grove(-70, -13);
			cottage(36, -12, 1.25);
			const Transformer2D at{ Mat3x2::Translate(-21, -11) };
			Line{ 0, -65, 0, -95 }.draw(2.3, Shade);
			for (int32 i = 0; i < 5; ++i)
				Circle{ 0, -78.0 - i * 3.2, 3.2 - 0.36 * i }.draw(Gold);
			for (int32 i = 3; i >= 0; --i)
			{
				const double y = -16 * i;
				const double w = 39 - 5 * i;
				const double tip = y - (i == 3 ? 32 : 23);
				RectF{ -w * 0.61, y - 17, w * 1.22, 17 }.draw(Coral);
				for (int32 j = -2; j <= 2; ++j)
					RectF{ j * w * 0.22 - 2.2, y - 11, 4.4, 8 }.draw(Cream);
				RectF{ -w * 0.73, y - 3, w * 1.46, 3 }.draw(Tile);
				Polygon{ { -w, y - 19 }, { -w * 0.56, y - 20 }, { 0, tip },
					{ w * 0.56, y - 20 }, { w, y - 19 }, { w - 7, y - 13 }, { 7 - w, y - 13 } }.draw(Shade);
				Line{ 7 - w, y - 13, w - 7, y - 13 }.draw(1.4, Gold);
			}
			grove(-36, 4, true);
		}

		void palm(double x, double y, double s)
		{
			const Transformer2D at{ Mat3x2::Scale(s).translated(x, y) };
			Bezier2{ { 0, 0 }, { 7, -21 }, { -4, -42 } }.draw(4.5, Tile);
			for (int32 i = 0; i < 6; ++i)
			{
				const Transformer2D leaf{ Mat3x2::Rotate(i * 54_deg).translated(-4, -42) };
				Polygon{ { 0, 0 }, { 6, -7 }, { 16, -6 }, { 24, 3 }, { 14, 0 }, { 13, -3 },
					{ 11, 1 } }.draw(i % 2 ? Pine : Leaf);
				Triangle{ 0, 0, 6, -7, 16, -6 }.draw(i % 2 ? Leaf : Lime);
			}
			Circle{ -6, -39, 3 }.draw(Gold);
			Circle{ -1, -39, 2 }.draw(Coral);
		}

		void resort()
		{
			tree(-67, -8, 0.76);
			palm(-53, -12, 1.2);
			palm(-24, -23, 0.84);
			palm(73, -11, 0.76);
			tree(55, -7, 0.68);
			for (double x : { 8, 24, 40 })
			{
				const double y = -26 + x * 0.26;
				Line{ x, y, x, y - 14 }.draw(1.7, Shade);
				Ellipse{ x, y - 14, 12, 6 }.draw(Cream);
				Triangle{ x - 7, y - 9, x, y - 19, x + 7, y - 9 }.draw(Coral);
			}
			Line{ 59, 21, 82, 45 }.draw(9, Tile);
			Line{ 59, 20, 82, 44 }.draw(7, Gold);
			cottage(65, 34, 0.82, Gold);
			cottage(86, 41, 0.95);
		}

		void turbine(double x, double y, double s, double angle)
		{
			const Transformer2D at{ Mat3x2::Scale(s).translated(x, y) };
			Quad{ -4, 0, -1, -53, 1, -53, 4, 0 }.draw(Cream);
			for (int32 i = 0; i < 3; ++i)
			{
				const Transformer2D blade{ Mat3x2::Rotate(i * 120_deg + angle).translated(0, -53) };
				Quad{ -1, 0, -4, -15, -1, -37, 1, -37 }.draw(Cream);
				Line{ 0, -32, 0, -37 }.draw(2.1, Coral);
			}
			Circle{ 0, -53, 4 }.draw(Coral);
		}

		void shrine()
		{
			grove(-67, -11, true);
			fir(16, -15, 0.91);
			fir(29, -20, 1.3);
			fir(73, -10, 1.1);
			grove(58, -16, true);
			cottage(47, -8, 1.3, Slate);
			const Transformer2D at{ Mat3x2::Translate(-21, -10) };
			for (int32 side : { -1, 1 })
			{
				Line{ 26.0 * side, 0, 21.0 * side, -62 }.draw(10, Tile);
				Line{ 26.0 * side - 1.5, 0, 21.0 * side - 1.5, -62 }.draw(7, Coral);
				RectF{ 26.0 * side - 6, -9, 12, 10 }.draw(Shade);
			}
			RectF{ -37, -46, 74, 6 }.draw(Coral);
			RectF{ -5, -59, 10, 17 }.draw(Gold);
			RectF{ -4, -58, 8, 15 }.draw(Shade);
			Bezier2{ { -42, -63 }, { 0, -55 }, { 42, -63 } }.draw(9, Coral);
			Bezier2{ { -46, -72 }, { 0, -60 }, { 46, -72 } }.draw(6, Shade);
			Line{ -35, -46, 35, -46 }.draw(1.5, Gold);
		}

		void observatory()
		{
			for (int32 i = 0; i < 6; ++i)
				fir(i * 15 - 47, -24, 1.0 + i % 3 * 0.33);
			const Transformer2D at{ Mat3x2::Translate(17, -14) };
			Circle{ 0, -29, 35 }.draw(Arg::left = Cream, Arg::right = Ice);
			RectF{ -35, -29, 70, 29 }.draw(Cream);
			RectF{ 13, -29, 22, 29 }.draw(Ice);
			for (int32 i = -2; i <= 2; ++i)
				RectF{ i * 12.0 - 4, -19, 8, 8 }.draw(Slate);
			Bezier2{ { 5, -61 }, { 22, -50 }, { 21, -27 } }.draw(10, Shade);
			Line{ 18, -44, 46, -71 }.draw(11, Slate);
			Line{ 42, -68, 50, -76 }.draw(16, Shade);
			RectF{ -38, -31, 76, 5 }.draw(Coral);
			tree(40, 0, 1.2);
		}

		void harbor()
		{
			for (double x : { -49, 22 })
			{
				const double y = (x < 0 ? -61 : -80);
				Line{ x, -18, x + 6, y - 11 }.draw(6, Tile);
				Line{ x + 17, -18, x + 6, y - 11 }.draw(6, Coral);
				Line{ x - 12, y, x + 47, y }.draw(6, Coral);
				Line{ x + 6, y - 13, x + 46, y }.draw(2, Gold);
				Line{ x + 40, y, x + 40, y + 26 }.draw(1.5, Shade);
				RectF{ x + 33, y + 26, 14, 7 }.draw(Gold);
				RectF{ x - 1, y + 3, 13, 11 }.draw(Cream);
				RectF{ x + 1, y + 4, 9, 4 }.draw(Shade);
			}
			for (int32 i = 0; i < 9; ++i)
			{
				const double x = (i % 3) * 37 - 53 + (i / 3) * 5;
				const double y = -29 + i / 3 * 9;
				RectF{ x, y, 36, 10 }.draw(i % 2 ? Slate : Coral);
				RectF{ x, y, 36, 2 }.draw(i % 2 ? Ice : Gold);
				for (int32 j = 1; j < 9; ++j)
					RectF{ x + j * 4.0, y + 3, 2, 7 }.draw(Cast);
			}
			grove(-74, -6);
			cottage(66, -7, 0.86, Slate);
		}

		void orchard()
		{
			grove(-63, -20);
			grove(-30, -26, true);
			grove(-8, -31, true);
			grove(17, -31, true);
			grove(68, -17, true);
			cottage(40, -14, 1.4);
			for (int32 row = 0; row < 6; ++row)
			{
				const Color colors[] = { { 144, 85, 201 }, { 248, 130, 167 }, { 255, 196, 36 } };
				const Vec2 p{ row * 14 - 49, -29 };
				Line{ p, p.movedBy(-25, 24) }.draw(8, colors[row % 3]);
				for (int32 j = 0; j < 6; ++j)
					Circle{ p.movedBy(-4 * j, 4 * j + (j % 2 ? -3 : 2)), 1.4 }.draw(Cream);
			}
		}

		void garden(int32 id)
		{
			// 草むら、花、陽だまり。配置はゲーム用の乱数に影響させない。
			for (int32 i = 0; i < 36; ++i)
			{
				const double x = 84 * Math::Sin(i * 7.1 + id);
				const double y = -9 + 17 * Math::Cos(i * 4.3 + id);
				Ellipse{ x, y, 2.5, 0.9 }.draw(ColorF{ 1, 0.4 });
				if (i % 3 == 0)
					Circle{ x + 3, y - 0.5, 1.5 }.draw(i % 2 ? Gold : Cream);
			}
		}

		void island(int32 id, Vec2 center)
		{
			const Transformer2D at{ Mat3x2::Translate(center) };
			const double side = id % 2 ? -1 : 1;
			if (id % 3 != 0)
			{
				const double x = (98 + 11 * Math::Cos(id)) * side;
				const double y = -42 + 13 * Math::Cos(4 * id);
				rock({ x, y }, 0.96 + 0.27 * Math::Sin(id));
				if (id % 3 == 2)
					rock({ x + side * 13, y + 5 }, 0.51);
			}
			shore(id);
			if (id != 11) garden(id);
			switch (id)
			{
			case 0:
				city();
				break;
			case 1:
				mountain(-11, -24, 1.1);
				grove(-66, -10);
				grove(50, -10);
				cottage(28, -11);
				cottage(-42, -11, 0.85, Gold);
				fir(74, -9, 0.72);
				break;
			case 2:
			{
				const Transformer2D mirror{ Mat3x2::Scale(-1.0, 1.0) };
				beacon();
				break;
			}
			case 3:
				pagoda();
				break;
			case 4:
				resort();
				break;
			case 5:
				tree(-76, -6, 0.8);
				tree(-43, -17, 0.95);
				cottage(-41, -6);
				grove(33, -7);
				break;
			case 6:
				shrine();
				break;
			case 7:
				observatory();
				cottage(-35, -10);
				grove(-62, -11);
				break;
			case 8:
				harbor();
				break;
			case 9:
				orchard();
				break;
			case 10:
				mountain(17, -23, 0.86, true);
				tree(-72, -10, 0.84);
				palm(-54, -15, 0.71);
				cottage(-30, -12);
				grove(66, -9);
				break;
			case 11:
				mountain(28, -23, 1);
				mountain(-33, -21, 0.72);
				for (int32 i = 0; i < 8; ++i)
					fir(-74 + 17 * i, -12 + 3 * (i % 2), 0.6 + i % 3 * 0.27);
				cottage(57, -9, 1.1);
				break;
			}
			runway(tilt(id));
			if (id % 3 != 1)
				rock({ (-107 + 7 * Math::Sin(id)) * side, 36 + 8 * Math::Sin(8 * id) }, 0.73);
		}
	}

	// 波や船の動きと、島や浅瀬などの静止画を分けておく。
	struct Sea
	{
		Layer2D water{ Screen };
		Array<Layer2D> land;
		Layer2D cloud{ Size{ 296, 138 } };

		Sea()
		{
			const GradientRamp blue{
				{ 0.0, ColorF{ U"#5ADEDE" } }, { 0.28, ColorF{ U"#22B9D5" } },
				{ 0.68, ColorF{ U"#128FC3" } }, { 1.0, ColorF{ U"#1264AA" } }
			};
			water.render([&]
			{
				Rect{ Screen }.draw(blue.linear({ 340, 0 }, { 780, 1030 }));
				DefaultRNG rng{ 86 };
				for (int32 i = 0; i < 14; ++i)
				{
					const Vec2 p{ Random(-150, 1860, rng), 0 };
					const double width = Random(10, 150, rng);
					Quad{ p, p.movedBy(width, 0), p.movedBy(width - 710, 900), p.movedBy(-790, 900) }
						.draw(Pattern::LinearGradient{ p, p.movedBy(0, 700), White.withAlpha(0.065), White.withAlpha(0) });
				}
				for (int32 i = 0; i < 84; ++i)
				{
					const Vec2 p{ Random(-510, 1560, rng), Random(0, 900, rng) };
					const Vec2 q = p.movedBy(Random(170, 750, rng), Random(-95, 55, rng));
					const Vec2 bend{ 0, Random(12, 102, rng) };
					const Bezier3 arc{ p, p.lerp(q, 0.32) - bend, p.lerp(q, 0.64) + bend, q };
					const double w = Random(3, 48, rng);
					const ColorF tint = (i % 2 ? White : Ink).withAlpha(0.044);
					arc.drawStroke(28, [&](double u)
					{
						return StrokeSample{ w * Math::Sin(Math::Pi * u), tint, tint.withAlpha(0.0) };
					});
				}
				for (int32 i = 0; i < 1350; ++i)
				{
					const Vec2 p{ Random(0, 1600, rng), Random(0, 900, rng) };
					const double w = Random(1.5, 14.0, rng);
					Ellipse{ p, w, 0.6 + w * 0.047 }.draw(White.withAlpha(Random(0.035, 0.21, rng)));
				}
			});
			land.reserve(PortCount);
			for (int32 i = 0; i < PortCount; ++i)
			{
				land.emplace_back(Size{ 340, 222 }).render([&]
				{
					const Vec2 center{ 170, 122 };
					Ellipse{ center, 170, 84 }.draw(ColorF{ 0.26, 1, 0.84, 0.98 }, ColorF{ 0, 1, 0.85, 0 });
					scenery::island(i, center);
				});
			}
			cloud.render([]
			{
				const Circle puffs[]{ { 61, 85, 30 }, { 109, 72, 49 }, { 158, 56, 52 },
					{ 206, 74, 39 }, { 242, 88, 28 }, { 29, 99, 16 } };
				for (const auto& c : puffs) Circle{ c.center.movedBy(4, 10), c.r }.draw(ColorF{ U"#8DD4EB" });
				Ellipse{ 146, 103, 143, 24 }.draw(ColorF{ U"#8DD4EB" });
				for (const auto& c : puffs)
				{
					c.draw(White);
					Circle{ c.center.movedBy(4, 7), c.r - 3 }.draw(ColorF{ U"#D4F4F8" });
				}
				Ellipse{ 145, 100, 142, 17 }.draw(ColorF{ U"#D4F4F8" });
				Ellipse{ 110, 100, 100, 6 }.draw(White);
			});
		}

		void sail(Vec2 p, double scale, ColorF sailColor, double t) const
		{
			const Transformer2D at{ Mat3x2::Scale(scale).translated(p) };
			Triangle{ -95, -3, -10, 1, -55, 3 }.draw(White.withAlpha(0.42));
			Triangle{ -65, 9, -9, 3, -28, 7 }.draw(White.withAlpha(0.58));
			Ellipse{ 0, 3, 23, 3 }.draw(Ink.withAlpha(0.26));
			const Transformer2D roll{ Mat3x2::Rotate(0.05 * Math::Sin(2.2 * t + p.y)) };
			Quad{ -20, -3, 22, -3, 14, 2, -14, 2 }.draw(Ink);
			Line{ -19, -3, 21, -3 }.draw(2.8, Paper);
			Line{ -2, -3, -2, -42 }.draw(1.7, Ink);
			Triangle{ -4, -41, -4, -7, -20, -7 }.draw(Paper);
			Triangle{ 0, -35, 16, -7, 0, -7 }.draw(sailColor);
			Triangle{ -2, -42, -11, -40, -2, -38 }.draw(Coral);
		}

		void draw(const Game& g, double t) const
		{
			water.draw();
			for (int32 i = 0; i < 135; ++i)
			{
				const Vec2 p{ Math::Fmod(1747.4 * i + t * 3, 1620.0) - 10, Math::Fmod(265.83 * i, 903.0) };
				const double k = Math::Pow(0.5 + 0.5 * Math::Sin(2.8 * t + i * 13.8), 5);
				if (k < 0.08) continue;
				const ColorF c = White.withAlpha(k * 0.77);
				Line{ p.movedBy(-6 * k, 0), p.movedBy(6 * k, 0) }.draw(LineStyle::Round, 2, c);
				if (i % 5 == 0) Line{ p.movedBy(0, -5 * k), p.movedBy(0, 5 * k) }.draw(1.7, c);
			}
			sail({ Math::Fmod(314 + 11 * t, 1770.0) - 50, 557 }, 0.91, Gold, t);
			sail({ Math::Fmod(1407 + 14 * t, 1770.0) - 50, 306 }, 0.7, Coral, t);
			sail({ Math::Fmod(894 + 7 * t, 1770.0) - 50, 730 }, 0.58, Paper, t);
			for (int32 i = 0; i < 9; ++i)
			{
				const Vec2 p{ Math::Fmod(i * 623.3 + t * (i % 3 + 2) * 2, 2010.0) - 180, 108.0 + i * 96 };
				const Transformer2D at{ Mat3x2::Scale(0.33 + 0.19 * (i % 4)).translated(p) };
				cloud.draw({ -147, -67 }, ColorF{ 1.0, 0.26 });
			}
			for (int32 i = 0; i < g.open; ++i)
			{
				const int32 openedAt = TicksPerDay * (i - InitialPorts + 1);
				const double since = (i < InitialPorts) ? 1.0 : Math::Saturate((g.tick - openedAt) / (0.57 * TicksPerSecond));
				const double ripple = Math::Fmod(t * 0.43 + 0.37 * i, 1.0);
				Ellipse{ pos(i).movedBy(0, 2), 104 + ripple * 43, 41 + ripple * 26 }
					.drawFrame(1.7, White.withAlpha(0.36 * (1 - ripple)));
				land[i].draw(pos(i).movedBy(-170, -122 + 28 * (1 - since) * (1 - since)), ColorF{ 1, since });
			}
			{
				const Transformer2D at{ Mat3x2::Translate(pos(5)) };
				scenery::turbine(-63, -9, 0.63, 12_deg + t * 1.25);
				scenery::turbine(-10, -17, 1, 38_deg + t * 0.97);
				scenery::turbine(53, -10, 0.78, -15_deg + t * 1.1);
			}

			// 夕焼け、薄暮、夜明け。運航情報の手前には色を重ねない。
			const double phase = (g.tick % TicksPerDay) / static_cast<double>(TicksPerDay);
			const double dusk = Math::Saturate((phase - 0.58) * 8) * Math::Saturate((0.88 - phase) * 9);
			const double night = Math::Saturate((phase - 0.74) * 10) * Math::Saturate((1.0 - phase) * 13);
			if (dusk > 0)
			{
				Rect{ Screen }.draw(Arg::top = ColorF{ 1, 0.47, 0.30, 0.56 * dusk },
					Arg::bottom = ColorF{ 0.54, 0.08, 0.45, 0.31 * dusk });
				const ScopedRenderStates2D glow{ BlendState::Additive };
				Ellipse{ 332, -20, 745, 556 }.draw(ColorF{ 1, 0.48, 0.08, 0.76 * dusk }, Gold.withAlpha(0));
			}
			if (night > 0)
			{
				Rect{ Screen }.draw(Arg::top = ColorF{ 0.11, 0.055, 0.35, 0.64 * night },
					Arg::bottom = ColorF{ 0.03, 0.08, 0.26, 0.85 * night });
				const ScopedRenderStates2D glow{ BlendState::Additive };
				const Vec2 beacon = pos(2).movedBy(-42, -80);
				const Vec2 ray = Vec2{ 238, 0 }.rotated(1.6 * t);
				Triangle{ beacon, beacon + ray.rotated(-10_deg), beacon + ray.rotated(10_deg) }
					.draw(Paper.withAlpha(night * 0.8), Paper.withAlpha(0), Paper.withAlpha(0));
				Circle{ beacon, 20 }.draw(Paper.withAlpha(night), Gold.withAlpha(0));
				Circle{ pos(0).movedBy(18, -104), 9 }.draw(Coral.withAlpha(night), Coral.withAlpha(0));
				for (int32 i = 0; i < g.open; ++i)
				{
					for (int32 side : { -1, 1 })
					{
						const Vec2 dir = Vec2{ side, 0 }.rotated(scenery::tilt(i));
						const Vec2 origin = pos(i).movedBy(0, 7);
						const Vec2 p = origin + dir * 84;
						Circle{ p, 17 }.draw(Gold.withAlpha(night), Gold.withAlpha(0));
						Circle{ p, 2.5 }.draw(Paper.withAlpha(night));
						for (int32 j = 3; j < 8; ++j)
							Circle{ origin + dir * (10 * j), 1.3 }.draw(Paper.withAlpha(night));
					}
				}
			}
		}
	};

	Polygon aircraftBody()
	{
		return Spline2DBuilder{ { 0, -25 } }
			.cubicTo({ 3, -25 }, { 5, -20 }, { 5, -13 })
			.lineTo({ 5, -7 }).lineTo({ 22, 3 }).quadTo({ 24, 4 }, { 23, 9 })
			.lineTo({ 4, 4 }).lineTo({ 3, 15 }).lineTo({ 10, 20 }).lineTo({ 10, 23 })
			.lineTo({ 0, 21 }).lineTo({ -10, 23 }).lineTo({ -10, 20 }).lineTo({ -3, 15 })
			.lineTo({ -4, 4 }).lineTo({ -23, 9 }).quadTo({ -24, 4 }, { -22, 3 })
			.lineTo({ -5, -7 }).lineTo({ -5, -13 })
			.cubicTo({ -5, -20 }, { -3, -25 }, { 0, -25 }).build(CloseRing::Yes).toPolygon();
	}

	// 角の丸みも半券の切り欠きも同じ輪郭で作る。
	Polygon ticket(double w, double h, double split)
	{
		return Spline2DBuilder{ { 18, 0 } }.lineTo({ split - 8, 0 })
			.cubicTo({ split - 8, 11 }, { split + 8, 11 }, { split + 8, 0 })
			.lineTo({ w - 18, 0 }).quadTo({ w, 0 }, { w, 18 })
			.lineTo({ w, h - 18 }).quadTo({ w, h }, { w - 18, h })
			.lineTo({ split + 8, h }).cubicTo({ split + 8, h - 11 }, { split - 8, h - 11 }, { split - 8, h })
			.lineTo({ 18, h }).quadTo({ 0, h }, { 0, h - 18 })
			.lineTo({ 0, 18 }).quadTo({ 0, 0 }, { 18, 0 }).build(CloseRing::Yes).toPolygon(0.24);
	}

	// フォント、輪郭、背景は再スタート時にも作り直さない。
	struct View
	{
		const Font text{ FontMethod::MSDF, 36, Typeface::Bold };
		const Font number{ FontMethod::MSDF, 44, Typeface::Oxanium_ExtraBold };
		const Font title{ FontMethod::MSDF, 64, 10, Typeface::ChangaOne_Italic };
		const Polygon plane = aircraftBody();
		const Polygon stub = ticket(ui::Mission.w, ui::Mission.h, 323);
		const Sea sea;
		static constexpr int32 WakeSegments = 14;
		LineString leftWake{ WakeSegments + 1 }, rightWake{ WakeSegments + 1 };

		void jp(StringView s, Vec2 p, double size = 18, ColorF col = Ink) const
		{
			text(s).drawAt(size, p, col);
		}

		void cap(StringView s, Vec2 p, double size = 20, ColorF col = Ink) const
		{
			number(s).drawBaseAt(size, p.movedBy(0, number.capHeight(size) * 0.5), col);
		}

		void jet(Vec2 p, double angle, double size, ColorF paint, bool wide) const
		{
			const Transformer2D at{ Mat3x2::Scale(size).rotated(angle).translated(p) };
			plane.draw(Vec2{ 3, 12 }.rotated(-angle), Deep.withAlpha(0.22));
			plane.drawFrame(3.8, Deep);
			plane.draw(Pattern::LinearGradient{ { -2, -1 }, { 5, 5 }, White, ColorF{ U"#CBE7F3" } });
			for (int32 side : { -1, 1 })
			{
				const double x = side * 10;
				RectF{ x - 2.3, -7, 4.6, 11 }.rounded(2).draw(Ink);
				RectF{ x - 1.9, -5.5, 3.8, 8 }.rounded(1).draw(paint);
				Line{ 21 * side, 4, 21 * side, 8 }.draw(3, paint);
				Line{ 1 * side, 18, 9 * side, 21 }.draw(3.5, paint);
				if (wide) RectF{ side * 15.5 - 1.75, -2.5, 3.5, 8 }.rounded(1.5).draw(Ink);
			}
			Ellipse{ 0, -16, 3.7, 2.3 }.draw(Ink);
			Line{ 0, 9, 0, 21 }.draw(LineStyle::Round, 3.6, paint);
			for (int32 i = 0; i < 4; ++i) Circle{ -2.1, i * 4 - 9, 0.84 }.draw(Muted);
		}

		void flights(const Game& g, const Control& c)
		{
			for (int32 n = 0; n < MaxLines; ++n)
			{
				const auto& line = g.lines[n];
				const bool bold = (c.line == n || c.hotLine == n);
				for (int32 i = 0; i < line.last(); ++i)
				{
					const auto& stroke = g.chart(line.stops[i], line.stops[i + 1]).stroke;
					stroke.draw(bold ? 16 : 11, Ink.withAlpha(0.35));
					stroke.draw(bold ? 13 : 9, Paper);
					stroke.draw(bold ? 8 : 5.6, LineColors[n]);
				}
			}
			for (int32 n = 0; n < MaxLines; ++n)
			{
				const auto& line = g.lines[n];
				for (const Plane& f : line.planes)
				{
					if (f.elapsed < 0) continue;
					const int32 a = line.origin(f), b = line.target(f);
					const Leg& leg = g.chart(a, b);
					const double length = leg.path.length();
					const double d = length * f.elapsed / leg.duration;
					const double size = Math::Saturate(Min(d, length - d) / 66);
					if (size < 0.12) continue;

					// 曲線は空港番号の小さい方が始点。逆方向の便は終点から距離を測る。
					const auto sample = [&](double distance)
					{
						return leg.path.sampleAtDistance(a < b ? distance : length - distance);
					};
					const auto tr = sample(d);
					const Vec2 dir = (a < b) ? tr.tangent : -tr.tangent;
					const double wakeLength = Min(103.0, d);
					for (int32 j = 0; j <= WakeSegments; ++j)
					{
						const double u = static_cast<double>(j) / WakeSegments;
						const auto tail = (j == 0) ? tr : sample(d - wakeLength * u);
						const Vec2 offset = tail.tangent.rotated90() * ((10 + 7 * u) * size);
						leftWake[j] = tail.point - offset;
						rightWake[j] = tail.point + offset;
					}
					leftWake.drawStroke(3.5 * size, 0, White.withAlpha(0.86));
					rightWake.drawStroke(3.5 * size, 0, White.withAlpha(0.86));
					jet(tr.point, dir.getAngle(), (line.wide ? 1.29 : 1.06) * Math::Sqrt(size), LineColors[n], line.wide);
					if (n == c.line && size >= 0.9 && !c.dragging)
					{
						const Vec2 label = tr.point.movedBy(0, -40);
						const bool full = (f.cabin.ssize() == line.seats());
						RectF{ Arg::center = label, 65, 24 }.rounded(10).draw(full ? Gold : Deep);
						cap(Format(f.cabin.size(), U"/", line.seats()), label, 16, full ? Deep : White);
					}
				}
			}
		}

		void preview(const Game& g, const Control& c, double t) const
		{
			const auto dotted = [&](int32 a, int32 b, ColorF col)
			{
				const auto& stroke = g.chart(a, b).stroke;
				stroke.draw(6, Ink.withAlpha(0.23));
				stroke.draw(LineStyle::Dashed((a < b ? 1 : -1) * t * 8), 4.5, col);
			};
			if (c.showFirstTarget(g) && c.draft.empty())
			{
				dotted(0, g.focus(), Gold);
				const auto& path = g.chart(0, g.focus()).path;
				const double u = 0.14 + 0.72 * Math::Saturate(Math::Fmod(t, 2.5) * 0.57);
				const auto s = path.sampleAtDistance(path.length() * u);
				Triangle{ s.point, 19, s.tangent.getAngle() }.draw(Gold).drawFrame(2, Ink);
			}
			if (!c.dragging) return;
			for (size_t i = 1; i < c.draft.size(); ++i) dotted(c.draft[i - 1], c.draft[i], Gold);
			if (c.hot != c.draft.back())
			{
				const Vec2 p = pos(c.draft.back());
				const Bezier2 loose{ p, p.lerp(c.cursor, 0.5).movedBy(0, -Min(96.0, p.distanceFrom(c.cursor) * 0.22)), c.cursor };
				loose.draw(6, Ink.withAlpha(0.23));
				loose.draw(LineStyle::Dashed(t * 8), 4.5, Gold);
			}
		}

		void airport(const Game& g, const Control& c, int32 i, int32 passengers, double t) const
		{
			const Port& a = g.ports[i];
			const Vec2 p = pos(i);
			const bool visited = c.draft.contains(i);
			const bool endpoint = c.line >= 0 && g.lines[c.line].canExtendFrom(i);
			const bool active = c.hot == i || c.port == i || visited || endpoint;
			const bool goal = i == g.focus();
			const bool crowded = a.waiting() > a.capacity();
			const double load = static_cast<double>(a.waiting()) / a.capacity();
			const ColorF gauge = load > 1 ? Coral : (load > 0.68 ? Gold : ColorF{ U"#01CA9A" });
			if (!g.connected(i) || crowded)
			{
				const double wave = Math::Fmod(t * 0.9, 1.0);
				Circle{ p, 28 + wave * 23 }.drawFrame(5 * (1 - wave), (crowded ? Coral : Gold).withAlpha(1 - wave));
			}
			if (active) Circle{ p, 32 }.drawGlow(15, Gold, 1.2).drawFrame(3, Gold);
			Circle{ p, 24 }.drawShadow({ 0, 4 }, 10, 2, Deep.withAlpha(0.47)).draw(Deep).drawFrame(2.8, White);
			Circle{ p, 20 }.drawFrame(3.5, Muted);
			if (load > 0) Circle{ p, 20 }.drawArc(LineCap::Round, 0, Math::TwoPi * Math::Saturate(load), 2, 2, gauge);
			cap(Format(a.waiting()), p, 21, crowded ? Gold : White);
			const ColorF col = (active || goal) ? Gold : Paper;
			tag(i).rounded(10).drawShadow({ 0, 3 }, 6, 0, Deep.withAlpha(0.32)).draw(col);
			cap(Islands[i].code, p.movedBy(-25, 42), 18);
			jp(Islands[i].name, p.movedBy(22, 41), 15);
			if (goal || a.expanded)
			{
				const Vec2 badge = p.movedBy(21, -18);
				Circle{ badge, 12 }.draw(goal ? Gold : Jade).drawFrame(2, Ink);
				if (goal) Shape2D::Star(9, badge).draw(Ink);
				else cap(U"+", badge, 21, White);
			}
			const double u = (g.tick - a.arrivalTick) / static_cast<double>(TicksPerSecond);
			if (crowded)
			{
				RectF{ Arg::center = p.movedBy(0, -49), 118, 30 }.rounded(10).draw(Coral).drawFrame(2, Paper);
				jp(Format(U"混雑  あと ", (CongestionLimitTicks - a.heat + TicksPerSecond - 1) / TicksPerSecond, U"秒"), p.movedBy(0, -50), 15, White);
			}
			else if (u < 1.0)
			{
				const Vec2 at = p.movedBy(0, -44 - 32 * u);
				const double alpha = Math::Saturate((1 - u) * 4);
				const auto style = TextStyle::RoundOutline(0, 9, Ink.withAlpha(alpha));
				title(U"+", a.arrivals).drawAt(style, 35, at, Gold.withAlpha(alpha));
			}
			if (passengers > 0)
			{
				Circle{ p.movedBy(53, 27), 15 }.draw(Coral).drawFrame(2, Paper);
				cap(Format(passengers), p.movedBy(53, 27), 16, White);
			}
		}

		void brand() const
		{
			const auto outline = TextStyle::RoundOutlineShadow(0, 5.6, Deep, { 0, 6 }, Deep.withAlpha(0.4));
			const Vec2 p{ 75, 55 };
			Circle{ p, 34 }.draw(Deep);
			Circle{ p, 30 }.draw(Pattern::LinearGradient{ p.movedBy(0, -18), p.movedBy(0, 19), Gold, Coral });
			for (int32 i = 0; i < 3; ++i)
			{
				Line{ 30 + i * 7, 56 + i * 7, 72, 56 + i * 7 }.draw(LineStyle::Round, 4, Paper);
			}
			plane.drawTransformed(54_deg, p.movedBy(5, -2), Paper);
			title(U"SORA").drawBase(outline, 53, 120, 73, White);
			title(U"AIR").drawBase(outline, 53, 251, 73, Gold);
		}

		void button(const Control& c, RectF r, StringView s, ColorF fill, ColorF ink, double size = 18, bool modal = false) const
		{
			const bool hot = (modal || !c.help) && c.draft.empty() && c.over(r);
			if (hot) Cursor::RequestStyle(CursorStyle::Hand);
			r.rounded(12).draw(hot ? fill.lerp(Gold, 0.28) : fill);
			if (hot) r.rounded(12).drawFrame(2, Gold);
			jp(s, r.center().movedBy(0, -1), size, ink);
		}

		void header(const Game& g, const Control& c) const
		{
			brand();
			const int32 remaining = g.day * TicksPerDay - g.tick;
			const double phase = 1.0 - remaining / static_cast<double>(TicksPerDay);
			const RectF strip{ 550, 18, 672, 72 };
			strip.rounded(22).drawShadow({ 0, 5 }, 16, 0, Deep.withAlpha(0.22)).draw(Paper);
			for (double x : { 752, 923, 1071 }) Line{ x, 33, x, 75 }.draw(2, Muted.withAlpha(0.22));
			const Vec2 clock{ 591, 54 };
			Circle{ clock, 23 }.drawFrame(4, ColorF{ U"#C9DFE2" });
			if (phase > 0) Circle{ clock, 23 }.drawArc(LineCap::Round, 0, Math::TwoPi * phase, 2, 2, Coral);
			for (int32 i = 0; i < 8; ++i)
			{
				const Vec2 v = Vec2{ 0, 1 }.rotated(45_deg * i);
				Line{ clock + v * 12, clock + v * 15 }.draw(LineStyle::Round, 2.5, ColorF{ U"#FA952D" });
			}
			Circle{ clock, 8.8 }.draw(Gold);
			cap(Format(U"DAY ", g.day, U" / ", Days), { 681, 43 }, 22);
			jp(Format(U"あと ", (remaining + TicksPerSecond - 1) / TicksPerSecond, U" 秒"), { 679, 68 }, 15, Muted);

			const auto stat = [&](double x, StringView label, int32 count)
			{
				jp(label, { x, 37 }, 14, Muted);
				cap(Format(count), { x, 65 }, 28);
			};
			for (Vec2 at : { Vec2{ 800, 54 }, Vec2{ 781, 58 } })
			{
				Circle{ at.movedBy(0, -10), 6 }.draw(Jade);
				RectF{ Arg::center = at.movedBy(0, 6), 17, 15 }.rounded(5).draw(Jade);
			}
			stat(861, U"輸送人数", g.delivered);
			{
				const Transformer2D at{ Mat3x2::Scale(0.75).rotated(43_deg).translated(963, 53) };
				plane.draw(ColorF{ U"#3265CB" });
			}
			stat(1024, U"予備機", g.spare);
			Shape2D::Star(20, { 1110, 54 }, -12_deg).draw(Gold).drawFrame(2, ColorF{ U"#E48E16" });
			stat(1170, U"強化券", g.upgrades);

			RectF{ 1250, 18, 251, 72 }.rounded(22).drawShadow({ 0, 4 }, 12, 0, Deep.withAlpha(0.29)).draw(Ink);
			const bool stopped = c.paused || !c.draft.empty();
			const bool interactive = c.mapActive(g);
			ui::Pause.rounded(13).draw(stopped ? Gold : (interactive && c.over(ui::Pause) ? Muted : Ink));
			if (stopped) Triangle{ { 1288, 54 }, 24, 90_deg }.draw(Deep);
			else
			{
				for (int32 x : { 1276, 1290 }) Rect{ x, 43, 7, 23 }.rounded(2).draw(Paper);
			}
			for (int32 i = 0; i < 3; ++i)
			{
				const RectF r = ui::SpeedKey(i);
				const bool active = !stopped && c.speed == ui::Rates[i];
				r.rounded(13).draw(active ? Gold : (interactive && c.over(r) ? Muted : Ink));
				cap(Format(ui::Rates[i], U"x"), r.center(), 22, active ? Ink : Paper);
			}
			Circle{ ui::Help.center(), 29 }.drawShadow({ 0, 4 }, 14, 0, Deep.withAlpha(0.27))
				.draw(interactive && c.over(ui::Help) ? Gold : Paper);
			cap(U"?", ui::Help.center(), 32);
		}

		void mission(const Game& g, const Control& c) const
		{
			const Vec2 p = ui::Mission.pos;
			stub.draw(p.movedBy(0, 5), Deep.withAlpha(0.29));
			stub.draw(p, Paper);
			Line{ 347, 799, 347, 865 }.draw(LineStyle::Dashed, 1.7, Muted.withAlpha(0.5));
			const ColorF accent = g.awarded() ? Jade : Coral;
			jp(g.awarded() ? U"本日達成！" : U"今日の目的地", { 105, 806 }, 15, accent);
			jp(Format(Islands[g.focus()].name, U"島へ"), { 103, 834 }, 21);
			cap(Format(g.today, U" / ", g.quota()), { 256, 830 }, 25);
			RectF{ 49, 856, 273, 7 }.rounded(4).draw(ColorF{ U"#DAE4E3" });
			if (g.today)
			{
				RectF{ 49, 856, 273 * Math::Saturate(g.today / static_cast<double>(g.quota())), 7 }.rounded(4).draw(accent);
			}
			jp(U"スタンプ", { 408, 807 }, 15, Muted);
			Shape2D::Star(14, { 377, 840 }, -13_deg).draw(Gold).drawFrame(1.7, ColorF{ U"#E2931F" });
			if (g.stamps >= RequiredStamps) jp(Format(g.stamps, U" 個"), { 422, 838 }, 22, Jade);
			else cap(Format(g.stamps, U"/", RequiredStamps), { 422, 840 }, 23);
			for (int32 i = 0; i < Days; ++i)
			{
				Circle{ 372 + 12 * i, 862, 4 }.draw(g.earned[i] ? Jade : (i + 1 < g.day ? Coral : ColorF{ U"#CDDBDD" }));
			}
			if (c.mapActive(g) && c.over(ui::Mission))
			{
				stub.drawFrame(p, 3, Gold);
				Cursor::RequestStyle(CursorStyle::Hand);
			}
		}

		void desk(const Game& g, const Control& c) const
		{
			mission(g, c);
			ui::Desk.rounded(19).drawShadow({ 0, 6 }, 16, 0, Deep.withAlpha(0.31)).draw(Ink);
			const ColorF pale{ U"#BEDCEB" }, blue{ U"#295076" };
			if (c.dragging)
			{
				jp(c.extension < 0 ? U"新規路線" : U"路線延長", { 576, 831 }, 21, Gold);
				for (size_t i = 0; i < c.draft.size(); ++i)
				{
					const double x = 712 + 115 * i;
					if (i) Line{ x - 72, 832, x - 43, 832 }.draw(LineStyle::Dashed, 3, Gold);
					RectF{ Arg::center = Vec2{ x, 832 }, 86, 44 }.rounded(12).draw(Paper);
					cap(Islands[c.draft[i]].code, { x, 832 }, 22);
				}
				jp(U"空港で離して決定　／　右クリックで中止", { 1354, 832 }, 17, White);
				return;
			}
			if (c.line < 0 && c.port < 0)
			{
				jp(U"運航路線", { 576, 818 }, 21, White);
				jp(U"選んで編集", { 576, 846 }, 15, pale);
				Line{ 643, 803, 643, 861 }.draw(1.5, pale.withAlpha(0.34));
				int32 end = 0;
				for (int32 i = 0; i < MaxLines; ++i)
				{
					const auto& service = g.lines[i];
					if (!service.active()) continue;
					end = i + 1;
					const RectF r = ui::badge(i);
					const bool hover = c.mapActive(g) && (c.over(r) || c.hotLine == i);
					r.rounded(13).draw(hover ? Paper : blue);
					if (hover) Cursor::RequestStyle(CursorStyle::Hand);
					Line{ r.x + 11, 819, r.x + 55, 819 }.draw(LineStyle::Round, 7, LineColors[i]);
					for (int32 j = 0; j <= service.last(); ++j)
					{
						Circle{ r.x + 11 + 44.0 * j / service.last(), 819, 3.4 }.draw(White).drawFrame(1.2, Ink);
					}
					cap(Format(i + 1), r.center().movedBy(0, 8), 18, hover ? Ink : White);
					if (service.wide) Shape2D::Star(8, r.center().movedBy(19, 8)).draw(Gold);
				}
				if (end <= 6)
				{
					const double center = (669 + 77 * end + 1565) * 0.5;
					if (c.opening)
					{
						jp(U"みなと から かぜ へドラッグして就航", { center, 817 }, 21, Gold);
						jp(U"7 日間で全 12 島を結び、スタンプを 4 個集めよう", { center, 848 }, 16, White);
					}
					else
					{
						jp(end < 5 ? U"途中の空港もなぞると、最大 4 島を往復" : U"毎朝、新しい島と予備機が 1 機追加", { center, 817 }, 18, Gold);
						jp(U"空港の数字は待ち人数。混む前に待合室を拡張しよう", { center, 847 }, 15, Paper);
					}
				}
				return;
			}

			button(c, ui::Clear, U"×", blue, White, 28);
			if (c.line >= 0)
			{
				const auto& service = g.lines[c.line];
				const double x = 523;
				RectF{ x, 805, 44, 27 }.rounded(8).draw(LineColors[c.line]);
				cap(Format(c.line + 1), { x + 22, 819 }, 19, White);
				String route;
				for (const int32 i : service.stops)
				{
					if (!route.empty()) route += U" - ";
					route += Islands[i].code;
				}
				cap(route, { 718, 819 }, 19, Paper);
				jp(service.canExtend() ? U"端の空港からドラッグで延長できます" :
					U"4 島を往復中。これ以上は延長できません", { 689, 849 }, 15, pale);
				button(c, ui::Less, U"−", blue, service.fleet() == 1 ? Muted : Paper, 24);
				jp(Format(service.fleet(), U" 機"), { 964, 831 }, 18, Paper);
				button(c, ui::More, U"＋", blue, service.fleet() >= MaxPlanes || !g.spare ? Muted : Gold, 23);
				button(c, ui::Upgrade, service.wide ? U"大型機で運航中　12 席" : U"大型化　7 → 12 席　★1",
					service.wide ? blue : Gold, service.wide ? Paper : Ink, 17);
				button(c, ui::CloseLine, c.confirm > 0 ? U"廃止を確定" : U"路線廃止", c.confirm > 0 ? Coral : blue, Paper);
			}
			else
			{
				const Port& a = g.ports[c.port];
				cap(Islands[c.port].code, { 566, 815 }, 25, Gold);
				jp(Format(Islands[c.port].name, U"空港"), { 568, 848 }, 17, Paper);
				jp(Format(U"搭乗待ち  ", a.waiting(), U" / ", a.capacity(), U" 人　　 到着累計  ", a.delivered, U" 人"), { 848, 817 }, 18, White);
				jp(U"各島の赤い数字は、この空港から向かう人数", { 848, 848 }, 15, pale);
				button(c, ui::Upgrade, a.expanded ? U"拡張済み　32 人" : U"待合室　19 → 32 人　★1",
					a.expanded ? blue : Gold, a.expanded ? Paper : Ink, 17);
				jp(g.connected(c.port) ? U"接続済み" : U"未接続", { 1410, 832 }, 18, g.connected(c.port) ? pale : Gold);
			}
		}

		void status(const Game& g, const Control& c) const
		{
			if (c.help || g.result != Result::Flying) return;
			if (c.dragging && !c.showFirstTarget(g)) return;
			String hint;
			ColorF fill = Deep, ink = Paper;
			if (c.notice > 0) hint = c.message;
			else if (g.tick - g.stampTick < 2 * TicksPerSecond)
			{
				hint = U"目標達成！　スタンプ ＆ 強化券 ＋1";
				fill = Gold;
				ink = Ink;
			}
			else if (c.line >= 0)
			{
				const auto& line = g.lines[c.line];
				hint = c.paused ? U"停止中　｜　この便を待つ人" : U"この便を待つ人";
				for (const int32 i : line.stops)
				{
					const auto& q = g.ports[i].queue;
					const auto count = q.count_if([&](const Guest& v) { return g.plan[i][v.dest].line == c.line; });
					hint += Format(U"　", Islands[i].code, U"  ", count);
				}
			}
			else if (c.paused && !c.opening) hint = U"一時停止中　　Space で再開";
			else if (!c.dragging && c.port < 0 && c.hotLine >= 0)
			{
				const Service& line = g.lines[c.hotLine];
				hint = Format(U"路線 ", c.hotLine + 1, U"　");
				for (const int32 i : line.stops) hint += Format(Islands[i].code, U"  ");
				hint += Format(U"　", line.fleet(), U" 機　", line.carried, U" 人輸送");
			}
			if (!hint.empty())
			{
				const Vec2 center{ 800, 756 };
				const double w = text(hint).region(18).w + 52;
				RectF{ Arg::center = center, w, 43 }.rounded(21).drawShadow({ 0, 3 }, 9, 0, Deep.withAlpha(0.2)).draw(fill);
				jp(hint, center.movedBy(0, -1), 18, ink);
			}
			else if (c.showFirstTarget(g))
			{
				const RectF target = ui::firstTarget();
				target.rounded(12).draw(Gold);
				jp(U"ここへ就航", target.center().movedBy(0, -1), 16);
			}
		}

		void guide(const Control& c) const
		{
			Rect{ Screen }.draw(Deep.withAlpha(0.66));
			RectF{ 358, 103, 884, 693 }.rounded(30).drawShadow({ 0, 12 }, 45, 0, Deep.withAlpha(0.42)).draw(Paper);
			title(U"FLIGHT GUIDE").drawAt(46, 800, 162, Ink);
			jp(U"7 日間で全 12 島をひとつにつなぎ、スタンプを 4 個以上集めよう。", { 800, 220 }, 20, Jade);
			const auto chapter = [&](int32 index, StringView a, StringView b)
			{
				const double y = 283.0 + 91 * index;
				Circle{ 445, y + 12, 23 }.draw(Ink);
				cap(Format(index + 1), { 445, y + 12 }, 25, Gold);
				text(a).draw(21, 492, y - 18, Ink);
				text(b).draw(17, 492, y + 16, Muted);
			};
			chapter(0, U"空港から空港へドラッグ。1 機で最大 4 島を往復",
				U"途中の空港もなぞって経由地に。乗客は目的地まで自動で乗り継ぎます。");
			chapter(1, U"毎日 1 島が開港し、予備機が 1 機届きます",
				U"路線を選んで端の空港から引くと、機体を増やさずに延長できます。");
			chapter(2, U"星印の島へ目標人数を届け、スタンプと強化券を獲得",
				U"強化券は路線の大型化か空港の拡張に。混みやすい乗り継ぎ空港に注目。");
			chapter(3, U"空港の数字は待ち人数。定員超過が 18 秒続くと運航停止",
				U"定員内に戻ると回復します。減便・廃止時は乗客が直前の空港に戻ります。");
			Line{ 420, 610, 1180, 610 }.draw(LineStyle::Dashed, 2, Muted.withAlpha(0.35));
			jp(U"Space  停止・再開　　 1 / 2 / 3  速度　　 右クリック・Esc  解除　　 F1  ガイド", { 800, 642 }, 17);
			button(c, ui::Restart, c.confirm > 0 ? U"もう一度押して確定" : U"はじめから", c.confirm > 0 ? Coral : Muted, Paper, 20, true);
			button(c, ui::Back, U"地図に戻る", Gold, Deep, 21, true);
		}

		void report(const Game& g, const Control& c) const
		{
			const bool won = g.result == Result::Complete;
			Rect{ Screen }.draw(Deep.withAlpha(0.61));
			RectF{ 425, 142, 750, 620 }.rounded(28).drawShadow({ 0, 14 }, 38, 0, Deep.withAlpha(0.32)).draw(Paper);
			const ColorF col = won ? Jade : Coral;
			title(won ? U"BON VOYAGE!" : U"LAST FLIGHT").drawAt(58, 800, 215, col);
			String message, tip;
			if (won)
			{
				message = U"全 12 島がつながりました。7 日間の運航成功！";
				tip = (g.stamps == Days) ? U"全日程の目標達成！" : U"次は 7 日連続でスタンプ獲得を目指そう";
			}
			else if (g.result == Result::Jammed)
			{
				message = Format(Islands[g.failed].name, U"空港の混雑で運航停止");
				tip = U"乗り継ぎの多い空港は早めに拡張しよう";
			}
			else if (g.result == Result::Disconnected)
			{
				message = Format(Islands[g.failed].name, U"空港とみなと空港がつながっていません");
				tip = U"黄色い波紋が出ている空港をつなごう";
			}
			else
			{
				message = U"スタンプが 4 個に届きませんでした";
				tip = U"新しく開いた島へ、早めに直行便を引いてみよう";
			}
			jp(message, { 800, 288 }, 23);
			for (int32 i = 0; i < Days; ++i)
			{
				const Vec2 at{ 548 + 84 * i, 372 };
				Circle{ at, 30 }.drawFrame(2.5, g.earned[i] ? Jade : Muted.withAlpha(0.34));
				Shape2D::Star(22, at, -10_deg).draw(g.earned[i] ? Gold : Muted.withAlpha(0.24));
				cap(Islands[InitialPorts - 1 + i].code, at.movedBy(0, 52), 18, Muted);
			}
			Line{ 480, 464, 1120, 464 }.draw(LineStyle::Dashed, 1.7, Muted.withAlpha(0.35));
			const StringView labels[]{ U"運航日数", U"輸送人数", U"乗り継ぎ", U"スタンプ" };
			const int32 values[]{ g.day, g.delivered, g.transfers, g.stamps };
			for (int32 i = 0; i < 4; ++i)
			{
				jp(labels[i], { 560 + 160 * i, 503 }, 17, Muted);
				cap(Format(values[i]), { 560 + 160 * i, 546 }, 37);
			}
			jp(tip, { 800, 598 }, 18, col);
			button(c, ui::Again, U"もう一度運航する　Enter", Gold, Ink, 21, true);
		}

		void draw(const Game& g, const Control& c, double t)
		{
			sea.draw(g, t);
			flights(g, c);
			preview(g, c, t);

			// 選択した空港の待ち行列を 1 回だけ走査し、行き先ごとの人数を表示する。
			int32 passengers[PortCount]{};
			if (c.port >= 0)
			{
				for (const auto& guest : g.ports[c.port].queue) ++passengers[guest.dest];
			}
			for (int32 i = 0; i < g.open; ++i) airport(g, c, i, passengers[i], t);
			header(g, c);
			desk(g, c);
			status(g, c);
			if (c.help) guide(c);
			if (g.result != Result::Flying) report(g, c);
		}
	};
}

void Main()
{
	Window::SetTitle(U"SORA AIR  |  島めぐり航空便");
	Window::SetStyle(WindowStyle::Sizable);
	Scene::Configure(SceneConfig::Fixed(sora::Screen));
	Window::ResizeToFit(1440, 810);
	System::SetTerminationTriggers(UserAction::CloseButtonClicked);

	const sora::Chart map;
	sora::View view;
	for (;;)
	{
		sora::Game game{ map, RandomUint64() };
		sora::Control control;
		FixedStepClock timer{ Hertz{ sora::TicksPerSecond }, 60 };
		while (System::Update())
		{
			const double dt = Scene::DeltaTime();
			control.input(game, dt);
			if (!control.restart) control.advance(game, timer, dt);
			view.draw(game, control, Scene::Time());
			if (control.restart) break;
		}
		if (!control.restart) return;
	}
}
