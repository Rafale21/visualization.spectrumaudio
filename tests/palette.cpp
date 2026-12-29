#include "../src/Spectrum.cpp"
#include <cassert>
#include <cstdio>
int main()
{
  using namespace spectrum;
  assert(Settings{}.floor == -100);
  for (int t = 0; t < 1200; t++)
  {
    auto a = color(1, 4, 100, t);
    assert(a[2] == 0 && a == color(1, 4, 100, t + 1200));
    assert(color(0, 4, 100, t) == color(1, 4, 0, t));
  }
  assert(color(1, 4, 100, 0)[0] == 255);
  assert(color(1, 4, 100, 720)[1] == 218);
  puts("Palette OK");
}
