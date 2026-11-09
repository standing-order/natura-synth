import { describe, expect, it } from 'vitest';
import { assessSoak } from '../../tools/soak-acceptance.mjs';

const clean = () => ({ seconds: 600, missedQuanta: 0, clockDifferenceFrames: 0,
  eventErrors: 0, errors: [] as string[], playbackStatsAvailable: true,
  underrunEvents: 0, underrunDuration: 0 });

describe('headless clock acceptance and reference playback are distinct', () => {
  it('retains failed playback observations when the headless clock passes', () => {
    const report = { ...clean(), underrunEvents: 2, underrunDuration: .042665 };
    expect(assessSoak(report, 'engine-clock', 600)).toMatchObject({ passed: true, clockPassed: true, playbackPassed: false });
    expect(report.underrunEvents).toBe(2);
  });
  it('keeps playback underruns blocking in strict mode', () => {
    expect(assessSoak({ ...clean(), underrunEvents: 1 }, 'playback', 600).passed).toBe(false);
    expect(assessSoak({ ...clean(), underrunDuration: .001 }, 'playback', 600).passed).toBe(false);
  });
  it('does not turn unavailable playback statistics into a reference pass', () => {
    const report = { ...clean(), playbackStatsAvailable: false };
    expect(assessSoak(report, 'playback', 600)).toMatchObject({ passed: false, playbackPassed: null });
    expect(assessSoak(report, 'engine-clock', 600)).toMatchObject({ passed: true, playbackPassed: null });
  });
  it('never relaxes missed quanta or host-clock divergence in either mode', () => {
    for (const mode of ['engine-clock', 'playback']) for (const field of ['missedQuanta', 'clockDifferenceFrames'])
      expect(assessSoak({ ...clean(), [field]: 1 }, mode, 600).passed).toBe(false);
  });
  it('keeps event errors and page errors blocking in both modes', () => {
    for (const mode of ['engine-clock', 'playback']) {
      expect(assessSoak({ ...clean(), eventErrors: 1 }, mode, 600).passed).toBe(false);
      expect(assessSoak({ ...clean(), errors: ['engine failure'] }, mode, 600).passed).toBe(false);
    }
  });
  it('requires the complete requested duration', () => {
    for (const mode of ['engine-clock', 'playback']) expect(assessSoak({ ...clean(), seconds: 599.9 }, mode, 600).passed).toBe(false);
  });
  it('keeps a stopped-clock watchdog failure blocking even if counters look complete', () => {
    for (const mode of ['engine-clock', 'playback']) expect(assessSoak({ ...clean(), failure: 'Audio clock stopped advancing' }, mode, 600).passed).toBe(false);
  });
  it('passes a fully observed clean run in both modes', () => {
    for (const mode of ['engine-clock', 'playback']) expect(assessSoak(clean(), mode, 600)).toMatchObject({ passed: true, clockPassed: true, playbackPassed: true });
  });
  it('rejects an unrecognized policy', () => {
    expect(() => assessSoak(clean(), 'ignore-errors', 600)).toThrow('Invalid soak acceptance mode');
  });
});
