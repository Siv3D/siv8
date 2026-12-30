import * as assert from "node:assert/strict";
import { on, once } from "node:events";
import { test, type TestContext } from "node:test";
import { setTimeout as delay } from "node:timers/promises";
import { WebSocket } from "ws";
import type { Command, Game, Seat } from "../index";

const host = "127.0.0.1:8787";
// Local Wrangler can keep TCP open after a WebSocket close frame. Bound the
// wait for TCP shutdown below the test timeout and still verify the close code.
const socketOptions = { followRedirects: false, handshakeTimeout: 5000, closeTimeout: 1000 };
const maxTime = { invite: 600_000, room: 3_600_000, rematch: 300_000, reconnect: 60_000 };
type Ticket = { code: string; roomId: string; seat: Seat; ticket: string };
type State = Omit<Game, "starter"> & {
  type: "state";
  connected: [boolean, boolean];
  limit: keyof typeof maxTime;
  end?: "left" | keyof typeof maxTime;
  error?: string;
};

// Run against an already running local Worker. Never follow a redirect off loopback.
function setup(t: TestContext) {
  async function post(path: string, body: object, paddedBytes = 0) {
    return fetch("http://" + host + path, {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify(body).padEnd(paddedBytes),
      redirect: "error",
      signal: t.signal,
    });
  }

  async function ticket(path: string, body: object, seat: Seat, paddedBytes = 0) {
    const response = await post(path, body, paddedBytes);
    assert.ok(response.ok, path + " returned HTTP " + response.status);
    assert.equal(response.headers.get("Cache-Control"), "no-store");
    const result = await response.json() as Ticket;
    assert.equal(result.seat, seat);
    assert.match(result.code, /^[A-HJ-NP-Z2-9]{8}$/);
    assert.equal(result.roomId, result.code);
    assert.ok(/^[a-f0-9]{32}$/.test(result.ticket));
    return result;
  }

  function open(player: Ticket) {
    const ws = new WebSocket("ws://" + host + "/rooms/" + player.roomId + "/ws", {
      ...socketOptions,
      headers: { "X-Room-Ticket": player.ticket },
    });
    t.after(() => ws.terminate());
    return ws;
  }

  function connect(player: Ticket) {
    const ws = open(player);
    // Subscribe immediately so the first state cannot arrive between open and read.
    const messages = on(ws, "message", { close: ["close"], signal: t.signal });
    async function read(): Promise<State> {
      const item = await messages.next();
      assert.ok(!item.done, "Socket closed before receiving the next state");
      const [payload, binary] = item.value;
      assert.equal(binary, false);
      // The countdown changes even if the game state is identical.
      const { remainingMs, ...state } = JSON.parse(payload.toString()) as State & { remainingMs: number };
      assert.equal(state.type, "state");
      assert.ok(Number.isInteger(remainingMs) && remainingMs <= maxTime[state.limit]);
      if (state.end) assert.equal(remainingMs, 0);
      else assert.ok(remainingMs > 0);
      return state;
    }
    return { ws, read };
  }

  type Player = ReturnType<typeof connect>;
  async function leave(ticket: Ticket, before: State, player: Player, peer?: Player) {
    async function ended({ ws, read }: Player) {
      const closed = once(ws, "close", { signal: t.signal });
      assert.deepEqual(await read(), { ...before, connected: [false, false], end: "left" });
      assert.equal((await closed)[0], 4004);
    }
    const checks = [ended(player), peer && ended(peer)];
    player.ws.send(JSON.stringify({ type: "leave" }));
    await Promise.all(checks);
    assert.equal((await post("/join", { code: ticket.code })).status, 404);
    await assert.rejects(once(open(ticket), "open", { signal: t.signal }), /Unexpected server response: 404/);
  }

  return { post, ticket, connect, leave };
}

test("canceling an invitation closes the room before anyone else joins", { timeout: 10_000 }, async t => {
  const { ticket, connect, leave } = setup(t);
  const host = await ticket("/rooms", {}, "A");
  const a = connect(host);
  const invitation = await a.read();
  assert.equal(invitation.limit, "invite");
  await leave(host, invitation, a);
});

test("leaving out of turn ends an unfinished game without awarding a win", { timeout: 10_000 }, async t => {
  const { ticket, connect, leave } = setup(t);
  const host = await ticket("/rooms", {}, "A");
  const guest = await ticket("/join", { code: host.code }, "B");
  const a = connect(host);
  assert.equal((await a.read()).limit, "reconnect");
  const b = connect(guest);
  assert.deepEqual(await a.read(), await b.read());
  a.ws.send(JSON.stringify({ type: "move", id: 1, base: 0, cell: 0 }));
  const playing = await a.read();
  assert.deepEqual(playing, await b.read());
  assert.equal(playing.turn, "B");
  assert.equal(playing.winner, null);
  await leave(host, playing, a, b);
});

