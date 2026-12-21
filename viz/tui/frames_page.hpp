#pragma once
// 좌표계 탭 (Menu): 오른쪽 = 좌표계 나무 (들여쓰기) + 상태 (고른 좌표계의 변환). 나무가 바뀌면 메뉴를 다시 만들고 고른 것은 이름으로 지킨다.
#include <cstdint>
#include <string>

#include "core/frame_tree.hpp"
#include "srf_viz/tui/menus/menu.hpp"

namespace srf_tf::viz {

class FramesPage final : public srf_viz::tui::Menu {
 public:
  explicit FramesPage(const srf_viz::core::Frames& frames);
  [[nodiscard]] srf_viz::tui::Lines center_lines() override;
  void tick() override;

 private:
  void rebuild();

  FrameTree tree_;
  std::vector<FrameRow> shown_;
  std::string selected_;
};

}  // namespace srf_tf::viz
