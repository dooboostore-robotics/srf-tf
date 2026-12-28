#pragma once

#include <string>
#include <vector>

#include "srf_viz/web/viz_web_plugins.hpp"

namespace srf_tf::viz {

// Display "tf": /srf_tf.js (viz/web/front/index.ts) draws the TF frame axes and the URDF robot model (visual, collision, link and joint axes)
// on the 2D and 3D views, plus the robot's position arrow. No panel. The TF buffer and the URDF parsing stay in the
// srf-viz core (it relays tf, tf_static, robot_description, joint_states — other panels use them too).
class TfWebPlugin final : public srf_viz::web::VizWebPlugin {
 public:
  TfWebPlugin();
  void configure(srf_viz::web::VizWebHost& host) override;
};

// Adds the plugins named in ids ("tf") — like srf_viz::web::register_web_plugins.
void register_web_plugins(srf_viz::web::VizWebPluginRegistry& registry, const std::vector<std::string>& ids);

}  // namespace srf_tf::viz
