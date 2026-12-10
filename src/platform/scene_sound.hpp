// SPDX-License-Identifier: MPL-2.0
/* The scenes' own sounds, looped through the SDK's AudioPcm: the fireplace's
 * crackle and the waterfall's rush. Opened once; silent by writing silence so
 * the device stays ready. While a sound is heard the app holds the car's
 * audio connection, so iDrive's media stops; sound off or leaving the scene
 * releases it and the media comes back. */
#ifndef AURA_PLATFORM_SCENE_SOUND_HPP
#define AURA_PLATFORM_SCENE_SOUND_HPP

#include <atomic>

#include "nbt/app/audio_pcm.hpp"

#include "core/pcm_loop.hpp"

namespace aura {

class SceneSound {
 public:
  enum Id { kNone = -1, kCrackle = 0, kRush, kSounds };

  SceneSound();
  ~SceneSound();
  /* Opens playback and reads the loops at the rate the device took. False
   * when the device is missing (NBT_NO_AUDIO) or open failed; the scenes
   * still run without sound. */
  bool init();
  /* True once init() opened the device: without it no sound can play. */
  bool available() const { return open_; }
  /* The driver's preference for one sound: remembered while other scenes are
   * shown. Every sound starts wanted. */
  void set_wanted(Id sound, bool wanted);
  bool wanted(Id sound) const;
  /* The sound of the scene on screen, kNone when it has none: the only one
   * that may be heard. */
  void set_active(Id sound);
  void shutdown();

 private:
  SceneSound(const SceneSound&);
  SceneSound& operator=(const SceneSound&);

  static void render(void* context, int16_t* out_lr, int frames);
  void fill(int16_t* out_lr, int frames);
  void apply_route();

  nbt::app::AudioPcm pcm_;
  /* Read only by the playback thread once audible_ first names them. */
  PcmLoop loops_[kSounds];
  /* The callback reads only this: the sound heard, or kNone. The UI thread
   * owns what it is made from. */
  std::atomic<int> audible_;
  bool wanted_[kSounds];
  Id active_;
  Id heard_; /* active and wanted, last logged */
  bool open_;
};

}  // namespace aura

#endif /* AURA_PLATFORM_SCENE_SOUND_HPP */
