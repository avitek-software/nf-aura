// SPDX-License-Identifier: MPL-2.0
/* The list of scenes as a gallery: the chosen card stands large in the
 * middle of the window, its neighbours smaller and darker at either side,
 * the ones beyond them fading out at the window's edges. Turning the knob
 * moves the row under the middle. With three scenes or more the row is a
 * ring: after the last card comes the first, either way round, so a card can
 * stand in two places at once (leaving at one edge, arriving at the other).
 * Where each card stands at a moment is decided here; gl/card_gl and the
 * scenes draw. */
#ifndef AURA_CORE_GALLERY_HPP
#define AURA_CORE_GALLERY_HPP

#include <stdint.h>

namespace aura {

/* A card at one moment, in the window's pixels from its top left. */
struct CardPlace {
  float x, y;    /* its centre */
  float w, h;    /* its size */
  float veil;    /* 0 to 1: how far it is darkened */
  float opacity; /* 0 to 1; 0 is not drawn at all */
  float chosen;  /* 1 on the chosen card at rest, 0 on the others */
};

/* A place of the row now, and the card that stands in it. */
struct CardSlot {
  int card;
  CardPlace place;
};

/* The most places the row shows at once: nothing is drawn three places from
 * the middle, so three at either side of a row caught between two cards. */
enum { kGallerySlots = 6 };

class Gallery {
 public:
  /* `count` cards, the first one chosen and in the middle. */
  explicit Gallery(int count);
  /* The card to bring to the middle; kept within the cards there are. On a
   * ring the row takes the shorter way round to it. */
  void choose(int index);
  /* Time passing: the row eases towards the chosen card. True while it moved. */
  bool step(uint32_t dt_ms);
  bool at_rest() const { return position_ == target_; }
  int chosen() const { return chosen_; }
  /* True when the row has no ends: three cards or more. */
  bool ring() const { return count_ >= 3; }
  /* The places to draw in a window of `width` x `height` pixels: up to
   * kGallerySlots in `slots`; their number is returned (0 for a window
   * without size). On a ring the same card may be in two of them. */
  int slots(CardSlot* slots, int width, int height) const;

 private:
  int count_, chosen_;
  /* In cards along the row, never wrapped: 3.2 on a ring of three is a fifth
   * of the way from the first card to the second. Whole numbers stay exact
   * in a float for sixteen million places, more turns than a knob lives. */
  float position_, target_;
};

}  // namespace aura

#endif /* AURA_CORE_GALLERY_HPP */
