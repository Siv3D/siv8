import * as assert from "node:assert/strict";
import { on, once } from "node:events";
import { test } from "node:test";
import { setTimeout as delay } from "node:timers/promises";
import { WebSocket } from "ws";
import type { Command, Game, Seat } from "../index";

const host = "127.0.0.1:8787";
type Ticket = { code: string; roomId: string; seat: Seat; ticket: string };
type State = Omit<Game, "starter"> & {
  type: "state";
  connected: [boolean, boolean];
  error?: string;
};

// Run against an already running local Worker. Never follow a redirect off loopback.
test("two seats recover a missed acknowledgement, finish a game and play again", { timeout: 20_000 }, async (t) => {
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

  function connect(player: Ticket) {
    const ws = new WebSocket("ws://" + host + "/rooms/" + player.roomId + "/ws", {
      headers: { "X-Room-Ticket": player.ticket },
      followRedirects: false,
      handshakeTimeout: 5000,
    });
    t.after(() => ws.terminate());
    // Subscribe immediately so the first state cannot arrive between open and read.
    const messages = on(ws, "message", { close: ["close"], signal: t.signal });
    async function read(): Promise<State> {
      const item = await messages.next();
      assert.ok(!item.done, "Socket closed before receiving the next state");
      const [payload, binary] = item.value;
      assert.equal(binary, false);
      const state = JSON.parse(payload.toString()) as State;
      assert.equal(state.type, "state");
      return state;
    }
    return { ws, read };
  }

  // Separate bursts to stay under the five-messages-per-second limit.
  let sent = 0;
  async function send(ws: WebSocket, command: Command) {
    if (sent && sent % 4 === 0) await delay(1100);
    ws.send(JSON.stringify(command));
    ++sent;
  }

  const first = await ticket("/rooms", {}, "A");
  // The room code alone does not give a spectator a WebSocket connection.
  const noTicket = new WebSocket("ws://" + host + "/rooms/" + first.roomId + "/ws", {
    followRedirects: false,
    handshakeTimeout: 5000,
  });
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
  const b = connect(second);

  async function both() {
    const [left, right] = await Promise.all([a.read(), b.read()]);
    assert.deepEqual(left, right);
    assert.deepEqual(left.connected, [true, true]);
    assert.equal(left.error, undefined);
    return left;
  }

  const start = await both();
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
  assert.deepEqual((await b.read()).connected, [false, true]);
  a = connect(first);
  assert.deepEqual(await both(), accepted);
  await send(a.ws, move);
  assert.deepEqual(await a.read(), accepted);

  // Continue from revision 1. A completes the top-left two-by-two square.
  let game = accepted;
  for (const cell of [12, 1, 14, 4, 10, 5]) {
    const base = game.revision;
    const seat = base % 2 === 0 ? "A" : "B";
    await send(seat === "A" ? a.ws : b.ws, { type: "move", id: Math.floor(base / 2) + 1, base, cell });
    game = await both();
    assert.equal(game.revision, base + 1);
    assert.equal(game.board[cell], seat);
    assert.equal(game.lastMove, cell);
    assert.equal(game.winner, base === 6 ? "A" : null);
  }
  assert.equal(game.board, "AA..AA....B.B.B.");
  assert.deepEqual(game.ack, [4, 3]);

  await send(a.ws, { type: "rematch", id: 5, base: 7 });
  const waiting = await both();
  assert.deepEqual(waiting.rematch, [true, false]);
  assert.equal(waiting.revision, 7);
  await send(b.ws, { type: "rematch", id: 4, base: 7 });
  const next = await both();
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
    assert.deepEqual(await b.read(), { ...resumed, connected: [false, true] });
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
});
