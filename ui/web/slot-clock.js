// MIDI clock is 24 pulses per quarter note. Every worklet derives its pulses
// from the same audio frame origin, without timers or accumulating drift.
export class SlotClock {
  active = null;
  pending = null;
  started = false;

  update(command) { this.pending = command; }

  render(frame, length, ready, emit) {
    const end = frame + length;
    if (this.pending && this.pending.frame < end) {
      if (this.started && ready) emit(0xfc);
      this.started = false;
      this.active = this.pending.period ? this.pending : null;
      this.pending = null;
    }
    if (!ready || !this.active) return;
    const { frame: origin, period } = this.active;
    const first = Math.max(0, Math.ceil((frame - origin) / period));
    for (let i = first; origin + i * period < end; i++) {
      // Also start a newly loaded slot at the next shared quarter-note boundary.
      if (!this.started && i % 24 === 0) { emit(0xfa); this.started = true; }
      if (this.started) emit(0xf8);
    }
  }

  pause(emit) {
    if (this.started) emit(0xfc);
    this.started = false;
  }
}
