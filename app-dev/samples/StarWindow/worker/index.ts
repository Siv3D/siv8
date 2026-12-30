// 星の窓  |  STAR WINDOW
// このファイルと wrangler.jsonc を同じフォルダに置き、Wrangler でローカル起動。
// wrangler dev --local --ip 127.0.0.1 --port 8787

// ── ゲームのルール

export type Seat = "A" | "B";

export interface Game {
  revision: number;
  board: string;
  starter: Seat;
  turn: Seat;
  winner: Seat | "draw" | null;
  lastMove: number | null;
  rematch: [boolean, boolean];
  ack: [number, number];
}

export type Command =
  | { type: "move"; id: number; base: number; cell: number }
  | { type: "rematch"; id: number; base: number };

export function newGame(): Game {
  return {
    revision: 0,
    board: "................",
    starter: "A",
    turn: "A",
    winner: null,
    lastMove: null,
    rematch: [false, false],
    ack: [0, 0],
  };
}

function validCommand(value: unknown): value is Command {
  if (!value || typeof value !== "object") return false;
  const { type, id, base, cell } = value as Record<string, unknown>;
  if (typeof id !== "number" || !Number.isSafeInteger(id) || id < 1) return false;
  if (typeof base !== "number" || !Number.isSafeInteger(base) || base < 0) return false;
  const count = Object.keys(value).length;
  if (type === "rematch") return count === 3;
  return type === "move" && count === 4 && typeof cell === "number"
    && Number.isInteger(cell) && cell >= 0 && cell < 16;
}

// 退出は手番や未確認の着手にかかわらず、送信した席だけが要求できる。
export function parseCommand(message: string): Command | { type: "leave" } | null {
  try {
    const value: unknown = JSON.parse(message);
    if (value && typeof value === "object" && "type" in value
      && value.type === "leave" && Object.keys(value).length === 1) return { type: "leave" };
    return validCommand(value) ? value : null;
  } catch {
    return null;
  }
}

// 縦横、両対角線、隣接する 2×2 の「窓」。
const lines = [
  [0, 1, 2, 3], [4, 5, 6, 7], [8, 9, 10, 11], [12, 13, 14, 15],
  [0, 4, 8, 12], [1, 5, 9, 13], [2, 6, 10, 14], [3, 7, 11, 15],
  [0, 5, 10, 15], [3, 6, 9, 12],
  [0, 1, 4, 5], [1, 2, 5, 6], [2, 3, 6, 7],
  [4, 5, 8, 9], [5, 6, 9, 10], [6, 7, 10, 11],
  [8, 9, 12, 13], [9, 10, 13, 14], [10, 11, 14, 15],
];

function other(seat: Seat): Seat {
  return seat === "A" ? "B" : "A";
}

// 受理済みの再送では同じオブジェクトを返す。失敗時にも元の盤面と ack は変えない。
export function play(game: Game, seat: Seat, command: Command): Game | string {
  if (!validCommand(command)) return "invalid";
  const index = seat === "A" ? 0 : 1;
  if (command.id <= game.ack[index]) return game;
  if (command.id !== game.ack[index] + 1) return "sequence";
  if (command.base !== game.revision) return "stale";

  const ack: Game["ack"] = [...game.ack];
  ack[index] = command.id;
  const revision = game.revision + 1;
  if (command.type === "rematch") {
    if (!game.winner) return "playing";
    if (game.rematch[index]) return "requested";
    if (game.rematch[1 - index]) {
      const starter = other(game.starter);
      return { ...newGame(), starter, turn: starter, revision, ack };
    }
    // 片方の希望だけでは盤面を進めず、同時に届いた相手の希望も受理する。
    const rematch: Game["rematch"] = [...game.rematch];
    rematch[index] = true;
    return { ...game, rematch, ack };
  }

  if (game.winner) return "finished";
  if (seat !== game.turn) return "turn";
  const { cell } = command;
  if (game.board[cell] !== ".") return "occupied";
  const board = game.board.slice(0, cell) + seat + game.board.slice(cell + 1);
  const won = lines.some(line => line.every(i => board[i] === seat));
  const winner = won ? seat : board.includes(".") ? null : "draw";
  return { ...game, board, turn: other(seat), winner, lastMove: cell, revision, ack };
}

