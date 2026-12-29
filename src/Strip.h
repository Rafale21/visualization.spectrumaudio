#pragma once
#include "Spectrum.h"
namespace spectrum
{
struct Strip
{
  static constexpr int H = 2048;
  int W = 1024;
  bool paletteDirty = true;
  int paletteKey = -1;
  long long colorTick = -1;
  void refreshColors(const Settings &s);
  void configure(int width, int height)
  {
    int shortSide = std::min(width, height);
    W = shortSide > 1080 ? 2048 : shortSide <= 540 ? 512 : 1024;
  }
  int start = 0, rows = 0, group = 1;
  long long cursor = 0;
  double span = 1, position = 0;
  std::vector<uint8_t> data, peaks;
  std::vector<std::pair<int, int>> ranges;
  std::array<std::array<uint8_t, 4>, 256> lut;
  float vertices[16]{};
  void update(const Engine &, const Settings &, bool, double dt = 0);
};
} // namespace spectrum
