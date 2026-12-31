const test = require('node:test'), assert = require('node:assert');
const fs = require('fs'), os = require('os'), path = require('path');
const { execFileSync } = require('child_process');
const { Board } = require('../simulator/sim.js');
const { build } = require('../build.js');
const root = path.join(__dirname, '..');
const sketch = fs.readFileSync(path.join(root, 'home_security.ino'), 'utf8');

const QUIET = { motion: false, distance: 300, temp: 25, gas: 60 };

// Run whole loops with the given inputs; collect every screen shown during a wait.
function play(inputs, loops = 1, board = new Board(sketch)) {
  Object.assign(board.inputs, inputs);
  const screens = [], buzzer = [], end = board.loops + loops;
  while (board.loops < end) {
    board.step();
    if (board.loops >= end) break;
    screens.push(board.screen().join('|'));
    buzzer.push(board.pins[6]);
  }
  return { board, screens, buzzed: buzzer.includes(1), leds: [13, 8, 7].map(p => board.pins[p]) };
}

test('quiet house: blank screen, no buzzer, no LEDs', () => {
  const r = play(QUIET);
  assert.deepEqual([...new Set(r.screens)], ['|']);
  assert.equal(r.buzzed, false);
  assert.deepEqual(r.leds, [0, 0, 0]);
});

for (const [name, distance, leds, warn, line, glyphs] of [
  ['6.1 intruder at a distance', 210, [1, 0, 0], '  CAUTION!!', 'Intruder is|  approaching', '{5}|{4}'],
  ['6.2 intruder close', 130, [1, 1, 0], '  ALERT!!', "Intruder's close| to the premises", '{2}|{3}'],
  ['6.3 intruder very close', 50, [1, 1, 1], '  WARNING!!', 'Intruder is|  very close', '{0}|{1}'],
]) test('figure ' + name, () => {
  const r = play({ ...QUIET, motion: true, distance });
  for (const s of ['Motion Detected|' + warn, line, glyphs]) assert.ok(r.screens.includes(s), s);
  assert.deepEqual(r.leds, leds);
  assert.ok(r.buzzed);
});

test('figure 6.4 fire', () => {
  const r = play({ ...QUIET, temp: 80 });
  assert.ok(r.screens.includes('FIRE ALERT!!|') && r.buzzed);
  assert.ok(!play({ ...QUIET, temp: 79 }).buzzed);
});

test('figure 6.5 smoke', () => {
  const r = play({ ...QUIET, gas: 100 });
  assert.ok(r.screens.includes('SMOKE ALERT!!|') && r.buzzed);
  assert.ok(!play({ ...QUIET, gas: 99 }).buzzed);
});

for (const distance of [210, 130, 50, 300]) test(`LEDs and display clear when movement at ${distance} cm stops`, () => {
  const { board } = play({ ...QUIET, motion: true, distance });
  const r = play(QUIET, 2, board);
  assert.deepEqual(r.leds, [0, 0, 0]);
  assert.deepEqual(board.screen(), ['', '']);
  assert.equal(board.pins[6], 0);
});

test('simulator does exactly what the compiled C++ sketch does', () => {
  const exe = path.join(fs.mkdtempSync(path.join(os.tmpdir(), 'sketch-')), 'host');
  execFileSync('c++', ['-std=c++17', '-Wno-everything', '-I', path.join(__dirname, 'stub'), path.join(__dirname, 'host.cpp'), '-o', exe]);
  for (const motion of [false, true]) for (const distance of [2, 50, 89, 90, 91, 169, 170, 171, 249, 250, 251, 336])
    for (const temp of [-40, 25, 79, 80, 125]) for (const gas of [0, 99, 100, 1023]) {
      const board = new Board(sketch);
      board.tracing = true;
      Object.assign(board.inputs, { motion, distance, temp, gas });
      const args = [Math.round(distance * 2 / 0.034), board.adc(15), board.adc(14), board.adc(19)];
      while (board.loops < 1) {
        board.step();
        if (board.loops) board.trace.length = board.trace.lastIndexOf('W 9 0', board.trace.length - 2);
      }
      const cpp = execFileSync(exe, args.map(String), { encoding: 'utf8' }).trimEnd().split('\n');
      assert.deepEqual(board.trace, cpp, JSON.stringify({ motion, distance, temp, gas }));
    }
});

test('index.html is up to date (run: node build.js)', () => {
  assert.equal(fs.readFileSync(path.join(root, 'index.html'), 'utf8'), build());
});

test('version 2: keypad, tilt sensor and texts', () => {
  const exe = path.join(os.tmpdir(), 'home-security-v2-' + process.pid);
  execFileSync('c++', ['-std=c++17', '-x', 'c++', '-I', path.join(__dirname, 'v2/stub'), path.join(__dirname, 'v2/host.cpp'), '-o', exe]);
  try { execFileSync(exe); }
  catch (e) { assert.fail(e.stdout ? e.stdout.toString() : e.message); }
  finally { fs.unlinkSync(exe); }
});