// ── 部屋ごとの状態と WebSocket

const minute = 60_000;
const noStore = { "Cache-Control": "no-store" };

function error(message: string, status: number): Response {
  return Response.json({ error: message }, { status, headers: noStore });
}

interface RoomData {
  tickets: { A: string; B?: string };
  game: Game;
  expires: number;
  deadline: number;
  reconnectBy?: number;
}

type Limit = "invite" | "room" | "rematch" | "reconnect";

// 復帰を待つ間も元の期限を保持する。先に到来する期限を通知とアラームの両方に使う。
function timeout(room: RoomData): { limit: Limit; at: number } {
  if (room.reconnectBy !== undefined && room.reconnectBy < room.expires) {
    return { limit: "reconnect", at: room.reconnectBy };
  }
  const limit = !room.tickets.B ? "invite" : room.expires < room.deadline ? "rematch" : "room";
  return { limit, at: room.expires };
}

interface Connection {
  seat: Seat;
  recent: number[];
  strikes: number;
}

export class Room implements DurableObject {
  constructor(private readonly ctx: DurableObjectState) {}

  // SQLite の同期 KV で読み取りから書き込みまでを一続きに行う。
  #load(): RoomData | undefined {
    return this.ctx.storage.kv.get<RoomData>("room");
  }

  #save(room: RoomData): Promise<void> {
    this.ctx.storage.kv.put("room", room);
    return this.ctx.storage.setAlarm(timeout(room).at);
  }

  // 切断しても席は空けず、参加券を再発行しない。
  async #reserve(code: string, seat: Seat): Promise<Response> {
    let room = this.#load();
    const now = Date.now();
    const ticket = crypto.randomUUID().replaceAll("-", "");
    if (seat === "A") {
      if (room) return error("full", 409);
      room = {
        tickets: { A: ticket },
        game: newGame(),
        expires: now + 10 * minute,
        deadline: now + 60 * minute,
      };
    } else {
      if (!room) return error("not_found", 404);
      if (now >= timeout(room).at) return error("expired", 410);
      if (room.tickets.B) return error("full", 409);
      room.tickets.B = ticket;
      room.expires = room.deadline;
      // 参加券の発行後、どちらかが接続できないときも長時間待たせない。
      room.reconnectBy = now + minute;
    }
    await this.#save(room);
    if (seat === "B") this.#notify(room);
    return Response.json({ roomId: code, code, seat, ticket }, { headers: noStore });
  }

  async fetch(request: Request): Promise<Response> {
    if (request.method === "POST") {
      const [, seat, code] = new URL(request.url).pathname.split("/");
      if (seat !== "A" && seat !== "B") return error("invalid", 400);
      return this.#reserve(code, seat);
    }
    if (request.method !== "GET") return error("method", 405);

    const room = this.#load();
    if (!room) return error("not_found", 404);
    if (Date.now() >= timeout(room).at) return error("expired", 410);
    const ticket = request.headers.get("X-Room-Ticket");
    const seat = ticket === room.tickets.A ? "A" : ticket === room.tickets.B ? "B" : null;
    if (!ticket || !seat) return error("unauthorized", 401);

    this.#socket(seat)?.close(4001, "replaced");
    const { 0: client, 1: server } = new WebSocketPair();
    this.ctx.acceptWebSocket(server, [seat]);
    server.serializeAttachment({ seat, recent: [], strikes: 0 } satisfies Connection);
    if (room.reconnectBy !== undefined && this.#socket(other(seat))) {
      delete room.reconnectBy;
      await this.#save(room);
    }
    this.#notify(room);
    return new Response(null, { status: 101, webSocket: client });
  }

  // 休止からの復帰後もタグから接続を引ける。置換した古い接続は CLOSING の間も残る。
  #socket(seat: Seat): WebSocket | undefined {
    return this.ctx.getWebSockets(seat).find(ws => ws.readyState === WebSocket.OPEN);
  }

  #notify(room: RoomData, options: { target?: WebSocket; error?: string; end?: Limit | "left" } = {}): void {
    const { target, error, end } = options;
    const a = this.#socket("A");
    const b = this.#socket("B");
    const { starter, ...state } = room.game;
    const { limit, at } = timeout(room);
    const connected = end ? [false, false] : [!!a, !!b];
    const remainingMs = end ? 0 : Math.max(0, at - Date.now());
    const message = JSON.stringify({ type: "state", ...state, connected, limit, remainingMs, end, error });
    if (target) {
      target.send(message);
    } else {
      a?.send(message);
      b?.send(message);
    }
  }

  // 最後の盤面と終了理由を送ってから閉じる。切断イベントで復帰待ちに戻さない。
  async #end(room: RoomData, reason: Limit | "left"): Promise<void> {
    this.#notify(room, { end: reason });
    const code = reason === "left" ? 4004 : reason === "reconnect" ? 4005 : 4002;
    for (const ws of this.ctx.getWebSockets()) {
      if (ws.readyState === WebSocket.OPEN) ws.close(code, code === 4002 ? "expired" : reason);
    }
    // この互換日付の SQLite 版では、アラームも同時に取り消される。
    await this.ctx.storage.deleteAll();
  }

  async webSocketMessage(ws: WebSocket, message: string | ArrayBuffer): Promise<void> {
    if (ws.readyState !== WebSocket.OPEN) return;
    const now = Date.now();
    const room = this.#load();
    if (!room) {
      ws.close(4002, "expired");
      return;
    }
    const { at, limit } = timeout(room);
    if (now >= at) return this.#end(room, limit);

    const session: Connection = ws.deserializeAttachment();
    session.recent = session.recent.filter(time => now - time < 1000);
    if (session.recent.length >= 5) {
      ws.close(4003, "rate_limit");
      return;
    }
    session.recent.push(now);
    const oversized = typeof message === "string"
      ? message.length > 4096 || new TextEncoder().encode(message).length > 4096
      : message.byteLength > 4096;
    if (oversized) {
      ws.close(1009, "too_large");
      return;
    }

    const command = typeof message === "string" ? parseCommand(message) : null;
    if (command?.type === "leave") return this.#end(room, "left");
    const game = room.game;
    const next = command ? play(game, session.seat, command) : "invalid";
    if (next !== game && command && !this.#socket(other(session.seat))) {
      ws.serializeAttachment(session);
      this.#notify(room, { target: ws, error: "waiting" });
      return;
    }
    if (typeof next === "string") {
      this.#notify(room, { target: ws, error: next });
      if (++session.strikes >= 3) {
        ws.close(4003, "invalid");
        return;
      }
      ws.serializeAttachment(session);
      return;
    }
    session.strikes = 0;
    ws.serializeAttachment(session);
    if (next === game) {
      this.#notify(room, { target: ws });
      return;
    }

    // 終局後の片方だけの再戦希望では期限を延長しない。
    room.game = next;
    if (game.winner !== next.winner) {
      room.expires = next.winner ? Math.min(now + 5 * minute, room.deadline) : room.deadline;
      await this.#save(room);
    } else {
      this.ctx.storage.kv.put("room", room);
    }
    this.#notify(room);
  }

  webSocketClose(ws: WebSocket, code: number): Promise<void> {
    if (code !== 1006 && ws.readyState !== WebSocket.CLOSED) ws.close();
    return this.#disconnected(ws);
  }

  webSocketError(ws: WebSocket): Promise<void> {
    return this.#disconnected(ws);
  }

  async #disconnected(ws: WebSocket): Promise<void> {
    const session: Connection = ws.deserializeAttachment();
    if (this.#socket(session.seat)) return; // 置換前の接続からの通知
    const room = this.#load();
    if (!room?.tickets.B || room.reconnectBy !== undefined) return;
    const now = Date.now();
    if (now >= room.expires) return this.#end(room, timeout(room).limit);
    room.reconnectBy = now + minute;
    await this.#save(room);
    this.#notify(room);
  }

  async alarm(): Promise<void> {
    const room = this.#load();
    if (!room) return;
    const { limit, at } = timeout(room);
    // 入室や再戦直前に発火した古いアラームでは削除しない。
    if (Date.now() < at) {
      await this.ctx.storage.setAlarm(at);
      return;
    }
    await this.#end(room, limit);
  }
}

