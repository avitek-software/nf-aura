// SPDX-License-Identifier: MPL-2.0
/* Aura: calm animated scenes for the head unit's screen, on the NBT App SDK.
 * A welcome, a horizontal list of scenes, then the scene: the first is a
 * spectrum of bars. The scene draws with OpenGL ES 2 (scenes/spectrum/); the
 * panels over it are LVGL widgets (ui/) that gl/display_gl.cpp blends on
 * top. Turn chooses, push opens; in a scene, turn chooses between the back
 * arrow and the microphone and push does it. BACK goes back and a long BACK
 * hold quits. */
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
#include "nbt/controller/input.hpp"
#include "nbt/frontend/pad_profiles.hpp"

#include "core/audio_source.hpp"
#include "core/navigator.hpp"
#include "core/quality.hpp"
#include "core/theme.hpp"
#include "gl/backdrop.hpp"
#include "gl/display_gl.hpp"
#include "platform/frame_timing.hpp"
#include "scenes/spectrum/bars.hpp"
#include "scenes/spectrum/bars_gl.hpp"
#include "scenes/spectrum/preview.hpp"
#include "ui/ui.hpp"

namespace {

using nbt::frontend::Binding;
using nbt::frontend::PadMapper;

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

/* --- Controls: the knob and the tilts turn, a push pushes, a BACK tap goes
 * back; the desktop's arrows, Return and Backspace do the same. --- */
enum Action { kActionPrevious = 0, kActionNext, kActionPush, kActionBack };

const Binding kControllerKeys[] = {{NBT_CONTROLLER_PUSH, kActionPush},
                                   {NBT_CONTROLLER_TILT_LEFT, kActionPrevious},
                                   {NBT_CONTROLLER_TILT_UP, kActionPrevious},
                                   {NBT_CONTROLLER_TILT_RIGHT, kActionNext},
                                   {NBT_CONTROLLER_TILT_DOWN, kActionNext}};
/* The knob's detents come one by one from the event (on_controller), so the
 * profile binds no pulse to them. */
const nbt::frontend::ControllerProfile kController = {
    kControllerKeys,
    sizeof(kControllerKeys) / sizeof(kControllerKeys[0]),
    nbt::frontend::kNoAction,
    nbt::frontend::kNoAction,
    0,
    kActionBack,
    0};

const Binding kKeys[] = {
    {nbt::app::kHostKeyLeft, kActionPrevious}, {nbt::app::kHostKeyUp, kActionPrevious},
    {nbt::app::kHostKeyRight, kActionNext},    {nbt::app::kHostKeyDown, kActionNext},
    {nbt::app::kHostKeyReturn, kActionPush},   {nbt::app::kHostKeyBackspace, kActionBack}};
const nbt::frontend::KeyboardProfile kKeyboard = {kKeys, sizeof(kKeys) / sizeof(kKeys[0]), 0};

const nbt::frontend::Profiles kProfiles = {{NULL, NULL, NULL, NULL}, &kController, &kKeyboard};

/* What the driver did since the last frame. */
class Presses : public nbt::app::InputSink {
 public:
  Presses() : turned_(0), pushes_(0), backs_(0) {}
  void on_action(const nbt::app::InputAction& action) {
    if (action.type != nbt::app::InputAction::kKeyDown) return;
    if (action.value == kActionPrevious) --turned_;
    if (action.value == kActionNext) ++turned_;
    if (action.value == kActionPush) ++pushes_;
    if (action.value == kActionBack) ++backs_;
  }
  void add_turn(int detents) { turned_ += detents; }
  void apply(aura::Navigator* nav) {
    if (turned_) nav->turn(turned_);
    for (; pushes_ > 0; --pushes_) nav->push();
    for (; backs_ > 0; --backs_) nav->back();
    turned_ = 0;
  }

