// SPDX-License-Identifier: MPL-2.0
/* Where a scene's levels come from. A scene reads Levels from an AudioSource
 * and never knows what feeds it: today a generated, music-like signal; the
 * car's microphone once the SDK gives it to this form of application. */
#ifndef AURA_CORE_AUDIO_SOURCE_HPP
#define AURA_CORE_AUDIO_SOURCE_HPP

#include <stdint.h>

namespace aura {

enum { kBands = 24 };

/* One level per band, low frequencies first, each from 0 to 1. */
struct Levels {
  float band[kBands];
};

/* A music-like signal: a beat that kicks the low bands, and every band
 * drifting between targets of its own. The same seed and the same steps give
 * the same levels, so tests can assert them. */
class DemoSource {
 public:
  explicit DemoSource(uint32_t seed);
  void step(uint32_t dt_ms, Levels* out);

 private:
  float unit(); /* 0 to 1 */

  uint32_t state_;
  uint32_t beat_ms_;  /* since the last beat */
  uint32_t beat_len_; /* this beat's length */
  uint32_t drift_ms_; /* since the targets last changed */
  float kick_;        /* the beat's envelope, 1 falling to 0 */
  float energy_;      /* the passage's loudness */
  float target_[kBands];
  float level_[kBands];
};

/* The car's microphone. The SDK gives it to native programs only (its
 * docs/api.md, "Microphone"): in a module there is no descriptor, so this
 * never has levels yet. With SDK support, attach() gets the descriptor and
 * step() the analysis of what was captured. */
class MicSource {
 public:
  MicSource() : fd_(-1) {}
  void attach(int fd) { fd_ = fd; }
  bool available() const { return fd_ >= 0; }
  /* False while it has no levels to give. */
  bool step(uint32_t dt_ms, Levels* out);

 private:
  int fd_;
};

/* What a scene reads: the microphone when the driver wants it and it has
 * levels, else the demo signal. */
class AudioSource {
 public:
  enum Kind { kDemo = 0, kMic };
  enum MicState { kMicUnavailable = 0, kMicOff, kMicOn };

  explicit AudioSource(uint32_t seed);
  void attach_mic(int fd) { mic_.attach(fd); }
  /* The microphone icon: on asks for the microphone, off lets it go. */
  void set_mic_wanted(bool wanted) { wanted_ = wanted; }
  bool mic_wanted() const { return wanted_; }
  MicState mic_state() const;
  /* What fed the last step(). */
  Kind active() const { return active_; }
  void step(uint32_t dt_ms, Levels* out);

 private:
  DemoSource demo_;
  MicSource mic_;
  bool wanted_;
  Kind active_;
};

}  // namespace aura

#endif /* AURA_CORE_AUDIO_SOURCE_HPP */