// ── 入室と WebSocket 接続の受付

interface Env {
  ROOMS: DurableObjectNamespace;
  CREATE_LIMIT: RateLimit;
  JOIN_LIMIT: RateLimit;
  CONNECT_LIMIT: RateLimit;
}

// 入力しづらい 0, 1, I, O を省いた 32 文字。部屋の検索用で、本人確認には使わない。
const alphabet = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
function roomCode(): string {
  const bytes = crypto.getRandomValues(new Uint8Array(8));
  return Array.from(bytes, byte => alphabet[byte % alphabet.length]).join("");
}

// Content-Length の無いリクエストも、上限を超えた時点で読み取りを打ち切る。
async function readBody(request: Request): Promise<Record<string, unknown> | null> {
  if (!request.body) return null;
  const reader = request.body.getReader();
  const bytes = new Uint8Array(4096);
  let size = 0;
  try {
    for (;;) {
      const { done, value } = await reader.read();
      if (done) break;
      if (size + value.length > bytes.length) {
        await reader.cancel();
        return null;
      }
      bytes.set(value, size);
      size += value.length;
    }
    const decoder = new TextDecoder("utf-8", { fatal: true, ignoreBOM: false });
    const text = decoder.decode(bytes.subarray(0, size));
    const body = JSON.parse(text);
    return body && typeof body === "object" && !Array.isArray(body) ? body : null;
  } catch {
    return null;
  }
}

