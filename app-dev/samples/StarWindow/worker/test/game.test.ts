import * as assert from "node:assert/strict";
import { test } from "node:test";
import { newGame, parseCommand, play, Room, type Command, type Game, type Seat } from "../index";

function accept(game: Game, seat: Seat, command: Command): Game {
  const before = structuredClone(game);
  const next = play(game, seat, command);
  assert.deepEqual(game, before);
  if (typeof next === "string") {
    assert.fail("Unexpected rejection: " + next);
  }
  return next;
}

function replay(cells: number[]): Game {
  let game = newGame();
  for (const [base, cell] of cells.entries()) {
    assert.equal(game.winner, null);
    const seat = base % 2 === 0 ? "A" : "B";
    assert.equal(game.turn, seat);
    game = accept(game, seat, { type: "move", id: Math.floor(base / 2) + 1, base, cell });
    assert.equal(game.revision, base + 1);
    assert.equal(game.board[cell], seat);
    assert.equal(game.lastMove, cell);
  }
  return game;
}

test("moves and votes require integer ids and revisions, leave accepts no parameters", () => {
  const move = { type: "move", id: 1, base: 0, cell: 15 };
  const rematch = { type: "rematch", id: 2, base: 16 };
  assert.deepEqual(parseCommand(JSON.stringify(move)), move);
  assert.deepEqual(parseCommand(JSON.stringify(rematch)), rematch);
  assert.deepEqual(parseCommand('{"type":"leave"}'), { type: "leave" });
  assert.equal(parseCommand("{"), null);
  for (const invalid of [
    null, [], {}, { ...move, type: "reset" }, { ...move, id: 0 }, { ...move, id: 1.5 },
    { ...move, base: -1 }, { ...move, base: "0" }, { ...move, cell: -1 },
    { ...move, id: Number.MAX_SAFE_INTEGER + 1 }, { ...move, seat: "B" }, { ...rematch, cell: 0 },
    { ...move, cell: 16 }, { ...move, cell: 0.5 }, { ...move, cell: null },
    { type: "leave", seat: "A" }, { type: "leave", id: 1, base: 0 },
  ]) {
    assert.equal(parseCommand(JSON.stringify(invalid)), null);
  }
});

test("all ten lines and nine adjacent squares win, separated corners do not", () => {
  const axis = [0, 1, 2, 3];
  const wins = [axis.map(i => i * 5), axis.map(i => 3 + i * 3)];
  for (const i of axis) {
    wins.push(axis.map(j => i * 4 + j), axis.map(j => j * 4 + i));
  }
  for (const topLeft of [0, 1, 2, 4, 5, 6, 8, 9, 10]) {
    wins.push([0, 1, 4, 5].map(offset => topLeft + offset));
  }
  for (const cells of wins) {
    const other = [0, 1, 2, 3, 4, 5, 6].filter((cell) => !cells.includes(cell));
    const game = replay([cells[0], other[0], cells[1], other[1], cells[2], other[2], cells[3]]);
    assert.equal(game.winner, "A", cells.join(","));
  }
  assert.equal(replay([0, 1, 3, 2, 12, 4, 15]).winner, null);
  assert.equal(replay([12, 0, 10, 1, 14, 4, 7, 5]).winner, "B");
});

test("a win on the last cell takes precedence over a draw", () => {
  const game = replay([0, 3, 1, 5, 2, 9, 4, 10, 6, 11, 7, 12, 8, 13, 14, 15]);
  assert.equal(game.winner, "draw");
  assert.deepEqual(game.ack, [8, 8]);
  assert.equal(replay([0, 3, 1, 5, 2, 9, 4, 14, 6, 11, 7, 12, 8, 13, 10, 15]).winner, "B");
});

