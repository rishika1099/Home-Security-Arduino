// Runs home_security.ino in JavaScript. The sketch is translated at load time,
// so the .ino file stays the only copy of the program logic.

const HIGH = 1, LOW = 0;

function transpile(src) {
  const floats = [...src.matchAll(/\bfloat\s+(\w+)/g)].map(m => m[1]);
  return src
    .replace(/\/\/.*$/gm, '')
    .replace(/^#include.*$/gm, '')
    .replace(/\bLiquidCrystal\s+(\w+)\(([^)]*)\);/g, 'const $1 = new LiquidCrystal($2);')
    .replace(/\bbyte\s+(\w+)\[\]\s*=\s*\{([^}]*)\}/g, 'const $1 = [$2]')
    .replace(/\bB([01]{1,8})\b/g, '0b$1')
    .replace(/\((?:float|byte)\)/g, '')
    .replace(/\bvoid\s+(\w+)\(\)/g, 'function* $1()')
    .replace(/\bfloat\s+(\w+)\s*=\s*([^;]+);/g, 'let $1 = Math.fround($2);')
    .replace(/\bint\s+(\w+)\s*=\s*([^;]+);/g, 'let $1 = Math.trunc($2);')
    .replace(/\b(delay|delayMicroseconds|pulseIn)\(/g, 'yield* $1(')
    .replace(/Serial\.print(ln)?\((\w+)\)/g, (all, ln, name) =>
      floats.includes(name) ? `Serial.print${ln || ''}(${name}.toFixed(2))` : all);
}

class Board {
  constructor(src) {
    // What the outside world is doing.
    this.inputs = { distance: 300, temp: 25, gas: 60, motion: false };
    this.pins = new Array(20).fill(LOW);
    this.lcd = { cells: new Array(32).fill(32), glyphs: [], col: 0, row: 0 };
    this.serial = '';
    this.trace = [];
    this.tracing = false;
    this.loops = 0;
    this.serialDebt = 0; // ms spent printing at 9600 baud, paid at the next wait
    this.program = this.load(src);
  }

  log(entry) { if (this.tracing) this.trace.push(entry); }

  // Voltages on the analog pins, as the Uno's 10-bit ADC would report them.
  adc(pin) {
    const { temp, gas, motion } = this.inputs;
    if (pin === 14) return gas;                                          // A0
    if (pin === 15) return Math.floor((0.5 + temp / 100) / 5 * 1024 + 1e-9); // A1, TMP36
    if (pin === 19) return motion ? 1023 : 0;                            // A5
    return 0;
  }

  load(src) {
    const board = this, lcd = this.lcd;
    const wait = function* (ms) { const d = board.serialDebt; board.serialDebt = 0; yield ms + d; };
    const put = code => {
      if (lcd.col < 16 && lcd.row < 2) lcd.cells[lcd.row * 16 + lcd.col] = code;
      lcd.col++;
    };
    const clear = () => { lcd.cells.fill(32); lcd.col = lcd.row = 0; };
    const emit = text => {
      board.serial = (board.serial + text).slice(-4000);
      board.serialDebt += text.length * 10 / 9.6;
      board.log('S ' + JSON.stringify(text));
    };
    const api = {
      HIGH, LOW, OUTPUT: 1, INPUT: 0, A0: 14, A1: 15, A5: 19,
      pinMode() {},
      digitalWrite(pin, v) { board.pins[pin] = v; board.log(`W ${pin} ${v}`); },
      analogRead: pin => board.adc(pin),
      *delay(ms) { board.log(`D ${ms}`); yield* wait(ms); },
      *delayMicroseconds(us) {},
      *pulseIn() {
        const us = Math.round(board.inputs.distance * 2 / 0.034);
        yield* wait(us / 1000);
        return us;
      },
      Serial: { begin() {}, print: v => emit(String(v)), println: (v = '') => emit(v + '\r\n') },
      LiquidCrystal: class {
        begin() { clear(); }
        home() { lcd.col = lcd.row = 0; }
        clear() { clear(); board.log('X'); }
        createChar(n, rows) { lcd.glyphs[n] = rows; }
        setCursor(c, r) { lcd.col = c; lcd.row = r; board.log(`C ${c} ${r}`); }
        print(s) { for (const ch of s) put(ch.charCodeAt(0)); board.log('P ' + s); }
        write(n) { put(n); board.log(`G ${n}`); }
      },
    };
    const names = Object.keys(api);
    const make = new Function(...names, `"use strict";${transpile(src)}\nreturn { setup, loop };`);
    const { setup, loop } = make(...names.map(n => api[n]));
    return (function* () {
      yield* setup();
      for (;;) { yield* loop(); board.loops++; }
    })();
  }

  // Run to the next wait and return how long the sketch wants to wait, in ms.
  step() { return this.program.next().value; }

  // Display contents as two strings; custom characters show as {n}.
  screen() {
    const s = this.lcd.cells.map(c => c < 8 ? `{${c}}` : String.fromCharCode(c));
    return [s.slice(0, 16).join('').trimEnd(), s.slice(16).join('').trimEnd()];
  }
}

if (typeof module !== 'undefined') module.exports = { Board, transpile };
