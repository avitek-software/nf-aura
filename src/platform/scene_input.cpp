// SPDX-License-Identifier: MPL-2.0
#include "platform/scene_input.hpp"

#include "nbt/app/lifecycle.hpp"
#include "nbt/app/log.hpp"
#include "nbt/app/video.hpp"

#include "core/navigator.hpp"

namespace aura {
namespace {

using nbt::frontend::Binding;
enum Action { kPrevious = 0, kNext, kPush, kBack };

const Binding kControllerKeys[] = {{NBT_CONTROLLER_PUSH, kPush},
                                   {NBT_CONTROLLER_TILT_LEFT, kPrevious},
                                   {NBT_CONTROLLER_TILT_UP, kPrevious},
                                   {NBT_CONTROLLER_TILT_RIGHT, kNext},
                                   {NBT_CONTROLLER_TILT_DOWN, kNext}};
const nbt::frontend::ControllerProfile kController = {
    kControllerKeys,
    sizeof(kControllerKeys) / sizeof(kControllerKeys[0]),
    nbt::frontend::kNoAction,
    nbt::frontend::kNoAction,
    0,
    kBack,
    0};
const Binding kKeys[] = {{nbt::app::kHostKeyLeft, kPrevious}, {nbt::app::kHostKeyUp, kPrevious},
                         {nbt::app::kHostKeyRight, kNext},    {nbt::app::kHostKeyDown, kNext},
                         {nbt::app::kHostKeyReturn, kPush},   {nbt::app::kHostKeyBackspace, kBack}};
const nbt::frontend::KeyboardProfile kKeyboard = {kKeys, sizeof(kKeys) / sizeof(kKeys[0]), 0};
const nbt::frontend::Profiles kProfiles = {{NULL, NULL, NULL, NULL}, &kController, &kKeyboard};

}  // namespace

SceneInput::SceneInput(Navigator& nav) : nav_(nav), mapper_(kProfiles), now_(0) {
  mapper_.set_sink(this);
}

void SceneInput::on_action(const nbt::app::InputAction& action) {
  if (action.type != nbt::app::InputAction::kKeyDown) return;
  switch (action.value) {
    case kPrevious:
      nav_.turn(-1);
      break;
    case kNext:
      nav_.turn(1);
      break;
    case kPush:
      nav_.push();
      break;
    case kBack:
      nav_.back();
      break;
  }
}

void SceneInput::deliver(void* context, const nbt_controller_wire_state& state,
                         const nbt::controller::Event& event) {
  SceneInput* in = static_cast<SceneInput*>(context);
  in->nav_.turn(event.rotation);
  /* The knob is consumed above. Only keys need the SDK's pulse/hold mapper. */
  const nbt::controller::Event keys = {event.pressed, event.released, 0};
  in->mapper_.controller(state, keys, in->now_);
}

void SceneInput::poll(nbt::app::Lifecycle& lifecycle, nbt::app::VideoEgl* window, uint64_t now) {
  now_ = now;
  controller_.poll(lifecycle.controller_fd(), &deliver, this);
  nbt::app::HostEvent event;
  while (window && window->poll_event(&event)) {
    const bool down = event.type == nbt::app::HostEvent::kKeyDown;
    if (event.type == nbt::app::HostEvent::kClose ||
        (down && event.key == nbt::app::kHostKeyEscape)) {
      lifecycle.request_stop();
    } else if (down || event.type == nbt::app::HostEvent::kKeyUp) {
      mapper_.host_key(event.key, down);
    }
  }
  if (mapper_.poll(now) == nbt::frontend::kCommandQuit) {
    nbt::app::log_info("BACK held: closing");
    lifecycle.request_stop();
  }
}

}  // namespace aura
