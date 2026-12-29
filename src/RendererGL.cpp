#include "Renderer.h"
#include <kodi/gui/gl/GL.h>
#include <kodi/AddonBase.h>
#include <string>
namespace
{
class GLRenderer final : public Renderer
{
  GLuint program = 0, tex = 0, palette = 0, vbo = 0;
#if defined(HAS_GL) || (defined(HAS_GLES) && HAS_GLES >= 3)
  GLuint vao = 0;
#endif
  GLint pal = -1;
#if defined(HAS_GL) || HAS_GLES >= 3
  static constexpr GLenum channel = GL_RED;
#else
  static constexpr GLenum channel = GL_LUMINANCE;
#endif
  GLint pos = -1, uv = -1, sampler = -1;
  int iw = 0, ih = 0;
  GLuint shader(GLenum type, const char *source)
  {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &source, nullptr);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok)
    {
      char msg[2048] = {};
      glGetShaderInfoLog(s, sizeof(msg), nullptr, msg);
      kodi::Log(ADDON_LOG_ERROR, "Spectrum Audio shader: %s", msg);
      glDeleteShader(s);
      return 0;
    }
    return s;
  }

public:
  bool init(void *, int w, int h) override
  {
    iw = w;
    ih = h;
#if defined(HAS_GL)
    const char *vs =
        "#version 150\nin vec2 p; in vec2 t; out vec2 v; void main(){v=t;gl_Position=vec4(p,0,1);}";
    const char *fs = "#version 150\nin vec2 v; out vec4 c; uniform sampler2D image; uniform "
                     "sampler2D colors; void "
                     "main(){c=texture(colors,vec2((texture(image,v).r*255.+.5)/256.,.5));}";
#elif defined(HAS_GLES) && HAS_GLES >= 3
    const char *vs = "#version 300 es\nin vec2 p; in vec2 t; out vec2 v; void "
                     "main(){v=t;gl_Position=vec4(p,0.,1.);}";
    const char *fs = "#version 300 es\nprecision highp float; in vec2 v; out vec4 c; uniform "
                     "sampler2D image; uniform sampler2D colors; void "
                     "main(){c=texture(colors,vec2((texture(image,v).r*255.+.5)/256.,.5));}";
#else
    const char *vs = "attribute vec2 p; attribute vec2 t; varying vec2 v; void "
                     "main(){v=t;gl_Position=vec4(p,0.,1.);}";
    const char *fs =
        "precision highp float; varying vec2 v; uniform sampler2D image; uniform sampler2D colors; "
        "void "
        "main(){gl_FragColor=texture2D(colors,vec2((texture2D(image,v).r*255.+.5)/256.,.5));}";
#endif
    GLuint a = shader(GL_VERTEX_SHADER, vs), b = shader(GL_FRAGMENT_SHADER, fs);
    if (!a || !b)
    {
      if (a)
        glDeleteShader(a);
      if (b)
        glDeleteShader(b);
      return false;
    }
    program = glCreateProgram();
    glAttachShader(program, a);
    glAttachShader(program, b);
    glLinkProgram(program);
    glDeleteShader(a);
    glDeleteShader(b);
    GLint ok = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok)
    {
      stop();
      return false;
    }
    pos = glGetAttribLocation(program, "p");
    uv = glGetAttribLocation(program, "t");
    sampler = glGetUniformLocation(program, "image");
    pal = glGetUniformLocation(program, "colors");
    if (pal < 0 || pos < 0 || uv < 0 || sampler < 0)
    {
      stop();
      return false;
    }
    GLint oldBuffer = 0, oldTex = 0;
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &oldBuffer);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &oldTex);
    const float verts[] = {-1, 1, 0, 0, -1, -1, 0, 1, 1, 1, 1, 0, 1, -1, 1, 1};
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, oldBuffer);
#if defined(HAS_GL) || (defined(HAS_GLES) && HAS_GLES >= 3)
    glGenVertexArrays(1, &vao);
#endif
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexImage2D(GL_TEXTURE_2D, 0, channel, w, h, 0, channel, GL_UNSIGNED_BYTE, nullptr);
    glGenTextures(1, &palette);
    glBindTexture(GL_TEXTURE_2D, palette);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 256, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glBindTexture(GL_TEXTURE_2D, oldTex);
    return true;
  }
  void draw(const spectrum::Strip &strip, int, int, int, int) override
  {
    if (!program)
      return;
    GLint op = 0, ob = 0, ot = 0, oa = 0;
    glGetIntegerv(GL_CURRENT_PROGRAM, &op);
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &ob);
    glGetIntegerv(GL_ACTIVE_TEXTURE, &oa);
    glActiveTexture(GL_TEXTURE0);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &ot);
    GLboolean depth = glIsEnabled(GL_DEPTH_TEST), blend = glIsEnabled(GL_BLEND),
              cull = glIsEnabled(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
#if defined(HAS_GL) || (defined(HAS_GLES) && HAS_GLES >= 3)
    GLint ov = 0;
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &ov);
    glBindVertexArray(vao);
#endif
    glUseProgram(program);
    glBindTexture(GL_TEXTURE_2D, tex);
    if (strip.rows)
    {
      int n = std::min(strip.rows, ih - strip.start);
      glTexSubImage2D(GL_TEXTURE_2D, 0, 0, strip.start, iw, n, channel, GL_UNSIGNED_BYTE,
                      strip.data.data());
      if (n < strip.rows)
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, iw, strip.rows - n, channel, GL_UNSIGNED_BYTE,
                        strip.data.data() + n * iw);
    }
    glUniform1i(sampler, 0);
    GLint previous = 0;
    glActiveTexture(GL_TEXTURE1);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &previous);
    glBindTexture(GL_TEXTURE_2D, palette);
    if (strip.paletteDirty)
      glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 256, 1, GL_RGBA, GL_UNSIGNED_BYTE, strip.lut.data());
    glUniform1i(pal, 1);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(strip.vertices), strip.vertices, GL_STREAM_DRAW);
    glEnableVertexAttribArray(pos);
    glEnableVertexAttribArray(uv);
    glVertexAttribPointer(pos, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr);
    glVertexAttribPointer(uv, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float),
                          reinterpret_cast<void *>(2 * sizeof(float)));
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glDisableVertexAttribArray(pos);
    glDisableVertexAttribArray(uv);
#if defined(HAS_GL) || (defined(HAS_GLES) && HAS_GLES >= 3)
    glBindVertexArray(ov);
#endif
    glBindBuffer(GL_ARRAY_BUFFER, ob);
    glBindTexture(GL_TEXTURE_2D, previous);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, ot);
    glActiveTexture(oa);
    glUseProgram(op);
    if (depth)
      glEnable(GL_DEPTH_TEST);
    if (blend)
      glEnable(GL_BLEND);
    if (cull)
      glEnable(GL_CULL_FACE);
  }
  void stop() override
  {
    if (palette)
      glDeleteTextures(1, &palette);
    palette = 0;
    if (tex)
      glDeleteTextures(1, &tex);
    if (vbo)
      glDeleteBuffers(1, &vbo);
    if (program)
      glDeleteProgram(program);
#if defined(HAS_GL) || (defined(HAS_GLES) && HAS_GLES >= 3)
    if (vao)
      glDeleteVertexArrays(1, &vao);
    vao = 0;
#endif
    tex = vbo = program = 0;
  }
};
} // namespace
std::unique_ptr<Renderer> makeRenderer() { return std::make_unique<GLRenderer>(); }