test("two seats recover a missed acknowledgement, finish a game and play again", { timeout: 20_000 }, async (t) => {
  const { post, ticket, connect, leave } = setup(t);
  // Separate bursts to stay under the five-messages-per-second limit.
  let sent = 0;
  async function send(ws: WebSocket, command: Command) {
    if (sent && sent % 4 === 0) await delay(1100);
    ws.send(JSON.stringify(command));
    ++sent;
  }

  const first = await ticket("/rooms", {}, "A");
  // The room code alone does not give a spectator a WebSocket connection.
  const noTicket = new WebSocket("ws://" + host + "/rooms/" + first.roomId + "/ws", socketOptions);
  t.after(() => noTicket.terminate());
  await assert.rejects(once(noTicket, "open", { signal: t.signal }), /Unexpected server response: 401/);
  let a = connect(first);
  const alone = await a.read();
  assert.deepEqual(alone.connected, [true, false]);
  assert.equal(alone.revision, 0);
  const move = { type: "move", id: 1, base: 0, cell: 0 } as const;
  await send(a.ws, move);
  assert.deepEqual(await a.read(), { ...alone, error: "waiting" });
  // A rejected request must leave the second seat available.
  const invite = { code: first.code };
  assert.equal((await post("/join", { ...invite, seat: "A" })).status, 400);
  assert.equal((await post("/join", invite, 4097)).status, 400);
  const second = await ticket("/join", invite, "B", 4096);
  assert.equal(second.code, first.code);
  assert.ok(first.ticket !== second.ticket);
  assert.deepEqual(await a.read(), { ...alone, limit: "reconnect" });
  const b = connect(second);

  async function both() {
    const [left, right] = await Promise.all([a.read(), b.read()]);
    assert.deepEqual(left, right);
    assert.deepEqual(left.connected, [true, true]);
    assert.equal(left.error, undefined);
    return left;
  }

  const start = await both();
  assert.equal(start.limit, "room");
  assert.equal(start.turn, "A");
  assert.equal(start.board, "................");
  const third = await post("/join", { code: first.code });
  assert.equal(third.status, 409);
  assert.deepEqual(await third.json(), { error: "full" });

  await send(a.ws, move);
  // B saw the move. Leave A's response unread and reconnect with A's original ticket.
  const accepted = await b.read();
  assert.equal(accepted.revision, 1);
  assert.deepEqual(accepted.ack, [1, 0]);
  a.ws.close();
  assert.deepEqual(await b.read(), { ...accepted, connected: [false, true], limit: "reconnect" });
  a = connect(first);
  assert.deepEqual(await both(), accepted);
  await send(a.ws, move);
  assert.deepEqual(await a.read(), accepted);

  async function finish(game: State, cells: number[], winner: Seat) {
    for (const [index, cell] of cells.entries()) {
      const { revision: base, turn: seat } = game;
      const id = game.ack[seat === "A" ? 0 : 1] + 1;
      await send(seat === "A" ? a.ws : b.ws, { type: "move", id, base, cell });
      game = await both();
      assert.equal(game.revision, base + 1);
      assert.equal(game.board[cell], seat);
      assert.equal(game.lastMove, cell);
      assert.equal(game.winner, index === cells.length - 1 ? winner : null);
      assert.equal(game.limit, game.winner ? "rematch" : "room");
    }
    return game;
  }
  // Continue from revision 1. A completes the top-left two-by-two square.
  const game = await finish(accepted, [12, 1, 14, 4, 10, 5], "A");
  assert.equal(game.board, "AA..AA....B.B.B.");
  assert.deepEqual(game.ack, [4, 3]);

  await send(a.ws, { type: "rematch", id: 5, base: 7 });
  const waiting = await both();
  assert.deepEqual(waiting.rematch, [true, false]);
  assert.equal(waiting.revision, 7);
  await send(b.ws, { type: "rematch", id: 4, base: 7 });
  const next = await both();
  assert.equal(next.limit, "room");
  assert.equal(next.revision, 8);
  assert.deepEqual(next.ack, [5, 4]);
  assert.equal(next.turn, "B");
  assert.equal(next.winner, null);
  assert.equal(next.board, start.board);

  await send(b.ws, { type: "move", id: 5, base: 8, cell: 15 });
  const resumed = await both();
  assert.equal(resumed.board, "...............B");
  assert.deepEqual(resumed.ack, [5, 5]);
  assert.equal(resumed.turn, "A");

  // Each limit closes A alone. Rejoin with the same ticket and check that neither
  // the board nor the accepted command ids changed while A was disconnected.
  async function checkLimit(inputs: string[], replies: State[], code: number, reason: string) {
    const closed = once(a.ws, "close", { signal: t.signal });
    const checkReplies = async () => {
      for (const expected of replies) assert.deepEqual(await a.read(), expected);
    };
    for (const input of inputs) a.ws.send(input);
    const [[actualCode, actualReason]] = await Promise.all([closed, checkReplies()]);
    assert.equal(actualCode, code);
    assert.equal(actualReason.toString(), reason);
    assert.deepEqual(await b.read(), { ...resumed, connected: [false, true], limit: "reconnect" });
    a = connect(first);
    assert.deepEqual(await both(), resumed);
  }

  // A previously accepted move returns the current state without advancing play.
  const retry = JSON.stringify(move);
  const atLimit = retry.padEnd(4096, " ");
  await checkLimit([atLimit, atLimit + " "], [resumed], 1009, "too_large");

  const invalid = { ...resumed, error: "invalid" };
  await checkLimit(["{", "[]", "{}"], [invalid, invalid, invalid], 4003, "invalid");

  // Send all six together so the one-second window doesn't include test round trips.
  await checkLimit(Array(6).fill(retry), Array(5).fill(resumed), 4003, "rate_limit");

  // A late close on the old socket must not end the room or start a grace period.
  const replaced = once(a.ws, "close", { signal: t.signal });
  a = connect(first);
  assert.equal((await replaced)[0], 4001);
  assert.deepEqual(await both(), resumed);

  // B wins round two and asks to play again. A leaves instead.
  const won = await finish(resumed, [0, 10, 2, 14, 7, 11], "B");
  await send(b.ws, { type: "rematch", id: won.ack[1] + 1, base: won.revision });
  const requested = await both();
  assert.equal(requested.winner, "B");
  assert.deepEqual(requested.rematch, [false, true]);
  await leave(first, requested, a, b);
});
