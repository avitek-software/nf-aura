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

#include "core/audio_source.hpp"
#include "gl/backdrop.hpp"
#include "scenes/spectrum/bars.hpp"
#include "gl/display_gl.hpp"
#include "platform/frame_timing.hpp"
#include "lvgl.h"
#include "core/navigator.hpp"
#include "nbt/app/clock.hpp"
#include "nbt/app/lifecycle.hpp"
#include "nbt/app/log.hpp"
#include "nbt/app/video.hpp"
#include "nbt/controller/input.hpp"
#include "nbt/frontend/pad_profiles.hpp"
#include "scenes/spectrum/preview.hpp"
#include "core/quality.hpp"
#include "scenes/spectrum/bars_gl.hpp"
#include "core/theme.hpp"
#include "ui/ui.hpp"

namespace {

using nbt::frontend::Binding;
using nbt::frontend::PadMapper;

/* The panel's size, for a health check: it has no window. */
const int kPanelWidth = 1280, kPanelHeight = 480;

/* --- The settings of release/package.args. --- */
struct Config {
  uint32_t frame_ms; /* 33: thirty frames a second, the default; 16: sixty */
  bool show_fps;
  bool debug_log;
};

/* A value the package does not list counts as the setting's default. */
Config read_config(const nbt::app::Settings& settings) {
  Config config;
  config.frame_ms = !strcmp(settings.get("frame_rate", "30"), "60") ? 16 : 33;
  config.show_fps = !strcmp(settings.get("show_fps", "off"), "on");
  config.debug_log = !strcmp(settings.get("debug_log", "off"), "on");
  return config;
}

/* A frame is late past one and a half of its periods. */
uint32_t late_after_ms(const Config& config) {
  return config.frame_ms + config.frame_ms / 2;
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
    default:
      return "unavailable";
  }
}

void log_screen(const aura::Navigator& nav) {
  switch (nav.screen()) {
    case aura::Navigator::kWelcome:
      nbt::app::log_info("screen: welcome");
      break;
    case aura::Navigator::kList:
      nbt::app::log_info("screen: list");
      break;
    default:
      nbt::app::log_info("screen: scene %s", aura::scene_info(nav.selected()).name);
  }
}

