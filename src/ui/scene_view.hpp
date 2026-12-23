#pragma once
#include <ftxui/dom/elements.hpp>

#include "core/scene.hpp"

namespace algoviz {

// A picture fitted into width x height cells, in the middle of them. Panels sit side by side when
// they fit across, else one above the other. A graph takes the room the other panels leave.
ftxui::Element SceneView(const Scene& scene, int width, int height);

}  // namespace algoviz
