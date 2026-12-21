#pragma once

#include <memory>
#include <string>
#include <vector>

#include "srf_viz/qt/viz_plugin.hpp"
#include "tf_plugin.hpp"

namespace srf_tf::viz {

// Adds the Qt viewer panels named in ids — like srf_viz::qt::register_qt_plugins:
//   "tf" — frame tree + the selected frame's transform (to its parent and to the fixed frame)
inline void register_qt_plugins(srf_viz::qt::VizPluginRegistry& registry, const std::vector<std::string>& ids) {
  for (const auto& id : ids) {
    if (id == "tf") registry.add(id, [] { return std::make_unique<TfPlugin>(); });
  }
}

}  // namespace srf_tf::viz