void clear_to(uint32_t colour) {
  glClearColor(static_cast<float>((colour >> 16) & 0xff) / 255.0f,
               static_cast<float>((colour >> 8) & 0xff) / 255.0f,
               static_cast<float>(colour & 0xff) / 255.0f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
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

  /* 3. LVGL, the panels, the scene's shader and one frame: also in a health
   * check (off screen, without the shader), so the check covers them; then
   * ready, within 5 seconds of the start. */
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
  /* The spectrum's card shows three of its bars: where, in the window's own
   * coordinates (-1 to 1, y up). */
  aura::Preview preview;
  aura::BarLayout preview_row = aura::scene_layout();
  int box_left = 0, box_top = 0, box_right = 0, box_bottom = 0;
  const bool has_preview =
      ui.preview_box(aura::kSceneSpectrum, &box_left, &box_top, &box_right, &box_bottom);
  if (has_preview) {
    const float w = static_cast<float>(width), h = static_cast<float>(height);
    preview_row =
        aura::box_layout(aura::kPreviewBars, static_cast<float>(box_left) / w * 2.0f - 1.0f,
                         1.0f - static_cast<float>(box_bottom) / h * 2.0f,
                         static_cast<float>(box_right) / w * 2.0f - 1.0f,
                         1.0f - static_cast<float>(box_top) / h * 2.0f);
  }
  aura::Navigator nav;
  /* A different evening each start; the logic itself is fixed by its seed. */
  aura::AudioSource source(static_cast<uint32_t>(nbt::app::monotonic_ms()) | 1u);
  aura::Bars bars;
  aura::Quality quality(late_after_ms(config));
  aura::FrameTiming timing(late_after_ms(config));
  aura::UiState state = {nav.screen(),       nav.selected(),  false, nav.panel_focus(),
                         source.mic_state(), config.show_fps, 0};
  ui.show(state);
  lv_refr_now(NULL);
  if (display.take_frame() && user) {
    glViewport(0, 0, width, height);
    clear_to(theme.background);
    display.draw(width, height);
    video.swap();
  }
  nbt::app::log_info("ready, %dx%d, caps %s", width, height, lifecycle.bridge_caps());
  nbt::app::log_info("theme %s, %u ms a frame, microphone %s", theme.name, config.frame_ms,
                     mic_name(source.mic_state()));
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
  unsigned fps_frames = 0;
  uint32_t frame_number = 0;
  while (!lifecycle.stopping()) {
    const uint64_t now = nbt::app::monotonic_ms();
    const uint32_t dt = static_cast<uint32_t>(now - last);
    last = now;
    inputs.now = now;
    if (lifecycle.controller_fd() >= 0) {
      controller.poll(lifecycle.controller_fd(), &on_controller, &inputs);
    }
    nbt::app::HostEvent event;
    while (user && video.poll_event(&event)) { /* the desktop build's window */
      if (event.type == nbt::app::HostEvent::kClose ||
          (event.type == nbt::app::HostEvent::kKeyDown && event.key == nbt::app::kHostKeyEscape)) {
        lifecycle.request_stop();
      } else if (event.type == nbt::app::HostEvent::kKeyDown ||
                 event.type == nbt::app::HostEvent::kKeyUp) {
        mapper.host_key(event.key, event.type == nbt::app::HostEvent::kKeyDown);
      }
    }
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
    if (in_scene) {
      source.step(dt, &levels);
      bars.step(levels, dt);
    }
    /* On the list, the chosen card's preview moves; left, it settles. Either
     * way the list has a frame to draw until the preview rests. */
    const bool on_list = nav.screen() == aura::Navigator::kList;
    const bool preview_chosen = on_list && has_preview && nav.selected() == aura::kSceneSpectrum;
    if (on_list) preview.step(dt, preview_chosen);
    const bool moving = in_scene || (on_list && has_preview && !preview.resting());

    char status[32];
    if (in_scene) {
      snprintf(status, sizeof(status), "%s (%s)", aura::scene_info(nav.selected()).name,
               source.active() == aura::AudioSource::kMic ? "mic" : "demo");
    } else {
      snprintf(status, sizeof(status), "Scenes");
    }
    bool changed = false;
    lifecycle.tick(now, status, &changed); /* the status: at most 24 characters */
    if (changed) {
      config = read_config(lifecycle.settings());
      nbt::app::log_set_debug(config.debug_log);
      quality.set_budget(late_after_ms(config));
      nbt::app::log_info("settings changed: %u ms a frame, show fps %s", config.frame_ms,
                         config.show_fps ? "on" : "off");
    }
    (void)lifecycle.consume_show_requested(); /* always on screen: nothing to bring forward */

    state.screen = nav.screen();
    state.selected = nav.selected();
    state.panel = nav.panel_visible();
    state.focus = nav.panel_focus();
    state.mic = source.mic_state();
    state.show_fps = config.show_fps;
    ui.show(state);
    lv_timer_handler();
    const bool panels_drew = display.take_frame();
    /* A scene moves every frame, and so does the list while a preview moves;
     * otherwise a frame is drawn only when the panels change, and the frame
     * before stays on screen until then. */
    ++frame_number;
    if (user && (moving ? quality.draws(frame_number) || panels_drew : panels_drew)) {
      const uint64_t drawing = aura::FrameTiming::now_us();
      glViewport(0, 0, width, height);
      clear_to(theme.background);
      /* The list and the scenes stand on the same backdrop; the welcome is dark. */
      if (nav.screen() != aura::Navigator::kWelcome) backdrop.draw();
      if (in_scene) spectrum.draw(bars, quality.level() == aura::Quality::kFull);
      display.draw(width, height);
      if (on_list && has_preview) {
        spectrum.draw_row(preview.heights(), preview.peaks(), preview_row, true);
      }
      const uint64_t drawn = aura::FrameTiming::now_us();
      video.swap();
      const uint64_t shown = aura::FrameTiming::now_us();
      ++fps_frames;
      if (in_scene) {
        timing.frame(drawing, drawn, shown);
        if (quality.frame(static_cast<uint32_t>((shown - drawing) / 1000u))) {
          nbt::app::log_info("frames run late: quality %d of %d", static_cast<int>(quality.level()),
                             aura::Quality::kLevels - 1);
        }
      }
    }
    if (now - fps_since >= 1000) {
      state.fps = fps_frames;
      fps_frames = 0;
      fps_since = now;
    }
    const uint64_t spent = nbt::app::monotonic_ms() - now;
    usleep(static_cast<useconds_t>((spent < config.frame_ms ? config.frame_ms - spent : 1) * 1000));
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
