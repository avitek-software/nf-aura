// SPDX-License-Identifier: MPL-2.0
/* Aura: calm animated scenes for the head unit's screen, on the NBT App SDK.
 * A welcome, a horizontal list of scenes, then the scene. Spectrum draws
 * bars; Fireplace a fire and Waterfall falling water, each with its optional
 * sound. The scene draws with OpenGL
 * ES 2; the panels over it are LVGL widgets (ui/) that gl/display_gl.cpp
 * blends on top. Turn chooses, push opens; in a scene, turn chooses between
 * the back arrow, the scene's action and (in Spectrum) its colours. BACK
 * goes back and a long BACK hold quits. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <GLES2/gl2.h>

#include "lvgl.h"
#include "nbt/app/clock.hpp"
#include "nbt/app/lifecycle.hpp"
#include "nbt/app/log.hpp"
#include "nbt/app/video.hpp"

#include "core/audio_source.hpp"
#include "core/navigator.hpp"
#include "core/quality.hpp"
#include "core/theme.hpp"
#include "gl/backdrop.hpp"
#include "gl/display_gl.hpp"
#include "gl/film_load.hpp"
#include "platform/colour_preference.hpp"
#include "platform/frame_timing.hpp"
#include "platform/scene_input.hpp"
#include "platform/scene_sound.hpp"
#include "scenes/fireplace/fire.hpp"
#include "scenes/fireplace/fire_gl.hpp"
#include "scenes/fireplace/preview.hpp"
#include "scenes/spectrum/bars.hpp"
#include "scenes/spectrum/bars_gl.hpp"
#include "scenes/spectrum/preview.hpp"
#include "scenes/waterfall/water.hpp"
#include "scenes/waterfall/water_gl.hpp"
#include "ui/ui.hpp"

namespace {

/* The panel's size, for a health check: it has no window. */
const int kPanelWidth = 1280, kPanelHeight = 480;

/* --- The settings: their keys and choices are release/package.args's, and
 * tests/test_aura.py holds the two together. --- */
const char kFrameRate[] = "frame_rate"; /* 30, the default, or 60 */
const char kShowFps[] = "show_fps";     /* off or on */
const char kDebugLog[] = "debug_log";   /* off or on */

struct Config {
  bool sixty; /* frames a second: sixty, else thirty */
  bool show_fps;
  bool debug_log;
};

/* A value the package does not list counts as the setting's default. */
Config read_config(const nbt::app::Settings& settings) {
  Config config;
  config.sixty = !strcmp(settings.get(kFrameRate, "30"), "60");
  config.show_fps = !strcmp(settings.get(kShowFps, "off"), "on");
  config.debug_log = !strcmp(settings.get(kDebugLog, "off"), "on");
  return config;
}

uint32_t period_ms(const Config& config) {
  return aura::frame_period_ms(config.sixty);
}

/* The settings as the app took them, in the package's own words. */
void log_settings(const char* what, const Config& config) {
  nbt::app::log_info("%s: %s=%s %s=%s %s=%s", what, kFrameRate, config.sixty ? "60" : "30",
                     kShowFps, config.show_fps ? "on" : "off", kDebugLog,
                     config.debug_log ? "on" : "off");
}

uint32_t tick_ms() {
  return static_cast<uint32_t>(nbt::app::monotonic_ms());
}

const char* mic_name(aura::AudioSource::MicState state) {
  switch (state) {
    case aura::AudioSource::kMicOn:
      return "on";
    case aura::AudioSource::kMicOff:
      return "off";
    case aura::AudioSource::kMicUnavailable:
      break;
  }
  return "unavailable";
}

void log_screen(const aura::Navigator& nav) {
  switch (nav.screen()) {
    case aura::Navigator::kWelcome:
      nbt::app::log_info("screen: welcome");
      break;
    case aura::Navigator::kList:
      nbt::app::log_info("screen: list");
      break;
    case aura::Navigator::kScene:
      nbt::app::log_info("screen: scene %s", aura::scene_info(nav.selected()).name);
      break;
  }
}

