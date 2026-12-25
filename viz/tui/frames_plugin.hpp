#pragma once
// srf-tf 좌표계 기능 (터미널): 경로 "tf" 로 FramesPage, 메인 메뉴 한 줄. 모델은 App 의 Frames (보는 로봇) 를 읽기만 한다.
#include "srf_viz/core/i18n.hpp"
#include "srf_viz/tui/plugin.hpp"

namespace srf_tf::viz {

class FramesTuiPlugin final : public srf_viz::tui::Plugin {
 public:
  [[nodiscard]] srf_viz::tui::PluginInfo info() const override { return {"tf", srf_viz::tr("srf-tf.frames.frames_tf")}; }
  void install(srf_viz::tui::App& app) override;
};

}  // namespace srf_tf::viz
