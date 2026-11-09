// SPEC 11.4 gates headless runs on the engine clock. SPEC 2.7's hardware
// playback requirement stays separate and must never pass without observations.
export const soakAcceptanceModes = ['engine-clock', 'playback'];

export function assessSoak(report, mode, minimumSeconds) {
  if (!soakAcceptanceModes.includes(mode)) throw Error('Invalid soak acceptance mode');
  const clockPassed = !report.failure && report.seconds >= minimumSeconds && report.missedQuanta === 0 &&
    report.clockDifferenceFrames === 0 && report.eventErrors === 0 && report.errors.length === 0;
  const playbackPassed = report.playbackStatsAvailable ?
    report.underrunEvents === 0 && report.underrunDuration === 0 : null;
  return { mode, minimumSeconds, clockPassed, playbackPassed,
    passed: clockPassed && (mode === 'engine-clock' || playbackPassed === true) };
}