test("a rejected command consumes no id and a retry cannot play twice", () => {
  const move = { type: "move", id: 1, base: 0, cell: 0 } as const;
  const start = newGame();
  assert.equal(play(start, "B", move), "turn");
  assert.equal(play(start, "A", { ...move, id: 2 }), "sequence");
  assert.equal(play(start, "A", { type: "rematch", id: 1, base: 0 }), "playing");
  const game = accept(start, "A", move);
  assert.deepEqual(game.ack, [1, 0]);
  assert.equal(play(game, "A", move), game);
  assert.equal(play(game, "B", { ...move, cell: 1 }), "stale");
  assert.equal(play(game, "B", { ...move, base: 1 }), "occupied");
  const next = accept(game, "B", { ...move, base: 1, cell: 1 });
  assert.deepEqual(next.ack, [1, 1]);
  assert.equal(play(next, "A", move), next);
});

test("both seats must request a rematch, ids continue and the starter alternates", () => {
  const game = replay([0, 12, 1, 14, 4, 10, 5]);
  assert.equal(play(game, "B", { type: "move", id: 4, base: 7, cell: 7 }), "finished");
  const vote = { type: "rematch", id: 5, base: 7 } as const;
  const waiting = accept(game, "A", vote);
  assert.deepEqual(waiting.rematch, [true, false]);
  assert.equal(waiting.revision, 7);
  assert.equal(waiting.board, game.board);
  assert.equal(play(waiting, "A", vote), waiting);
  assert.equal(play(waiting, "A", { type: "rematch", id: 6, base: 7 }), "requested");
  const next = accept(waiting, "B", { type: "rematch", id: 4, base: 7 });
  assert.deepEqual(next, { ...newGame(), starter: "B", turn: "B", revision: 8, ack: [5, 4] });
  assert.equal(play(next, "A", vote), next);
});

test("a lost connection cannot extend a room or rematch deadline", async t => {
  const won = replay([0, 12, 1, 14, 4, 10, 5]);
  let now = 0;
  t.mock.method(Date, "now", () => now);
  // Start with an existing room and a single connected peer. Advance to each
  // actual alarm instead of sleeping or shortening the live Worker's deadlines.
  for (const [game, expires, deadline, wait, reason] of [
    [newGame(), 120_000, 120_000, 60_000, "reconnect"],
    [newGame(), 15_000, 15_000, 15_000, "room"],
    [won, 15_000, 120_000, 15_000, "rematch"],
  ] as const) {
    now = 0;
    let stored: unknown = { tickets: { A: "a", B: "b" }, game, expires, deadline };
    let alarmAt = 0;
    const messages: { end?: string; limit: string; remainingMs: number; board: string; winner: Game["winner"] }[] = [];
    const peer = {
      readyState: WebSocket.OPEN,
      send(text: string) { messages.push(JSON.parse(text)); },
      close: t.mock.fn(),
    };
    const room = new Room({
      storage: {
        kv: {
          get: () => structuredClone(stored),
          put: (_: string, value: unknown) => { stored = structuredClone(value); },
        },
        setAlarm: async (at: number) => { alarmAt = at; },
        deleteAll: async () => { stored = undefined; },
      },
      getWebSockets: (seat?: Seat) => seat === "B" ? [] : [peer],
    } as unknown as DurableObjectState);
    const lost = { deserializeAttachment: () => ({ seat: "B" }) } as unknown as WebSocket;
    await room.webSocketClose(lost, 1006);
    assert.equal(alarmAt, wait);
    assert.equal(messages[0].limit, reason);
    assert.equal(messages[0].remainingMs, wait);
    assert.equal(messages[0].end, undefined);

    now = wait - 1;
    await room.webSocketError(lost);
    await room.alarm(); // A stale alarm must not close the room or restart the countdown.
    assert.equal(alarmAt, wait);
    assert.equal(peer.close.mock.callCount(), 0);
    now = wait;
    await room.alarm();
    assert.equal(messages[1].end, reason);
    assert.equal(messages[1].remainingMs, 0);
    assert.equal(messages[1].board, game.board);
    assert.equal(messages[1].winner, game.winner);
    assert.equal(peer.close.mock.calls[0].arguments[0], reason === "reconnect" ? 4005 : 4002);
    assert.equal(stored, undefined);
  }
});
