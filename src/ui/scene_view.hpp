#pragma once
#include <ftxui/dom/elements.hpp>
#include <vector>

#include "core/scene.hpp"

namespace algoviz {

// A picture fitted into width x height cells, in the middle of them. Panels sit side by side when
// they fit across, else one above the other. A graph takes the room the other panels leave.
// At a zoom above 1 everything is spread further apart, to fill more of a bigger screen: 2 and 3
// twice as far, 4 three times, and from 3 a table of short cells is drawn as boxes.
ftxui::Element SceneView(const Scene& scene, int width, int height, int zoom = 1);

// The biggest zoom, up to 4, at which every picture of a film leaves a margin round it in width x
// height: the same for the whole film, so it does not jump in size as it plays.
int Zoom(const std::vector<Scene>& scenes, int width, int height);

}  // namespace algoviz
