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
  EGLint b[] = {EGL_WIDTH, 1280, EGL_HEIGHT, 720, EGL_NONE},
         c[] = {EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE};
  auto s = eglCreatePbufferSurface(d, cfg, b);
  auto ctx = eglCreateContext(d, cfg, EGL_NO_CONTEXT, c);
  assert(eglMakeCurrent(d, s, s, ctx));
  spectrum::Strip q;
  auto r = makeRenderer();
  assert(r->init(nullptr, q.W, q.H));
  spectrum::Engine e;
  assert(e.reset(48000, 1, 1024));
  // Synthetic, non-musical test tones with sweeping harmonics and impulses.
  std::vector<float> pcm(48000*11);
  double phase=0;
  unsigned rng=123;
  for(size_t i=0;i<pcm.size();i++){
    double t=i/48000., x=t-0.92;
    double f=420+240*sin(2.4*x)+110*cos(4.3*x)+1250*exp(-pow((x-5.)/1.1,2));
    phase+=6.283185307*f/48000;
    double val=0;
    for(int h=1;h<=18 && h*f<21500;h++)val+=.21*sin(h*phase)/h*(.5+.49*cos(h*.8+t*4));
    rng=1664525u*rng+1013904223u;
    pcm[i]=val+.14*(rng/4294967296.-.5)*exp(-45*fmod(t,.81));
  }
  e.push(pcm.data(),pcm.size());
  for(int palette:{0,2}){
    spectrum::Settings st;st.palette=palette;st.scale=palette?0:1;
    q.update(e,st,true);r->draw(q,0,0,1280,720);
    std::vector<unsigned char> data(1280*720*4);
    glReadPixels(0,0,1280,720,GL_RGBA,GL_UNSIGNED_BYTE,data.data());assert(!glGetError());
    FILE* fp=fopen(palette?"green.ppm":"fire.ppm","wb");assert(fp);
    fprintf(fp,"P6\n1280 720\n255\n");
    for(int y=719;y>=0;y--)for(int x=0;x<1280;x++)fwrite(&data[(1280*y+x)*4],1,3,fp);
    fclose(fp);
  }
  r->stop();
}
