// SPDX-License-Identifier: MPL-2.0
#include "core/gallery.hpp"

#include <math.h>

#include "core/numbers.hpp"

namespace aura {
namespace {

/* The row is drawn for a 1280x480 window and scaled to any other. */
const float kDesignWidth = 1280.0f, kDesignHeight = 480.0f;
const float kMiddleX = 640.0f, kMiddleY = 208.0f;

/* A card that many places from the middle: how far its centre is, its size,
 * how dark and how solid it is. Between two places a card is between two
 * rows of this table. */
struct Stop {
  float dx, w, h, veil, opacity, chosen;
};
const Stop kStops[] = {
    {0.0f, 512.0f, 304.0f, 0.0f, 1.0f, 1.0f},     /* the chosen card */
    {440.0f, 320.0f, 208.0f, 0.52f, 1.0f, 0.0f},  /* its neighbours, inside the margins */
    {674.0f, 232.0f, 152.0f, 0.72f, 0.55f, 0.0f}, /* cut by the window's edge */
    {900.0f, 200.0f, 132.0f, 0.80f, 0.0f, 0.0f},  /* gone */
};
const int kLastStop = static_cast<int>(sizeof(kStops) / sizeof(kStops[0])) - 1;

/* The row covers this share of what is left of its way in each of these
 * milliseconds: quick off the mark, soft on arrival, settled in about 0.3 s. */
const float kEaseMs = 70.0f;
/* Nearer than this to the chosen card, the row is there. */
const float kArrived = 0.004f;

float between(float a, float b, float t) {
  return a + (b - a) * t;
}

/* The card `offset` places from the middle (negative: to its left). */
CardPlace place_at(float offset, int width, int height) {
  CardPlace place = {0, 0, 0, 0, 0, 0, 0};
  const float away = fabsf(offset);
  if (!(away < static_cast<float>(kLastStop))) return place;
  const int near = static_cast<int>(away);
  const float t = away - static_cast<float>(near);
  const Stop& a = kStops[near];
  const Stop& b = kStops[near + 1];
  const float sx = static_cast<float>(width) / kDesignWidth;
  const float sy = static_cast<float>(height) / kDesignHeight;
  /* One scale for the card's shape, so a window of another shape does not
   * stretch it. */
  const float s = sx < sy ? sx : sy;
  const float dx = between(a.dx, b.dx, t);
  place.x = (kMiddleX + (offset < 0.0f ? -dx : dx)) * sx;
  place.y = kMiddleY * sy;
  place.w = between(a.w, b.w, t) * s;
  place.h = between(a.h, b.h, t) * s;
  place.veil = between(a.veil, b.veil, t);
  place.opacity = between(a.opacity, b.opacity, t);
  place.chosen = between(a.chosen, b.chosen, t);
  return place;
}

}  // namespace

Gallery::Gallery(int count)
    : count_(count > 0 ? count : 0), chosen_(0), position_(0.0f), target_(0.0f) {}

void Gallery::turn(int detents) {
  if (count_ <= 0 || detents == 0) return;
  if (!ring()) {
    choose(move_within(chosen_, detents, count_ - 1));
    return;
  }
  /* A batched turn of many detents: the same card, after at most one whole
   * turn of the row, not hundreds. */
  if (detents > count_ || detents < -count_) {
    detents = detents % count_ + (detents > 0 ? count_ : -count_);
  }
  chosen_ = move_round(chosen_, detents, count_);
  target_ += static_cast<float>(detents);
  recentre();
}

void Gallery::choose(int index) {
  if (count_ <= 0) return;
  const int to = clamp_int(index, 0, count_ - 1);
  int by = to - chosen_;
  if (ring()) {
    /* The shorter way round; of two equal ways, the one to the right. */
    by = move_round(0, by, count_);
    if (2 * by > count_) by -= count_;
  }
  chosen_ = to;
  target_ += static_cast<float>(by);
  if (ring()) recentre();
}

void Gallery::recentre() {
  const float turns = floorf(target_ / static_cast<float>(count_)) * static_cast<float>(count_);
  target_ -= turns;
  position_ -= turns;
}

bool Gallery::step(uint32_t dt_ms) {
  if (position_ == target_) return false;
  const float dt = static_cast<float>(capped_step(dt_ms));
  position_ += (target_ - position_) * (1.0f - expf(-dt / kEaseMs));
  if (fabsf(target_ - position_) < kArrived) position_ = target_;
  return true;
}

int Gallery::slots(CardSlot* slots, int width, int height) const {
  if (count_ <= 0 || width <= 0 || height <= 0) return 0;
  const int middle = static_cast<int>(floorf(position_ + 0.5f));
  int n = 0;
  for (int i = middle - kLastStop; i <= middle + kLastStop && n < kGallerySlots; ++i) {
    if (!ring() && (i < 0 || i >= count_)) continue;
    const CardPlace place = place_at(static_cast<float>(i) - position_, width, height);
    if (!(place.opacity > 0.0f)) continue;
    slots[n].card = move_round(0, i, count_);
    slots[n].place = place;
    ++n;
  }
  return n;
}

}  // namespace aura