// 検証済みのコードと、Worker が決めた席だけを部屋に渡す。外部への通信は発生しない。
function reserve(env: Env, code: string, seat: Seat): Promise<Response> {
  return env.ROOMS.getByName(code).fetch(`https://room/${seat}/${code}`, { method: "POST" });
}

async function route(request: Request, env: Env): Promise<Response> {
  const { pathname } = new URL(request.url);
  const key = request.headers.get("CF-Connecting-IP") ?? "local";
  const match = /^\/rooms\/([A-HJ-NP-Z2-9]{8})\/ws$/.exec(pathname);
  if (match) {
    if (request.method !== "GET") return error("method", 405);
    if (request.headers.get("Upgrade")?.toLowerCase() !== "websocket") {
      return error("invalid", 400);
    }
    if (!(await env.CONNECT_LIMIT.limit({ key })).success) return error("rate_limit", 429);
    const ticket = request.headers.get("X-Room-Ticket");
    if (!ticket || !/^[a-f0-9]{32}$/.test(ticket)) return error("unauthorized", 401);
    return env.ROOMS.getByName(match[1]).fetch(request);
  }

  if (pathname !== "/rooms" && pathname !== "/join") return error("not_found", 404);
  if (request.method !== "POST") return error("method", 405);
  const create = pathname === "/rooms";
  const limit = create ? env.CREATE_LIMIT : env.JOIN_LIMIT;
  if (!(await limit.limit({ key })).success) return error("rate_limit", 429);

  const body = await readBody(request);
  if (!body || Object.keys(body).length !== (create ? 0 : 1)) return error("invalid", 400);
  if (create) {
    // 発行済みのコードに衝突しても、その部屋の状態は変えない。
    for (let i = 0; i < 3; ++i) {
      const code = roomCode();
      const response = await reserve(env, code, "A");
      if (response.status !== 409) return response;
    }
    return error("unavailable", 503);
  }

  const code = body.code;
  if (typeof code !== "string" || !/^[A-HJ-NP-Z2-9]{8}$/.test(code)) return error("invalid", 400);
  return reserve(env, code, "B");
}

export default {
  async fetch(request, env) {
    try {
      return await route(request, env);
    } catch {
      return error("unavailable", 503);
    }
  },
} satisfies ExportedHandler<Env>;
