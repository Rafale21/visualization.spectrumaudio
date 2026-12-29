#pragma once
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdint>
#include <vector>
#include <array>
namespace spectrum
{
struct Settings
{
  int fft = 1024, seconds = 10, minHz = 30, maxHz = 20000, floor = -100, ceiling = 0,
      brightness = 100, palette = 0, orientation = 0, scale = 1;
};
class Engine
{
  friend struct Strip;

public:
  bool reset(int rate, int channels, int fft, int seconds = 10);
  void push(const float *pcm, size_t length);
  void image(const Settings &s, int width, int height, std::vector<uint8_t> &rgba) const;
  const uint8_t *latest() const;
  uint64_t count() const { return total; }
  size_t historyBytes() const { return history.size(); }
  int rate() const { return sampleRate; }
  int bins() const { return n / 2 + 1; }
  int hopSize() const { return hop; }
  static float db(uint8_t v) { return float(v) * 150.f / 255.f - 150.f; }

private:
  void transform();
  int sampleRate = 0, channels = 0, n = 0, hop = 0, pos = 0, filled = 0, since = 0, partial = 0,
      framesPerSlot = 1, slotFrames = 0;
  size_t capacity = 0;
  uint64_t total = 0;
  std::vector<float> left, right, window;
  std::vector<std::complex<float>> work, twiddle;
  std::vector<size_t> reverse;
  std::vector<uint8_t> history, pending;
  std::array<float, 32> frame{};
};
} // namespace spectrum
