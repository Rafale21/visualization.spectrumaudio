#include "Strip.h"
#pragma once
#include <cstdint>
#include <memory>
class Renderer
{
public:
  virtual ~Renderer() = default;
  virtual bool init(void *device, int w, int h) = 0;
  virtual void draw(const spectrum::Strip &strip, int x, int y, int w, int h) = 0;
  virtual void stop() = 0;
};
std::unique_ptr<Renderer> makeRenderer();
