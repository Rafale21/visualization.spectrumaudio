#include "Spectrum.h"
#include "Renderer.h"
#include <kodi/addon-instance/Visualization.h>
#include <mutex>
#include <thread>
#include <condition_variable>
#include <chrono>
class ATTR_DLL_LOCAL SpectrumAddon final : public kodi::addon::CAddonBase,
                                           public kodi::addon::CInstanceVisualization
{

  std::mutex mutex, audio, analysis;
  std::condition_variable ready;
  std::thread worker;
  bool repaint = false;
  void analyze()
  {
    for (;;)
    {
      {
        std::unique_lock<std::mutex> q(audio);
        ready.wait(q, [this] { return !running || !queue.empty(); });
        if (!running)
          return;
        queue.swap(batch);
      }
      {
        std::lock_guard<std::mutex> guard(analysis);
        engine.push(batch.data(), batch.size());
        batch.clear();
        lastPacket = std::chrono::steady_clock::now();
      }
    }
  }

  spectrum::Engine engine;
  spectrum::Strip strip;
  spectrum::Settings settings;
  std::unique_ptr<Renderer> renderer;
  std::vector<float> queue, batch;
  bool running = false, changed = true;
  int rate = 0, channels = 0, preset = 0;
  std::chrono::steady_clock::time_point tick{}, lastPacket{};
  void read()
  {
    using kodi::addon::CheckSettingInt;
    CheckSettingInt("fft", settings.fft);
    CheckSettingInt("seconds", settings.seconds);
    CheckSettingInt("minHz", settings.minHz);
    CheckSettingInt("maxHz", settings.maxHz);
    CheckSettingInt("floor", settings.floor);
    CheckSettingInt("ceiling", settings.ceiling);
    CheckSettingInt("brightness", settings.brightness);
    CheckSettingInt("palette", settings.palette);
    CheckSettingInt("orientation", settings.orientation);
    CheckSettingInt("scale", settings.scale);
  }

public:
  bool openVideo()
  {
    strip.configure(Width(), Height());
    strip.paletteKey = -1;
    renderer = makeRenderer();
    if (!renderer->init(Device(), strip.W, strip.H))
    {
      renderer->stop();
      renderer.reset();
      return false;
    }
    changed = true;
    return true;
  }
  void closeVideo()
  {
    if (renderer)
    {
      renderer->stop();
      renderer.reset();
    }
  }
  bool openAudio(int ch, int sr)
  {
    read();
    rate = sr;
    channels = ch;
    try
    {
      if (!engine.reset(sr, ch, settings.fft, settings.seconds))
        return false;
      std::lock_guard<std::mutex> q(audio);
      queue.clear();
      batch.clear();
      queue.reserve(size_t(sr) * ch / 4);
      batch.reserve(size_t(sr) * ch / 4);
      running = true;
      lastPacket = {};
      worker = std::thread(&SpectrumAddon::analyze, this);
    }
    catch (...)
    {
      closeAudio();
      return false;
    }
    changed = true;
    tick = {};
    preset = settings.scale && settings.maxHz == 192000 && settings.floor == -120 ? 1 : 0;
    return true;
  }
  void closeAudio()
  {
    {
      std::lock_guard<std::mutex> q(audio);
      running = false;
      queue.clear();
    }
    ready.notify_all();
    if (worker.joinable())
      worker.join();
    // Keep allocations until DeInit. Reset invalidates all previous samples.
  }
  ~SpectrumAddon() override { closeAudio(); }
  bool Init() override
  {
    std::lock_guard<std::mutex> l(mutex);
    return openVideo();
  }
  void DeInit() override
  {
    std::lock_guard<std::mutex> l(mutex);
    closeAudio();
    closeVideo();
    engine = {};
    strip = {};
  }
  bool AudioStart(int ch, int sr, int) override
  {
    std::lock_guard<std::mutex> l(mutex);
    closeAudio();
    return openAudio(ch, sr);
  }
  void AudioStop() override
  {
    std::lock_guard<std::mutex> l(mutex);
    closeAudio();
  }
  void AudioData(const float *pcm, size_t length) override
  {
    std::unique_lock<std::mutex> q(audio, std::try_to_lock);
    if (!q || !running || !pcm || !length)
      return;
    if (length > queue.capacity() - queue.size())
      queue.clear();
    if (length <= queue.capacity())
      queue.insert(queue.end(), pcm, pcm + length);
    q.unlock();
    ready.notify_one();
  }
  void Render() override
  {
    std::lock_guard<std::mutex> l(mutex);
    if (!running || !renderer)
      return;
    auto now = std::chrono::steady_clock::now();
    strip.rows = 0;
    {
      std::unique_lock<std::mutex> guard(analysis, std::try_to_lock);
      if (!guard && changed)
        return;
      if (guard && (changed || (now - lastPacket < std::chrono::milliseconds(180))))
      {
        strip.update(engine, settings, changed, std::chrono::duration<double>(now - tick).count());
        changed = false;
        tick = now;
      }
      else
        strip.refreshColors(settings);
    }
    repaint = false;
    renderer->draw(strip, X(), Y(), Width(), Height());
  }
  bool IsDirty() override
  {
    std::lock_guard<std::mutex> l(mutex);
    if (!running)
      return false;
    if (changed || repaint)
      return true;
    std::unique_lock<std::mutex> guard(analysis, std::try_to_lock);
    return !guard || std::chrono::steady_clock::now() - lastPacket < std::chrono::milliseconds(180);
  }
  ADDON_STATUS SetSetting(const std::string &name, const kodi::addon::CSettingValue &value) override
  {
    std::lock_guard<std::mutex> l(mutex);
    int v = value.GetInt();
    if (name == "seconds")
    {
      auto proposed = settings;
      proposed.seconds = std::clamp(v, 5, 300);
      if (running && proposed.seconds != settings.seconds)
      {
        try
        {
          spectrum::Engine next;
          if (!next.reset(rate, channels, settings.fft, proposed.seconds))
            return ADDON_STATUS_UNKNOWN;
          std::lock_guard<std::mutex> guard(analysis);
          engine = std::move(next);
        }
        catch (...)
        {
          return ADDON_STATUS_UNKNOWN;
        }
      }
      settings = proposed;
    }
    else if (name == "fft")
    {
      if (v < 512 || v > 16384 || (v & (v - 1)))
        return ADDON_STATUS_UNKNOWN;
      if (running)
      {
        try
        {
          spectrum::Engine next;
          if (!next.reset(rate, channels, v, settings.seconds))
            return ADDON_STATUS_UNKNOWN;
          std::lock_guard<std::mutex> guard(analysis);
          engine = std::move(next);
        }
        catch (...)
        {
          return ADDON_STATUS_UNKNOWN;
        }
      }
      settings.fft = v;
    }

    else if (name == "minHz")
      settings.minHz = v;
    else if (name == "maxHz")
      settings.maxHz = v;
    else if (name == "floor")
      settings.floor = v;
    else if (name == "ceiling")
      settings.ceiling = v;
    else if (name == "brightness")
      settings.brightness = v;
    else if (name == "palette")
      settings.palette = v;
    else if (name == "orientation")
      settings.orientation = v;
    else if (name == "scale")
    {
      settings.scale = v;
      preset = v && settings.maxHz == 192000 && settings.floor == -120 ? 1 : 0;
    }
    else
      return ADDON_STATUS_UNKNOWN;
    if (name == "palette" || name == "brightness" || name == "floor" || name == "ceiling")
      repaint = true;
    else
      changed = true;
    return ADDON_STATUS_OK;
  }
  bool GetPresets(std::vector<std::string> &p) override
  {
    p = {kodi::addon::GetLocalizedString(30110, "Music"),
         kodi::addon::GetLocalizedString(30111, "Exploration")};
    return true;
  }
  int GetActivePreset() override
  {
    std::lock_guard<std::mutex> l(mutex);
    return preset;
  }
  bool LoadPreset(int p) override
  {
    if (p < 0 || p > 1)
      return false;
    std::lock_guard<std::mutex> l(mutex);
    preset = p;
    settings.scale = 1;
    settings.minHz = p ? 0 : 30;
    settings.maxHz = p ? 192000 : 20000;
    settings.floor = p ? -120 : -100;
    settings.ceiling = 0;
    changed = true;
    return true;
  }
  bool NextPreset() override { return LoadPreset(1 - GetActivePreset()); }
  bool PrevPreset() override { return NextPreset(); }
};
ADDONCREATOR(SpectrumAddon)