 private:
  int turned_, pushes_, backs_;
};

struct Inputs {
  PadMapper* mapper;
  Presses* presses;
  uint64_t now;
};

void on_controller(void* context, const nbt_controller_wire_state& state,
                   const nbt::controller::Event& event) {
  Inputs* in = static_cast<Inputs*>(context);
  in->presses->add_turn(event.rotation);
  in->mapper->controller(state, event, in->now);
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

/* The status line NBT Manager and the phone show: at most 24 characters. */
void status_line(const aura::Navigator& nav, const aura::AudioSource& source, char* out,
                 size_t size) {
  if (nav.screen() == aura::Navigator::kScene) {
    snprintf(out, size, "%s (%s)", aura::scene_info(nav.selected()).name,
             source.active() == aura::AudioSource::kMic ? "mic" : "demo");
  } else {
    snprintf(out, size, "Scenes");
  }
}

/* The desktop build's window: its keys are the controller's, Escape and the
 * close button stop the app. */
void poll_window(nbt::app::VideoEgl* video, PadMapper* mapper, nbt::app::Lifecycle* lifecycle) {
  nbt::app::HostEvent event;
  while (video->poll_event(&event)) {
    const bool key =
        event.type == nbt::app::HostEvent::kKeyDown || event.type == nbt::app::HostEvent::kKeyUp;
    if (event.type == nbt::app::HostEvent::kClose ||
        (event.type == nbt::app::HostEvent::kKeyDown && event.key == nbt::app::kHostKeyEscape)) {
      lifecycle->request_stop();
    } else if (key) {
      mapper->host_key(event.key, event.type == nbt::app::HostEvent::kKeyDown);
    }
  }
}

/* Where the spectrum's card leaves room for its three bars, in the window's
 * own coordinates (-1 to 1, y up). False when the card has no such room. */
bool preview_row_of(const aura::Ui& ui, int width, int height, aura::BarLayout* row) {
  int left = 0, top = 0, right = 0, bottom = 0;
  if (!ui.preview_box(aura::kSceneSpectrum, &left, &top, &right, &bottom)) return false;
  const float w = static_cast<float>(width), h = static_cast<float>(height);
  *row = aura::box_layout(aura::kPreviewBars, static_cast<float>(left) / w * 2.0f - 1.0f,
                          1.0f - static_cast<float>(bottom) / h * 2.0f,
                          static_cast<float>(right) / w * 2.0f - 1.0f,
                          1.0f - static_cast<float>(top) / h * 2.0f);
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
  aura::DisplayGl* display;
  int width, height;
  uint32_t background;
};

struct Picture {
  aura::Navigator::Screen screen;
  const aura::Bars* bars;
  bool reflections;
  const aura::Preview* preview; /* NULL: the list has none */
  const aura::BarLayout* preview_row;
};

/* One frame, back to front: the ground, the scene, the panels, and on the
 * list the card's preview over its card. The welcome stands on the dark
 * ground; the list and the scenes on the backdrop. */
void draw(const Stage& stage, const Picture& picture) {
  glViewport(0, 0, stage.width, stage.height);
  clear_to(stage.background);
  if (picture.screen != aura::Navigator::kWelcome) stage.backdrop->draw();
  if (picture.screen == aura::Navigator::kScene) {
    stage.spectrum->draw(*picture.bars, picture.reflections);
  }
  stage.display->draw(stage.width, stage.height);
  if (picture.screen == aura::Navigator::kList && picture.preview) {
    stage.spectrum->draw_row(picture.preview->heights(), picture.preview->peaks(),
                             *picture.preview_row, picture.reflections);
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
  aura::Backdrop backdrop;
  if (!display.init(width, height, user) || !ui.init(width, height, theme) ||
      (user && (!spectrum.init() || !backdrop.init(width, height)))) {
    nbt::app::log_info("the screens could not be built (%dx%d)", width, height);
    return 1;
  }
  const Stage stage = {&backdrop, &spectrum, &display, width, height, theme.background};
  aura::Preview preview;
  aura::BarLayout preview_row = aura::scene_layout();
  const bool has_preview = preview_row_of(ui, width, height, &preview_row);
  aura::Navigator nav;
  /* A different evening each start; the logic itself is fixed by its seed. */
  aura::AudioSource source(static_cast<uint32_t>(nbt::app::monotonic_ms()) | 1u);
  aura::Bars bars;
  uint32_t budget_ms = aura::late_after_ms(period_ms(config));
  aura::Quality quality(budget_ms);
  aura::FrameTiming timing(budget_ms);
  aura::UiState state = {nav.screen(),       nav.selected(),  false, nav.panel_focus(),
                         source.mic_state(), config.show_fps, 0};
  Picture picture = {nav.screen(), &bars, true, has_preview ? &preview : NULL, &preview_row};
  ui.show(state);
  lv_refr_now(NULL);
  if (display.take_frame() && user) {
    draw(stage, picture);
    video.swap();
  }
  nbt::app::log_info("ready, %dx%d, caps %s", width, height, lifecycle.bridge_caps());
  nbt::app::log_info("theme %s, microphone %s", theme.name, mic_name(source.mic_state()));
  log_settings("settings", config);
  log_screen(nav);
  if (!lifecycle.send_ready()) return 1;
  nbt::app::log_stage("running");

  /* 4. The loop, once per frame: input, the way through the screens, the
   * signal and the bars, the heartbeat with the status line and the settings,
   * then a frame when something on it changed. */
  PadMapper mapper(kProfiles);
  Presses presses;
  mapper.set_sink(&presses);
  nbt::controller::Input controller;
  Inputs inputs = {&mapper, &presses, 0};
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
    inputs.now = now;
    if (lifecycle.controller_fd() >= 0) {
      controller.poll(lifecycle.controller_fd(), &on_controller, &inputs);
    }
    if (user) poll_window(&video, &mapper, &lifecycle);
    if (mapper.poll(now) == nbt::frontend::kCommandQuit) {
      nbt::app::log_info("BACK held: closing");
      lifecycle.request_stop();
    }

    const aura::Navigator::Screen screen_before = nav.screen();
    presses.apply(&nav);
    nav.step(dt);
    if (nav.take_mic_toggle()) {
      source.set_mic_wanted(!source.mic_wanted());
      nbt::app::log_info("microphone: asked %s, %s", source.mic_wanted() ? "on" : "off",
                         mic_name(source.mic_state()));
    }
    if (nav.take_refused()) {
      nbt::app::log_info("%s: not made yet", aura::scene_info(nav.selected()).name);
    }
    if (nav.screen() != screen_before) log_screen(nav);
    const bool in_scene = nav.screen() == aura::Navigator::kScene;
    /* What is reported of a scene's frames is counted from its first one. */
    if (in_scene && screen_before != aura::Navigator::kScene) timing.restart();
    const bool on_list = nav.screen() == aura::Navigator::kList;
    if (in_scene) {
      source.step(dt, &levels);
      bars.step(levels, dt);
    }
    /* On the list, the chosen card's preview moves; left, it settles. Its
     * step says whether there is a new picture of it to draw. */
    const bool preview_moved =
        on_list && has_preview && preview.step(dt, nav.selected() == aura::kSceneSpectrum);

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

    state.screen = nav.screen();
    state.selected = nav.selected();
    state.panel = nav.panel_visible();
    state.focus = nav.panel_focus();
    state.mic = source.mic_state();
    state.show_fps = config.show_fps;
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
      picture.reflections = quality.level() == aura::Quality::kFull;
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
  spectrum.shutdown();
  backdrop.shutdown();
  display.shutdown();
  lv_deinit();
  video.shutdown();
  lifecycle.close_fds();
  return 0;
}
