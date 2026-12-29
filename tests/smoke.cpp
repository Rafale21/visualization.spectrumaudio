#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include "Renderer.h"
#include "Spectrum.h"
#include <cassert>
#include <cstdio>
int main()
{
  auto d = eglGetDisplay(EGL_DEFAULT_DISPLAY);
  assert(eglInitialize(d, nullptr, nullptr));
  EGLint a[] = {EGL_SURFACE_TYPE,
                EGL_PBUFFER_BIT,
                EGL_RENDERABLE_TYPE,
                EGL_OPENGL_ES2_BIT,
                EGL_RED_SIZE,
                8,
                EGL_GREEN_SIZE,
                8,
                EGL_BLUE_SIZE,
                8,
                EGL_NONE},
         n;
  EGLConfig cfg;
  assert(eglChooseConfig(d, a, &cfg, 1, &n) && n);
  EGLint b[] = {EGL_WIDTH, 320, EGL_HEIGHT, 200, EGL_NONE},
         c[] = {EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE};
  auto s = eglCreatePbufferSurface(d, cfg, b);
  auto ctx = eglCreateContext(d, cfg, EGL_NO_CONTEXT, c);
  assert(eglMakeCurrent(d, s, s, ctx));
  spectrum::Strip q;
  auto r = makeRenderer();
  assert(r->init(nullptr, q.W, q.H));
  spectrum::Engine e;
  assert(e.reset(48000, 1, 1024));
  std::vector<float> pcm(48000);
  for (int i = 0; i < 48000; i++)
    pcm[i] = sin(i * 0.2);
  spectrum::Settings st;
  st.palette = 4;
  std::vector<uint8_t> out(320 * 200 * 4);
  for (int j = 0; j < 36; j++)
  {
    if (j == 24)
      st.orientation = 1;
    e.push(pcm.data(), pcm.size());
    q.update(e, st, j == 0 || j == 24);
    r->draw(q, 0, 0, 320, 200);
    glReadPixels(0, 0, 320, 200, GL_RGBA, GL_UNSIGNED_BYTE, out.data());
    assert(!glGetError());
    int lit = 0;
    for (int y = 0; y < 200; y++)
      for (int x = 0; x < 320; x++)
      {
        int i = 4 * (320 * y + x);
        assert(out[i + 2] == 0);
        lit += out[i] > 0;
      }
    assert(lit);
    if (j == 35)
      printf("%s %d lit pixels\n", glGetString(GL_VERSION), lit);
  }
  r->stop();
}
