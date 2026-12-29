#include "Spectrum.h"
#include <iostream>
#include <cstdlib>
using namespace spectrum;
void check(bool a, const char *m)
{
  if (!a)
  {
    std::cerr << "FAIL: " << m << '\n';
    std::exit(1);
  }
}
int main()
{
  Engine e;
  check(!e.reset(48000, 2, 1000), "invalid FFT");
  check(e.reset(48000, 2, 4096), "reset");
  std::vector<float> pcm(48000 * 2);
  for (int i = 0; i < 48000; ++i)
  {
    float a = std::sin(2 * 3.141592653589793 * 1500 * i / 48000);
    pcm[2 * i] = a;
    pcm[2 * i + 1] = -a;
  }
  for (size_t i = 0; i < pcm.size(); i += 777)
    e.push(pcm.data() + i, std::min(size_t(777), pcm.size() - i));
  auto p = e.latest();
  check(p, "FFT output");
  check(std::max_element(p, p + e.bins()) - p == 128, "peak 1500 Hz, antiphase stereo");
  check(Engine::db(p[128]) > -1, "amplitude dBFS");
  check(e.count() == 43, "75% overlap");
  Settings s;
  s.scale = 1;
  s.seconds = 1;
  std::vector<uint8_t> img;
  e.image(s, 320, 200, img);
  check(img.size() == 320 * 200 * 4, "image size");
  for (size_t i = 2; i < img.size(); i += 4)
    check(img[i] == 0, "default palette no blue");
  check(std::any_of(img.begin(), img.end(), [](uint8_t a) { return a > 0 && a < 255; }),
        "image nonempty");
  s.brightness = 0;
  e.image(s, 320, 200, img);
  for (size_t i = 0; i < img.size(); i += 4)
    check(img[i] == 0 && img[i + 1] == 0 && img[i + 2] == 0 && img[i + 3] == 255,
          "brightness zero");
  check(e.reset(44100, 1, 512), "mono reset");
  std::vector<float> silence(1024, 0);
  e.push(silence.data(), silence.size());
  check(e.latest()[3] == 0, "silence");
  std::cout << "All DSP tests passed\n";
}