void log_colour(const aura::SpectrumColour& colour) {
  const char* mode = colour.mode() == aura::SpectrumColour::kManual    ? "manual"
                     : colour.mode() == aura::SpectrumColour::kAmbient ? "ambient"
                                                                       : "default";
  nbt::app::log_info("spectrum colour: %s #%06x", mode, static_cast<unsigned>(colour.active_rgb()));
}

/* The sound of a scene that has one, else kNone. */
aura::SceneSound::Id sound_of(int scene) {
  return scene == aura::kSceneFireplace   ? aura::SceneSound::kCrackle
         : scene == aura::kSceneWaterfall ? aura::SceneSound::kRush
                                          : aura::SceneSound::kNone;
}

aura::UiState panel_state(const aura::Navigator& nav, const aura::AudioSource& source,
                          const aura::SceneSound& sound, const Config& config, unsigned fps) {
  const aura::SpectrumColour& colour = nav.colours();
  const aura::SceneInfo& info = aura::scene_info(nav.selected());
  const bool reachable =
      info.has_mic ? source.mic_state() != aura::AudioSource::kMicUnavailable : sound.available();
  unsigned openable = 0, withdrawn = 0;
  for (int i = 0; i < aura::kSceneCount; ++i) {
    openable |= nav.can_open(i) ? 1u << i : 0u;
    withdrawn |= nav.withdrawn(i) ? 1u << i : 0u;
  }
  const aura::UiState state = {nav.screen(),
                               nav.selected(),
                               openable,
                               withdrawn,
                               nav.panel_visible(),
                               nav.panel_focus(),
                               source.mic_state(),
                               sound.wanted(sound_of(nav.selected())),
                               reachable,
                               config.show_fps,
                               fps,
                               nav.colour_open(),
                               nav.colour_editing(),
                               colour.available(),
                               nav.colour_focus(),
                               colour.mode(),
                               colour.hue(),
                               colour.active_rgb()};
  return state;
}

/* The status line NBT Manager and the phone show: at most 24 characters. */
void status_line(const aura::Navigator& nav, const aura::AudioSource& source, char* out,
                 size_t size) {
  if (nav.screen() == aura::Navigator::kScene) {
    const aura::SceneInfo& info = aura::scene_info(nav.selected());
    if (info.has_mic) {
      snprintf(out, size, "%s (%s)", info.name,
               source.active() == aura::AudioSource::kMic ? "mic" : "demo");
    } else {
      snprintf(out, size, "%s", info.name);
    }
  } else {
    snprintf(out, size, "Scenes");
  }
}

/* A card's preview box in window coordinates (-1 to 1, y up). */
bool preview_box_ndc(const aura::Ui& ui, int scene, int width, int height, float* x0, float* y0,
                     float* x1, float* y1) {
  int left = 0, top = 0, right = 0, bottom = 0;
  if (!ui.preview_box(scene, &left, &top, &right, &bottom)) return false;
  const float w = static_cast<float>(width), h = static_cast<float>(height);
  *x0 = static_cast<float>(left) / w * 2.0f - 1.0f;
  *y0 = 1.0f - static_cast<float>(bottom) / h * 2.0f;
  *x1 = static_cast<float>(right) / w * 2.0f - 1.0f;
  *y1 = 1.0f - static_cast<float>(top) / h * 2.0f;
  return true;
}

bool preview_row_of(const aura::Ui& ui, int width, int height, aura::BarLayout* row) {
  float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
  if (!preview_box_ndc(ui, aura::kSceneSpectrum, width, height, &x0, &y0, &x1, &y1)) return false;
  *row = aura::box_layout(aura::kPreviewBars, x0, y0, x1, y1);
  return true;
}

