// Compiles the sketch against a pretend Uno and runs the scenarios in host.cpp
const test = require('node:test');
const assert = require('node:assert');
const { execFileSync } = require('node:child_process');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');

test('home security scenarios', () => {
  const exe = path.join(os.tmpdir(), 'home-security-' + process.pid);
  execFileSync('c++', ['-std=c++17', '-I', path.join(__dirname, 'stub'), path.join(__dirname, 'host.cpp'), '-o', exe]);
  try { execFileSync(exe); }
  catch (e) { assert.fail(e.stdout ? e.stdout.toString() : e.message); }
  finally { fs.unlinkSync(exe); }
});
