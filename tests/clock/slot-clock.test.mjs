import { test } from 'node:test';
import assert from 'node:assert/strict';
import { SlotClock } from '../../ui/web/slot-clock.js';

test('slots share the same render blocks and deliver 24 pulses per beat', () => {
  const run = () => {
    const clock = new SlotClock(), events = [];
    clock.update({ frame: 70, period: 1000 });
    for (let f = 0; f < 24000; f += 128) clock.render(f, Math.min(128, 24070 - f), true, (s) => events.push([f, s]));
    return events;
  };
  const events = run();
  assert.deepEqual(events, run());
  assert.deepEqual(events.slice(0, 2), [[0, 0xfa], [0, 0xf8]]);
  assert.equal(events.filter(([, s]) => s === 0xf8).length, 24);
});

test('late and resumed slots join at the next beat; stop silences the clock', () => {
  const clock = new SlotClock(), events = [], emit = (s) => events.push(s);
  clock.update({ frame: 0, period: 1000 });
  clock.render(4096, 128, true, emit);
  assert.deepEqual(events, []);
  clock.render(23936, 128, true, emit);
  clock.pause(emit);
  clock.render(25000, 128, false, emit);
  clock.render(48000, 128, true, emit);
  clock.update({ frame: 48500, period: 0 });
  clock.render(48400, 128, true, emit);
  clock.render(49000, 128, true, emit);
  assert.deepEqual(events, [0xfa, 0xf8, 0xfc, 0xfa, 0xf8, 0xfc]);
});
