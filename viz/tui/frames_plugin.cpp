#include "tui/frames_plugin.hpp"

#include <memory>

#include "tui/frames_page.hpp"
#include "srf_viz/core/i18n.hpp"
#include "srf_viz/tui/app.hpp"
#include "srf_viz/tui/menus/go_menu.hpp"

namespace srf_tf::viz {

void FramesTuiPlugin::install(srf_viz::tui::App& app) {
  app.add_lang(SRF_TF_LANG);
  app.navigator().route("tf", [&app](const srf_viz::core::Params&) { return std::make_unique<FramesPage>(app.frames()); });
  app.window().main_menu().add<srf_viz::tui::GoMenu>("f", srf_viz::i18n::tr_later("srf-tf.frames.frames_tf"), app.window(), [&app] { return app.navigator().make("tf"); });
}

}  // namespace srf_tf::viz
