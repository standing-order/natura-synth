// Read the same forward offsets as the instrument. Optional telemetry (such
// as the sound stamp) can be appended after the timing and held-note fields.
export function telemetryLayout(definitions) {
  const state=80+2*definitions.parameters.length+definitions.modulation.sources.length;
  return {state,timing:state+4};
}
