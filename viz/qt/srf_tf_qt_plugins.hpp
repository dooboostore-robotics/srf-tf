#pragma once

#include <memory>
#include <string>
#include <vector>

#include "srf_viz/qt/viz_plugin.hpp"
#include "tf_plugin.hpp"

namespace srf_tf::viz {

// Adds the Qt viewer panels named in ids — like srf_viz::qt::register_qt_plugins:
//   "tf" — the switches Visual · Collision · Axes · Joint axes above the views, and the robot from above in 2D (as in the web)
//   "tf_frames" — the same and a panel with the frame tree + the selected frame's transform
inline void register_qt_plugins(srf_viz::qt::VizPluginRegistry& registry, const std::vector<std::string>& ids) {
  for (const auto& id : ids) {
    if (id == "tf" || id == "tf_frames") registry.add(id, [id] { return std::make_unique<TfPlugin>(id == "tf_frames"); });
  }
}

}  // namespace srf_tf::viz
