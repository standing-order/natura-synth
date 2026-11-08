#include "Engine.h"
#include <algorithm>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
namespace {
void u16(std::ofstream& stream, std::uint16_t v) { const char bytes[]{char(v), char(v >> 8)}; stream.write(bytes, 2); }
void u32(std::ofstream& stream, std::uint32_t v) { u16(stream, v & 65535); u16(stream, v >> 16); }
}
int main(int argc, char** argv) {
  static_assert(std::endian::native == std::endian::little);
  unsigned rate = 48000, block = 128; double seconds = 2;
  std::string wav, raw; bool benchmark = false;
  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    if (arg == "--benchmark") { benchmark = true; continue; }
    if (i + 1 >= argc) { std::cerr << "Missing argument\n"; return 1; }
    const std::string value = argv[++i];
    if (arg == "--sr") rate = std::stoul(value);
    else if (arg == "--block") block = std::stoul(value);
    else if (arg == "--seconds") seconds = std::stod(value);
    else if (arg == "--out") wav = value;
    else if (arg == "--raw") raw = value;
    else { std::cerr << "Unknown option: " << arg << '\n'; return 1; }
  }
  if (!block || block > natura::Engine::maxBlock || !std::isfinite(seconds) || seconds <= 0 || seconds > 600) return 1;
  natura::Engine engine;
  if (!engine.prepare(rate)) return 1;
  engine.setPower(true);
  const auto frames = static_cast<std::uint32_t>(rate * seconds);
  std::vector<float> audio(frames);
  const auto start = std::chrono::steady_clock::now();
  for (std::uint32_t offset = 0; offset < frames;) {
    const auto count = std::min(block, frames - offset);
    if (!engine.render(count)) return 1;
    std::copy_n(engine.left(), count, audio.data() + offset); offset += count;
  }
  const auto elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
  if (!raw.empty()) { std::ofstream file(raw, std::ios::binary); file.write(reinterpret_cast<const char*>(audio.data()), frames * 4); if (!file) return 1; }
  if (!wav.empty()) {
    std::ofstream file(wav, std::ios::binary);
    file.write("RIFF", 4); u32(file, 36 + frames * 8); file.write("WAVEfmt ", 8);
    u32(file, 16); u16(file, 3); u16(file, 2); u32(file, rate); u32(file, rate * 8); u16(file, 8); u16(file, 32);
    file.write("data", 4); u32(file, frames * 8);
    for (float sample : audio) { const float pair[]{sample, sample}; file.write(reinterpret_cast<const char*>(pair), 8); }
    if (!file) return 1;
  }
  if (benchmark) std::cout << "{\"audioSeconds\":" << seconds << ",\"renderSeconds\":" << elapsed << ",\"oneCorePercent\":" << elapsed / seconds * 100 << "}\n";
  return 0;
}