void clear_to(uint32_t colour) {
  glClearColor(static_cast<float>((colour >> 16) & 0xff) / 255.0f,
               static_cast<float>((colour >> 8) & 0xff) / 255.0f,
               static_cast<float>(colour & 0xff) / 255.0f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
}

/* What draws, and what a frame is drawn from. */
struct Stage {
  aura::Backdrop* backdrop;
  aura::BarsGl* spectrum;
  aura::FireGl* fireplace;
  aura::WaterGl* waterfall;
  aura::DisplayGl* display;
  int width, height;
  uint32_t background;
};

struct Picture {
  aura::Navigator::Screen screen;
  int scene;
  uint32_t spectrum_colour;
  const aura::Bars* bars;
  const aura::Fire* fire;
  aura::Quality::Level quality; /* reflections only at full quality */
  const aura::Preview* spectrum_preview;
  const aura::BarLayout* spectrum_row;
  const aura::FireplacePreview* fire_preview;
  float fire_x0, fire_y0, fire_x1, fire_y1;
  const aura::FilmClock* water;
  const aura::FilmPreview* water_preview;
  float water_x0, water_y0, water_x1, water_y1;
};

/* One frame, back to front: the ground, the scene, the panels, and on the
 * list each made scene's preview over its card. */
void draw(const Stage& stage, const Picture& picture) {
  glViewport(0, 0, stage.width, stage.height);
  /* A film covers the window, or stands on black where it does not. */
  const bool film =
      picture.screen == aura::Navigator::kScene &&
      (picture.scene == aura::kSceneFireplace || picture.scene == aura::kSceneWaterfall);
  const bool reflections = picture.quality == aura::Quality::kFull;
  clear_to(film ? 0x030304u : stage.background);
  if (!film && picture.screen != aura::Navigator::kWelcome) stage.backdrop->draw();
  if (picture.screen == aura::Navigator::kScene) {
    if (picture.scene == aura::kSceneSpectrum) {
      stage.spectrum->draw(*picture.bars, reflections, picture.spectrum_colour);
    } else if (picture.scene == aura::kSceneFireplace) {
      stage.fireplace->draw(*picture.fire, picture.quality);
    } else if (picture.scene == aura::kSceneWaterfall) {
      stage.waterfall->draw(picture.water->frame(), picture.quality);
    }
  }
  stage.display->draw(stage.width, stage.height);
  if (picture.screen == aura::Navigator::kList) {
    if (picture.spectrum_preview) {
      stage.spectrum->draw_row(picture.spectrum_preview->heights(),
                               picture.spectrum_preview->peaks(), *picture.spectrum_row,
                               reflections, picture.spectrum_colour);
    }
    if (picture.fire_preview) {
      stage.fireplace->draw_preview(picture.fire_preview->fire(), picture.fire_x0, picture.fire_y0,
                                    picture.fire_x1, picture.fire_y1);
    }
    if (picture.water_preview) {
      stage.waterfall->draw_preview(picture.water_preview->frame(), picture.water_x0,
                                    picture.water_y0, picture.water_x1, picture.water_y1);
    }
  }
}

/* A push on the scene's action: the microphone, or the scene's own sound. */
void take_action(const aura::Navigator& nav, aura::AudioSource* source, aura::SceneSound* sound) {
  const aura::SceneInfo& info = aura::scene_info(nav.selected());
  if (info.has_mic) {
    source->set_mic_wanted(!source->mic_wanted());
    nbt::app::log_info("microphone: asked %s, %s", source->mic_wanted() ? "on" : "off",
                       mic_name(source->mic_state()));
  } else if (info.has_sound) {
    const aura::SceneSound::Id own = sound_of(nav.selected());
    sound->set_wanted(own, !sound->wanted(own));
  }
}

}  // namespace

