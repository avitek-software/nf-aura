// SPDX-License-Identifier: MPL-2.0
/* Looped wood-fire sound through the SDK's AudioPcm. Opened once; mute by
 * writing silence so the device stays ready. While the crackle is heard the
 * app holds the car's audio connection, so iDrive's media stops; sound off or
 * leaving Fireplace releases it and the media comes back. */
#ifndef AURA_PLATFORM_CRACKLE_HPP
#define AURA_PLATFORM_CRACKLE_HPP

#include <atomic>

#include "nbt/app/audio_pcm.hpp"

#include "core/pcm_loop.hpp"

namespace aura {

class Crackle {
 public:
  Crackle();
  ~Crackle();
  /* Opens playback and reads the loop at the rate the device took. False
   * when the device is missing (NBT_NO_AUDIO) or open failed; the scene still
   * runs without sound. */
  bool init();
  /* True once init() opened the device: without it the sound cannot play. */
  bool available() const { return open_; }
  /* The driver's preference: remembered while other scenes are shown. */
  void set_wanted(bool wanted);
  bool wanted() const { return wanted_; }
  /* True only while Fireplace is on screen; otherwise the loop is silent. */
  void set_active(bool active);
  void shutdown();

 private:
  Crackle(const Crackle&);
  Crackle& operator=(const Crackle&);

  static void render(void* context, int16_t* out_lr, int frames);
  void fill(int16_t* out_lr, int frames);
  void apply_route();

  nbt::app::AudioPcm pcm_;
  /* Read only by the playback thread once audible_ is first true. */
  PcmLoop loop_;
  /* The callback reads only this combined flag; the UI thread owns both inputs. */
  std::atomic<bool> audible_;
  bool wanted_;
  bool active_;
  bool heard_; /* wanted and active, last logged */
  bool open_;
};

}  // namespace aura

#endif /* AURA_PLATFORM_CRACKLE_HPP */
