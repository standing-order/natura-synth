import { it, expect } from 'vitest';
import { tokens } from '../../web/src/generated/tokens';
function luminance(hex: string) {
  const rgb = [1, 3, 5].map(i => parseInt(hex.slice(i, i + 2), 16) / 255).map(v => v <= 0.04045 ? v / 12.92 : ((v + 0.055) / 1.055) ** 2.4);
  return rgb[0] * 0.2126 + rgb[1] * 0.7152 + rgb[2] * 0.0722;
}
it('every foundation text/background pairing exceeds 4.5:1', () => {
  const c = tokens.color;
  for (const text of [c.text, c.muted, c.active, c.alert]) for (const bg of [c.panel, c.raised]) {
    const a = luminance(text), b = luminance(bg);
    expect((Math.max(a, b) + 0.05) / (Math.min(a, b) + 0.05)).toBeGreaterThanOrEqual(4.5);
  }
});
