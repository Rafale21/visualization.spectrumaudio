#include "Butterfly.h"
#include "Spectrum.h"
#include <limits>
namespace spectrum
{
constexpr float pi = 3.14159265358979323846f;
bool Engine::reset(int rate, int ch, int fft, int seconds)
{
  if (rate < 8000 || rate > 384000 || ch < 1 || ch > 32 || fft < 512 || fft > 16384 ||
      (fft & (fft - 1)))
    return false;
  sampleRate = rate;
  channels = ch;
  n = fft;
  hop = n / 4;
  pos = filled = since = partial = slotFrames = 0;
  total = 0;
  left.assign(n, 0);
  right.assign(n, 0);
  window.resize(n);
  work.resize(n);
  twiddle.resize(n);
  reverse.resize(n);
  for (int i = 0; i < n; ++i)
  {
    window[i] = 0.5f - 0.5f * std::cos(2 * pi * i / n);
    size_t x = i, y = 0;
    for (int k = n; k > 1; k >>= 1)
    {
      y = (y << 1) | (x & 1);
      x >>= 1;
    }
    reverse[i] = y;
  }
  for (int half = 1; half < n; half *= 2)
    for (int j = 0; j < half; j++)
      twiddle[half + j] = std::polar(1.f, -pi * j / half);
  const size_t wanted = (size_t(rate) * std::clamp(seconds, 5, 300) + hop - 1) / hop;
  const size_t maxSlots = (32u * 1024u * 1024u) / bins();
  framesPerSlot = int((wanted + maxSlots - 1) / maxSlots);
  capacity = (wanted + framesPerSlot - 1) / framesPerSlot;
  // total bounds all reads, so old slots need no clearing on track changes.
  if (history.capacity() > capacity * bins() * 2)
    std::vector<uint8_t>().swap(history);
  history.resize(capacity * bins());
  pending.assign(bins(), 0);
  return true;
}
void Engine::push(const float *pcm, size_t length)
{
  if (!pcm || !n)
    return;
  for (size_t i = 0; i < length; ++i)
  {
    frame[partial++] = std::isfinite(pcm[i]) ? std::clamp(pcm[i], -16.f, 16.f) : 0.f;
    if (partial != channels)
      continue;
    partial = 0;
    left[pos] = frame[0];
    right[pos] = channels > 1 ? frame[1] : frame[0];
    pos = (pos + 1) % n;
    if (filled < n)
    {
      if (++filled == n)
      {
        transform();
        since = 0;
      }
    }
    else if (++since >= hop)
    {
      transform();
      since = 0;
    }
  }
}
void Engine::transform()
{
  // Pack stereo into one complex FFT; recover both real spectra without phase cancellation.
  for (int i = 0; i < n; ++i)
  {
    int j = (pos + i) % n;
    work[reverse[i]] = {left[j] * window[i], right[j] * window[i]};
  }
  static const auto fast = chooseStage();
  for (int half = 1; half < n; half *= 2)
  {
    for (int i = 0; i < n; i += 2 * half)
    {
      auto a = work.data() + i;
      auto w = twiddle.data() + half;
      if (half < 4)
        scalar(a, a + half, w, half);
      else
        fast(a, a + half, w, half);
    }
  }
  for (int k = 0; k < bins(); ++k)
  {
    auto a = work[k], b = std::conj(work[(n - k) % n]);
    float l = std::abs((a + b) * 0.5f), r = std::abs((a - b) * 0.5f);
    float amp = std::max(l, r) * (k == 0 || k == n / 2 ? 2.f : 4.f) / n;
    float dbv = 20.f * std::log10(std::max(amp, 1e-10f));
    uint8_t q = uint8_t(std::lround(std::clamp((dbv + 150.f) / 150.f, 0.f, 1.f) * 255));
    pending[k] = std::max(pending[k], q);
  }
  if (++slotFrames >= framesPerSlot)
  {
    std::copy(pending.begin(), pending.end(), history.begin() + (total % capacity) * bins());
    ++total;
    slotFrames = 0;
    std::fill(pending.begin(), pending.end(), 0);
  }
}
const uint8_t *Engine::latest() const
{
  return total ? history.data() + ((total - 1) % capacity) * bins() : nullptr;
}
static std::array<uint8_t, 4> color(float v, int palette, int brightness, double seconds = 0)
{
  using RGB = std::array<float, 3>;
  static const RGB fire[] = {{0, 0, 0},    {55, 0, 0},    {145, 0, 0},
                             {235, 70, 0}, {255, 175, 0}, {255, 245, 0}};
  v = std::clamp(v, 0.f, 1.f);
  RGB c{};
  if (palette == 4)
  {
    static constexpr RGB stops[] = {{255, 0, 0},  {242, 95, 0},  {196, 196, 0},
                                    {25, 218, 0}, {232, 120, 0}, {255, 0, 0}};
    double phase = seconds / 1200.;
    double segment = (phase - std::floor(phase)) * 5.;
    int k = std::min(4, int(segment));
    float t = float(segment - k);
    t = t * t * (3 - 2 * t);
    for (int j = 0; j < 2; j++)
      c[j] = v * (stops[k][j] + (stops[k + 1][j] - stops[k][j]) * t);
  }
  else if (palette == 0)
  {
    float p = v * 5;
    int i = std::min(4, int(p));
    for (int j = 0; j < 3; ++j)
      c[j] = fire[i][j] + (fire[i + 1][j] - fire[i][j]) * (p - i);
  }
  else if (palette == 1)
    c = {255 * v, 185 * v, 0};
  else if (palette == 2)
    c = {35 * v, 255 * v, 0};
  else
    c = {255 * v, 255 * v, 255 * v};
  float b = std::clamp(brightness, 0, 100) / 100.f;
  return {uint8_t(c[0] * b), uint8_t(c[1] * b), uint8_t(c[2] * b), 255};
}
void Engine::image(const Settings &s, int width, int height, std::vector<uint8_t> &rgba) const
{
  if (width <= 0 || height <= 0)
    return;
  rgba.assign(size_t(width) * height * 4, 0);
  for (size_t i = 3; i < rgba.size(); i += 4)
    rgba[i] = 255;
  if (!n || !total)
    return;
  const int timePixels = s.orientation ? height : width,
            freqPixels = s.orientation ? width : height;
  double slotSec = double(hop) * framesPerSlot / sampleRate;
  double visible = std::max(1.0, double(s.seconds) / slotSec), end = double(total);
  const int64_t oldest = int64_t(total > capacity ? total - capacity : 0);
  double hi = std::min(double(s.maxHz), sampleRate / 2.0),
         lo = std::clamp(double(s.minHz), 0.0, std::max(0.0, hi - 1));
  if (s.scale == 0)
    lo = std::max(1.0, lo);
  auto hz = [&](double f) { return s.scale ? lo + (hi - lo) * f : lo * std::pow(hi / lo, f); };
  std::vector<std::pair<int, int>> ranges(freqPixels);
  for (int y = 0; y < freqPixels; ++y)
  {
    double a = hz(double(y) / freqPixels) * n / sampleRate,
           b = hz(double(y + 1) / freqPixels) * n / sampleRate;
    int l = std::clamp(int(std::ceil(a)), 0, bins() - 1),
        r = std::clamp(int(std::floor(b)), 0, bins() - 1);
    if (l > r)
      l = r = std::clamp(int(std::lround((a + b) / 2)), 0, bins() - 1);
    ranges[y] = {l, r};
  }
  std::array<std::array<uint8_t, 4>, 256> lut;
  for (int i = 0; i < 256; ++i)
    lut[i] = color((db(i) - s.floor) / std::max(1, s.ceiling - s.floor), s.palette, s.brightness);
  std::vector<uint8_t> peaks(bins());
  for (int t = 0; t < timePixels; ++t)
  {
    double a = end - visible + visible * t / timePixels,
           b = end - visible + visible * (t + 1) / timePixels;
    int64_t first = std::max(oldest, int64_t(std::floor(a))),
            last = std::min(int64_t(total) - 1, int64_t(std::ceil(b)) - 1);
    if (first > last)
      continue;
    const uint8_t *data = history.data() + (uint64_t(first) % capacity) * bins();
    if (first < last)
    {
      std::copy(data, data + bins(), peaks.begin());
      for (auto f = first + 1; f <= last; ++f)
      {
        auto p = history.data() + (uint64_t(f) % capacity) * bins();
        for (int k = 0; k < bins(); ++k)
          peaks[k] = std::max(peaks[k], p[k]);
      }
      data = peaks.data();
    }
    for (int y = 0; y < freqPixels; ++y)
    {
      auto [l, r] = ranges[y];
      uint8_t p = *std::max_element(data + l, data + r + 1);
      int x = s.orientation ? y : t, row = s.orientation ? t : height - 1 - y;
      auto c = lut[p];
      std::copy(c.begin(), c.end(), rgba.begin() + (size_t(row) * width + x) * 4);
    }
  }
}
} // namespace spectrum
#include "Strip.h"
#include <chrono>
namespace spectrum
{
void Strip::refreshColors(const Settings &s)
{
  const int key = s.palette * 10000000 + s.brightness * 10000 + (s.floor + 150) * 64 + s.ceiling;
  const auto t = s.palette == 4 ? std::chrono::duration_cast<std::chrono::seconds>(
                                      std::chrono::steady_clock::now().time_since_epoch())
                                      .count()
                                : 0;
  paletteDirty = key != paletteKey || t != colorTick;
  if (!paletteDirty)
    return;
  paletteKey = key;
  colorTick = t;
  for (int i = 0; i < 256; i++)
    lut[i] = color((Engine::db(i) - s.floor) / std::max(1, s.ceiling - s.floor), s.palette,
                   s.brightness, t);
}
void Strip::update(const Engine &e, const Settings &s, bool reset, double dt)
{
  refreshColors(s);
  const int bins = e.bins();
  const double fps = double(e.sampleRate) / (e.hop * e.framesPerSlot);
  if (reset)
  {
    ranges.resize(W);
    double visible = std::max(1., fps * s.seconds);
    group = std::max(1, int(std::ceil((visible + fps * .16) / (H - 4))));
    span = visible / group;
    double hi = std::min(double(s.maxHz), e.sampleRate * .5);
    double lo = std::clamp(double(s.minHz), s.scale ? 0. : 1., hi - 1);
    auto hz = [&](double f)
    { return (s.scale ? lo + (hi - lo) * f : lo * std::pow(hi / lo, f)) * e.n / e.sampleRate; };
    for (int i = 0; i < W; i++)
    {
      double a = hz(double(i) / W), b = hz(double(i + 1) / W);
      int l = std::clamp(int(ceil(a)), 0, bins - 1), r = std::clamp(int(floor(b)), 0, bins - 1);
      if (l > r)
        l = r = std::clamp(int(std::lround((a + b) * .5)), 0, bins - 1);
      ranges[i] = {l, r};
    }
    peaks.resize(bins);
  }
  long long end = (long long)e.total;
  long long next = std::floor(double(end) / group);
  long long first = reset ? next - H : std::max(cursor, next - H);
  rows = int(next - first);
  start = int(first & (H - 1));
  cursor = next;
  data.resize(size_t(rows) * W);
  const long long oldest = std::max(0LL, (long long)e.total - (long long)e.capacity);
  for (int j = 0; j < rows; j++)
  {
    auto dst = data.data() + size_t(j) * W;
    long long a = std::max(oldest, (first + j) * group), b = (first + j + 1) * group;
    if (a >= b)
    {
      std::fill_n(dst, W, 0);
      continue;
    }
    auto block = [&](long long t) { return e.history.data() + (t % e.capacity) * bins; };
    auto p = block(a);
    if (b > a + 1)
    {
      std::copy_n(p, bins, peaks.begin());
      for (auto t = a + 1; t < b; t++)
      {
        auto q = block(t);
        for (int k = 0; k < bins; k++)
          peaks[k] = std::max(peaks[k], q[k]);
      }
      p = peaks.data();
    }
    for (auto [l, r] : ranges)
    {
      auto v = *std::max_element(p + l, p + r + 1);
      *dst++ = v;
    }
  }
  // Interpolate the read head between audio packets, including across wrap.
  const double speed = fps / group;
  const double limit = double(next) - 0.5;
  const double target = limit - 0.065 * speed - 0.5;
  if (reset || dt > 0.25 || dt <= 0 || limit - position > H - span - 1)
    position = target;
  else
  {
    const double step = speed * dt;
    const double correction =
        std::clamp((target - position - step) * dt * 1.6, -step * .06, step * .06);
    position = std::min(limit, position + step + correction);
  }
  float t1 = float((position - std::floor(position / H) * H) / H), t0 = t1 - float(span / H);
  for (int i = 0; i < 4; i++)
  {
    int x = i / 2, y = i % 2;
    auto v = vertices + 4 * i;
    v[0] = 2 * x - 1;
    v[1] = 1 - 2 * y;
    v[2] = s.orientation ? x : 1 - y;
    v[3] = (s.orientation ? y : x) ? t1 : t0;
  }
}
} // namespace spectrum
