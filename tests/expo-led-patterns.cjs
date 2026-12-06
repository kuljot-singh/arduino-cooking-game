// Run with: node tests/expo-led-patterns.cjs
// Expected hashes are from the classic Uno sketch at 6047fd1. For each sample,
// drawBoard() wrote 100 pixels to a recording NeoPixel strip in address order.
// The hash covers those raw RGB bytes, before either browser view shades them.
const assert = require("node:assert/strict");
const { createHash } = require("node:crypto");
const { readFileSync } = require("node:fs");
const { join } = require("node:path");
const { runInNewContext } = require("node:vm");

const source = readFileSync(join(__dirname, "../docs/game.js"), "utf8");
const game = runInNewContext(source + `
  ;({ S, freshState, pixelColors, prepOf, ST_COOK, P_PREP,
      DEMO, READY_SCREEN, COUNTDOWN, PLAYING, OVER, NUM_ITEMS })
`);
const spark = { sparkAt: 0, sparkRow: 6, sparkCol: 10 };
const invalidAction = { localFlashPixel: 44, localFlashStart: 0 };
const correct = { flashUntil: 700, flashColor: [0, 255, 0] };

const cases = [
  ["idle palette cycle", 12010, { state: game.DEMO }, "6124c4b085bbf3a39d0798c384afc07eec44c068779d31ce9226f55408d71576"],
  ["ready", 2, { state: game.READY_SCREEN }, "87d54c3fb712b15f89a0dd2fcbb47ea083b20ed30681d764aa100217db1904b8"],
  ["3, 2, 1, COOK!", 4919, { state: game.COUNTDOWN }, "54ea0151c02b04c2ce7a750d3d89e13f818816744ef0b82ed98173430ad95183"],
  ["repeating COOKED scroll", 10410, { state: game.OVER }, "360ee7b07e1254f5539375d9c2f0cbef53b06f7e45c7794eaefafa4e5d411c29"],
  ["correct order", 905, correct, "7677aafcd6333186681ddb2cfe2e5eed1f5cb11bbaa7e2dc19aa708ca5e19407"],
  ["incorrect order", 905, { flashUntil: 700, flashColor: [255, 0, 0] }, "b1ad351a41e67a6e1ab6323de3cbc03656b9bb1dac6735c8a9dc64f3e52a2649"],
  ["chop sparks", 400, spark, "513c51bbe974c28e57a37f7f8dfd18859855cf49a023aee42d1b26c0689f9727"],
  ["hot stove", 2, {}, "6c3c4de3f0575b5e545587e3cddc136a09e2a945662516a23a8007e18f3437e7",
    () => Object.assign(game.prepOf(game.ST_COOK), { phase: game.P_PREP, row: 2, col: 10 })],
  ["Last Call perimeter", 15000, { gameEndTime: 15001 }, "8abea8fa6555aac897da18f18ed926740a39e54fd413cebba64f4d313a21d12e"],
  ["clutch ripple", 850, { clutchAt: 0, clutchRow: 4, clutchCol: 6 }, "c304fdde8634ab21aac6b5165c8a40740121eb042d530a83bd68bc296d07f0f6"],
  ["overlapping effects", 1100, { ...correct, ...spark, ...invalidAction }, "8e742c1e532faeb618d964b126688b1b1b26891667660964872f18b08e611a1f"],
  ["all carried foods and preparation states", 14, {}, "0f804a029ec3a073f2d3d0b4a4d95932cf36fd11a7656807ff659133c5dd54c0",
    t => Object.assign(game.S, { held: 1 + Math.floor(t / 3) % game.NUM_ITEMS, heldState: t % 3 })],
  ["invalid action at the chef's pixel", 550, invalidAction, "bb0bb684198449604a7c1471c4bd3ff2ac41340309251cdfe9f44886cfba003b"],
];

let total = 0;
for (const [name, end, initial, expected, update] of cases) {
  Object.assign(game.S, game.freshState(), { state: game.PLAYING, gameEndTime: 180000 }, initial);
  const hash = createHash("sha256");
  for (let ms = 0; ms <= end; ms++) {
    // Sample either side of the firmware's 5 ms boundaries, and the last frame.
    if (end >= 20 && (ms % 5 === 2 || ms % 5 === 3) && ms !== end) continue;
    game.S.now = ms;
    if (update) update(ms);
    hash.update(Buffer.from(game.pixelColors().flat()));
    total++;
  }
  assert.equal(hash.digest("hex"), expected, name);
}
console.log(`${total} frames of 100 RGB pixels match the expo sketch across ${cases.length} LED patterns and interactions.`);
