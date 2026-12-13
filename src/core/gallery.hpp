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

/* A row of `count` cards is a ring, with no ends, from three cards on: with
 * two, the card after the last would also be the one before the first. The
 * navigator and the gallery both follow this one rule. */
inline bool gallery_ring(int count) {
  return count >= 3;
}

/* The most places the row shows at once: nothing is drawn three places from
 * the middle, so three at either side of a row caught between two cards. */
enum { kGallerySlots = 6 };

class Gallery {
 public:
  /* `count` cards, the first one chosen and in the middle. */
  explicit Gallery(int count);
  /* The knob turned `detents` on the list (clockwise positive): the row
   * slides the way it turned, at most one whole turn round a ring. */
  void turn(int detents);
  /* The card to bring to the middle, when no turn says the way: kept within
   * the cards there are, and on a ring the shorter way round. */
  void choose(int index);
  /* Time passing: the row eases towards the chosen card. True while it moved. */
  bool step(uint32_t dt_ms);
  bool at_rest() const { return position_ == target_; }
  int chosen() const { return chosen_; }
  bool ring() const { return gallery_ring(count_); }
  /* The places to draw in a window of `width` x `height` pixels: up to
   * kGallerySlots in `slots`; their number is returned (0 for a window
   * without size). On a ring the same card may be in two of them. */
  int slots(CardSlot* slots, int width, int height) const;

 private:
  /* A whole turn back on both, so the numbers stay small and a float can
   * ease the last bit of the way however long the knob turns one way. */
  void recentre();

  int count_, chosen_;
  /* In cards along the row: 1.2 is a fifth of the way from the second card
   * to the third. On a ring the target is kept within one turn. */
  float position_, target_;
};

}  // namespace aura

#endif /* AURA_CORE_GALLERY_HPP */
