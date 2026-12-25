import assert from 'node:assert/strict';
import { readFile } from 'node:fs/promises';
const path = process.argv[2];
if (!path) throw new Error('Pass the simulator wasm path');
const { instance } = await WebAssembly.instantiate(await readFile(path));
const a = instance.exports;
a.sim_reset();
a.opxy_display_reset();
a.sim_tick(0);
a.opxy_display_render();
assert.equal(a.opxy_display_valid(), 1);
a.sim_parameter(3, 0); // All generated notes are F3.
a.sim_tick(0);
assert.equal(a.sim_destination(), 3);
assert.equal(a.sim_difficulty(), 1);
for (let level = 1; level <= 5; ++level) {
  a.sim_parameter(5, Math.floor((level - 0.5) * 32768 / 5)); a.sim_tick(0);
  assert.equal(a.sim_difficulty(), level);
}
for (let target = 0; target <= 8; ++target) {
  a.sim_parameter(4, Math.floor((target + 0.5) * 32768 / 9)); a.sim_tick(0);
  assert.equal(a.sim_destination(), target);
}
assert.equal(a.sim_playing(), 0);
for (const page of [2, 3, 4]) { a.sim_page(page); a.sim_tick(0); assert.equal(a.sim_playing(), 0); }
a.sim_page(1); a.sim_tick(0); assert.equal(a.sim_playing(), 0);
a.sim_note(54, 100, 1); a.sim_note(53, 100, 1); a.sim_tick(0);
assert.equal(a.sim_attempts(), 2);
assert.equal(a.sim_score(), 1);
assert.equal(a.sim_octave(), 0);
for (let oct = -2; oct <= 1; ++oct) {
  a.sim_parameter(7, Math.floor((oct + 2.5) * 32768 / 4)); a.sim_tick(0);
  assert.equal(a.sim_octave(), oct);
  a.sim_note(53, 100, 1); a.sim_tick(0);
}
assert.equal(a.sim_score(), 5);
assert.equal(a.sim_attempts(), 6);
a.sim_parameter(0, 10923); a.sim_tick(1000000);
assert.equal(a.sim_playing(), 0);
a.sim_note(53, 100, 0); a.sim_tick(0); assert.equal(a.sim_playing(), 0);
a.sim_note(53, 100, 1); a.sim_tick(1000000); assert.equal(a.sim_playing(), 1);
assert.equal(a.sim_attempts(), 7);
a.sim_parameter(0, 0); a.sim_tick(1000000); assert.equal(a.sim_playing(), 0);
a.sim_note(53, 100, 1); a.sim_tick(0); assert.equal(a.sim_attempts(), 8);
a.sim_parameter(0, 10923); a.sim_tick(1000000); assert.equal(a.sim_playing(), 0);
console.log('PASS: shared C++ button and note behavior');
