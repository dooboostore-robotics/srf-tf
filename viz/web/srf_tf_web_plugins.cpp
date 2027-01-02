#include "srf_tf_web_plugins.hpp"

#include <memory>
#include <string>
#include <vector>

namespace srf_tf::viz {

TfWebPlugin::TfWebPlugin() : VizWebPlugin({"tf", "TF", "/srf_tf.js"}) {}

void TfWebPlugin::configure(srf_viz::web::VizWebHost& host) {
  host.add_www(SRF_TF_VIZ_WEB_WWW);
  host.add_lang(SRF_TF_LANG);
}

void register_web_plugins(srf_viz::web::VizWebPluginRegistry& registry, const std::vector<std::string>& ids) {
  for (const auto& id : ids) {
    if (id == "tf") registry.add(id, [] { return std::make_unique<TfWebPlugin>(); });
  }
}

}  // namespace srf_tf::viz
