#include "Strip.h"
#include <cassert>
#include <cstdio>
int main()
{
  for (int hz : {60, 120})
    for (int sr : {44100, 48000})
    {
      spectrum::Engine e;
      spectrum::Settings s;
      spectrum::Strip q;
      assert(s.seconds == 10 && s.scale == 1 && s.fft == 1024);
      assert(e.reset(sr, 2, s.fft));
      std::vector<float> p(2048, .01f);
      double low = 100, hi = 0;
      int samples = 0;
      double prev = 0;
      for (int f = 0; f < hz * 30; f++)
      {
        while (samples + 1024 <= sr * f / hz)
        {
          e.push(p.data(), p.size());
          samples += 1024;
        }
        q.update(e, s, f == 0, 1. / hz);
        double dx = (q.position - prev) * 1920 / q.span;
        if (f > hz)
        {
          low = std::min(dx, low);
          hi = std::max(dx, hi);
          assert(dx > 0 && fabs(dx - 192. / hz) < .07 * 192 / hz);
        }
        prev = q.position;
      }
      printf("%d Hz %d samples/s %.4f..%.4f px/frame\n", hz, sr, low, hi);
    }
}
