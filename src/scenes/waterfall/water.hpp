// SPDX-License-Identifier: MPL-2.0
/* The waterfall's film: an 800x300 panorama stored as it is shown, 36
 * exposures at 30 a second (all the recording gives), so at the default
 * frame rate every draw is one whole exposure. A card shows its middle. */
#ifndef AURA_SCENES_WATERFALL_WATER_HPP
#define AURA_SCENES_WATERFALL_WATER_HPP

#include "core/film.hpp"

namespace aura {

const FilmFormat kWaterfallFilm = {800, 300, 0, 0, 480, 30, 36};

}  // namespace aura

#endif /* AURA_SCENES_WATERFALL_WATER_HPP */