int main(int argc, char** argv) {
  /* 1. The bridge: NBT Manager's descriptors, the launch mode, the settings. */
  nbt::app::log_init("aura");
  nbt::app::Lifecycle lifecycle;
  const int started = lifecycle.init(argc, argv);
  if (started != 0) return started;
  nbt::app::log_install_crash_handlers();
  Config config = read_config(lifecycle.settings());
  nbt::app::log_set_debug(config.debug_log);
  const aura::Theme& theme = aura::theme_named(getenv("NBT_THEME"));

  /* 2. The window, on a user launch only: a health check (after an install
   * or an update) has no screen and no input. */
  nbt::app::log_stage("window");
  nbt::app::VideoEgl video;
  const bool user = lifecycle.is_user_mode();
  if (user) {
    const nbt::app::VideoConfig window = {"Aura", kPanelWidth, kPanelHeight};
    if (!video.init(lifecycle.surface_id(), &window)) {
      nbt::app::log_info("no window: the car will not show it");
      return 1;
    }
    const GLubyte* renderer = glGetString(GL_RENDERER);
    nbt::app::log_info("gl: %s", renderer ? reinterpret_cast<const char*>(renderer) : "unknown");
  }
  const int width = user ? video.window_width() : kPanelWidth;
  const int height = user ? video.window_height() : kPanelHeight;

  /* 3. LVGL, the panels, the shaders and pictures, and one frame: also in a
   * health check (off screen, without what needs a window), so the check
   * covers them; then ready, within 5 seconds of the start. */
  nbt::app::log_stage("screens");
  aura::install_lvgl_log();
  lv_init();
  lv_tick_set_cb(&tick_ms);
  aura::DisplayGl display;
  aura::Ui ui;
  aura::BarsGl spectrum;
  aura::FireGl fireplace;
  aura::WaterGl waterfall;
  aura::Backdrop backdrop;
  aura::SceneSound sound;
  if (!display.init(width, height, user) || !ui.init(width, height, theme) ||
      (user && (!spectrum.init() || !backdrop.init(width, height)))) {
    nbt::app::log_info("the screens could not be built (%dx%d)", width, height);
    return 1;
  }
  if (user) sound.init(); /* false without a device: the scenes still run */
  const Stage stage = {&backdrop, &spectrum, &fireplace, &waterfall,
                       &display,  width,     height,     theme.background};
  aura::Preview spectrum_preview;
  aura::FireplacePreview fire_preview;
  aura::FilmPreview water_preview(aura::kWaterfallFilm);
  aura::BarLayout spectrum_row = aura::scene_layout();
  const bool has_spectrum_preview = preview_row_of(ui, width, height, &spectrum_row);
  float fire_x0 = 0, fire_y0 = 0, fire_x1 = 0, fire_y1 = 0;
  const bool has_fire_preview = preview_box_ndc(ui, aura::kSceneFireplace, width, height, &fire_x0,
                                                &fire_y0, &fire_x1, &fire_y1);
  float water_x0 = 0, water_y0 = 0, water_x1 = 0, water_y1 = 0;
  const bool has_water_preview = preview_box_ndc(ui, aura::kSceneWaterfall, width, height,
                                                 &water_x0, &water_y0, &water_x1, &water_y1);
  aura::Navigator nav;
  aura::FilmLoad fire_load = {&fireplace.film(), aura::kSceneFireplace, "fireplace", false};
  aura::FilmLoad water_load = {&waterfall.film(), aura::kSceneWaterfall, "waterfall", false};
  aura::begin_load(&fire_load, user && fireplace.init(width, height), user, &nav);
  aura::begin_load(&water_load, user && waterfall.init(width, height), user, &nav);
  aura::ColourPreference preference;
  if (user) preference.load(lifecycle.data_dir(), &nav.colours());
  /* A different evening each start; the logic itself is fixed by its seed. */
  const uint32_t seed = static_cast<uint32_t>(nbt::app::monotonic_ms()) | 1u;
  aura::AudioSource source(seed);
  aura::Bars bars;
  aura::Fire fire(seed ^ 0x9E3779B9u);
  aura::FilmClock water(aura::kWaterfallFilm);
  uint32_t budget_ms = aura::late_after_ms(period_ms(config));
  aura::Quality quality(budget_ms);
  aura::FrameTiming timing(budget_ms);
  aura::UiState state = panel_state(nav, source, sound, config, 0);
  Picture picture = {nav.screen(),
                     nav.selected(),
                     state.colour_rgb,
                     &bars,
                     &fire,
                     quality.level(),
                     has_spectrum_preview ? &spectrum_preview : NULL,
                     &spectrum_row,
                     has_fire_preview ? &fire_preview : NULL,
                     fire_x0,
                     fire_y0,
                     fire_x1,
                     fire_y1,
                     &water,
                     has_water_preview ? &water_preview : NULL,
                     water_x0,
                     water_y0,
                     water_x1,
                     water_y1};
  ui.show(state);
  lv_refr_now(NULL);
  if (display.take_frame() && user) {
    draw(stage, picture);
    video.swap();
  }
  nbt::app::log_info("ready, %dx%d, caps %s", width, height, lifecycle.bridge_caps());
  nbt::app::log_info("theme %s, microphone %s", theme.name, mic_name(source.mic_state()));
  log_settings("settings", config);
  if (user) log_colour(nav.colours());
  log_screen(nav);
  if (!lifecycle.send_ready()) return 1;
  nbt::app::log_stage("running");

  /* 4. The loop, once per frame: input, the way through the screens, the
   * signal and the bars, the heartbeat with the status line and the settings,
   * then a frame when something on it changed. */
  aura::SceneInput inputs(nav);
  aura::Levels levels;
  uint64_t last = nbt::app::monotonic_ms();
  uint64_t fps_since = last;
  unsigned fps_frames = 0, fps_loops = 0, fps_shown = 0;
  uint32_t frame_number = 0;
  bool frame_owed = false; /* something moved and its frame is not drawn yet */
  while (!lifecycle.stopping()) {
    const uint64_t now = nbt::app::monotonic_ms();
    const uint32_t dt = static_cast<uint32_t>(now - last);
    last = now;
    const aura::Navigator::Screen screen_before = nav.screen();
    const aura::SpectrumColour::Mode saved_mode = nav.colours().committed_mode();
    const int saved_hue = nav.colours().committed_hue();
    if (!aura::load_more(&fire_load, &nav)) aura::load_more(&water_load, &nav);
    inputs.poll(lifecycle, user ? &video : NULL, now);
    if (nav.colours().committed_mode() != saved_mode ||
        nav.colours().committed_hue() != saved_hue) {
      log_colour(nav.colours());
      if (user) preference.save_if_changed(nav.colours());
    }
    nav.step(dt);
    if (nav.take_action()) take_action(nav, &source, &sound);
    if (nav.take_refused()) {
      const aura::SceneInfo& info = aura::scene_info(nav.selected());
      nbt::app::log_info("%s: %s", info.name,
                         !info.available                 ? "not made yet"
                         : nav.withdrawn(nav.selected()) ? "withdrawn"
                                                         : "not ready");
    }
    if (nav.screen() != screen_before) log_screen(nav);
    const bool in_scene = nav.screen() == aura::Navigator::kScene;
    /* What is reported of a scene's frames is counted from its first one. */
    if (in_scene && screen_before != aura::Navigator::kScene) timing.restart();
    const bool on_list = nav.screen() == aura::Navigator::kList;
    if (in_scene && nav.selected() == aura::kSceneSpectrum) {
      source.step(dt, &levels);
      bars.step(levels, dt);
    } else if (in_scene && nav.selected() == aura::kSceneFireplace) {
      fire.step(dt);
    } else if (in_scene && nav.selected() == aura::kSceneWaterfall) {
      water.step(dt);
    }
    sound.set_active(in_scene ? sound_of(nav.selected()) : aura::SceneSound::kNone);
    /* On the list, the chosen card's preview moves; left, it settles. */
    const bool spectrum_moved = on_list && has_spectrum_preview &&
                                spectrum_preview.step(dt, nav.selected() == aura::kSceneSpectrum);
    const bool fire_moved = on_list && has_fire_preview &&
                            fire_preview.step(dt, nav.selected() == aura::kSceneFireplace);
    const bool water_moved = on_list && has_water_preview &&
                             water_preview.step(dt, nav.selected() == aura::kSceneWaterfall);
    const bool preview_moved = spectrum_moved || fire_moved || water_moved;

    char status[32];
    status_line(nav, source, status, sizeof(status));
    bool changed = false;
    lifecycle.tick(now, status, &changed);
    if (changed) {
      config = read_config(lifecycle.settings());
      nbt::app::log_set_debug(config.debug_log);
      /* Only a new frame rate starts the windows over: another setting
       * changed leaves what is being measured alone. */
      if (aura::late_after_ms(period_ms(config)) != budget_ms) {
        budget_ms = aura::late_after_ms(period_ms(config));
        quality.set_budget(budget_ms);
        timing.set_budget(budget_ms);
      }
      log_settings("settings changed", config);
    }
    (void)lifecycle.consume_show_requested(); /* always on screen: nothing to bring forward */

    state = panel_state(nav, source, sound, config, state.fps);
    /* The panels change in the frame the scene under them does: LVGL's own
     * refresh would come up to a period later, and a frame in between would
     * show the new scene under the old panels. */
    const uint64_t drawing = aura::FrameTiming::now_us();
    if (ui.show(state)) lv_refr_now(NULL);
    lv_timer_handler();
    const bool panels_drew = display.take_frame();

    /* A scene moves every frame, and so does the list while a preview moves;
     * otherwise a frame is drawn only when the panels change, and the frame
     * before stays on screen until then. At half rate a frame that is owed
     * waits for the next one drawn. */
    ++frame_number;
    ++fps_loops;
    frame_owed = frame_owed || in_scene || preview_moved;
    if (user && (panels_drew || (frame_owed && quality.draws(frame_number)))) {
      picture.screen = nav.screen();
      picture.scene = nav.selected();
      picture.spectrum_colour = state.colour_rgb;
      picture.quality = quality.level();
      draw(stage, picture);
      const uint64_t drawn = aura::FrameTiming::now_us();
      video.swap();
      const uint64_t shown = aura::FrameTiming::now_us();
      ++fps_shown;
      /* Counted: the frames drawn because something moved. One drawn only
       * for the panels (the counter's own label, say) is not movement. */
      if (frame_owed) ++fps_frames;
      frame_owed = false;
      if (in_scene) {
        timing.frame(drawing, drawn, shown);
        if (quality.frame(static_cast<uint32_t>((shown - drawing) / 1000u))) {
          nbt::app::log_info("frames run late: quality %d of %d", static_cast<int>(quality.level()),
                             aura::Quality::kLevels - 1);
        }
      }
    }
    if (now - fps_since >= 1000) {
      /* Moved: frames drawn because something moved. Shown: every frame put
       * on screen, whatever for; at rest both are 0. */
      nbt::app::log_debug("frames in the last second: %u of %u loops, %u shown", fps_frames,
                          fps_loops, fps_shown);
      state.fps = fps_frames;
      fps_frames = fps_loops = fps_shown = 0;
      fps_since = now;
    }
    const uint64_t spent = nbt::app::monotonic_ms() - now;
    const uint32_t period = period_ms(config);
    usleep(static_cast<useconds_t>((spent < period ? period - spent : 1) * 1000));
  }

  /* 5. A clean end: status 0 when asked to stop. */
  nbt::app::log_stage("closing");
  sound.shutdown();
  preference.finish();
  waterfall.shutdown();
  fireplace.shutdown();
  spectrum.shutdown();
  backdrop.shutdown();
  display.shutdown();
  lv_deinit();
  video.shutdown();
  lifecycle.close_fds();
  return 0;
}
