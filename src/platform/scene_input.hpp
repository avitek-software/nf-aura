// SPDX-License-Identifier: MPL-2.0
/* Dispatch controller and desktop events in arrival order. A turn after a
 * press belongs to the newly opened control, even within the same frame. */
#ifndef AURA_PLATFORM_SCENE_INPUT_HPP
#define AURA_PLATFORM_SCENE_INPUT_HPP

#include "nbt/controller/input.hpp"
#include "nbt/frontend/pad_profiles.hpp"

namespace nbt {
namespace app {
class Lifecycle;
class VideoEgl;
}  // namespace app
}  // namespace nbt

namespace aura {

class Navigator;

class SceneInput : private nbt::app::InputSink {
 public:
  explicit SceneInput(Navigator& nav);
  void poll(nbt::app::Lifecycle& lifecycle, nbt::app::VideoEgl* window, uint64_t now);

 private:
  SceneInput(const SceneInput&);
  SceneInput& operator=(const SceneInput&);
  void on_action(const nbt::app::InputAction& action);
  static void deliver(void* context, const nbt_controller_wire_state& state,
                      const nbt::controller::Event& event);

  Navigator& nav_;
  nbt::frontend::PadMapper mapper_;
  nbt::controller::Input controller_;
  uint64_t now_;
};

}  // namespace aura

#endif /* AURA_PLATFORM_SCENE_INPUT_HPP */
