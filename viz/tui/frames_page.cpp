#include "tui/frames_page.hpp"

#include "srf_viz/tui/menus/action_item.hpp"
#include "srf_viz/tui/menus/info_item.hpp"

namespace srf_tf::viz {

namespace tui = srf_viz::tui;
namespace core = srf_viz::core;

namespace {
bool same(const std::vector<FrameRow>& a, const std::vector<FrameRow>& b) {
  return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](const FrameRow& x, const FrameRow& y) {
           return x.frame == y.frame && x.depth == y.depth;
         });
}
}  // namespace

FramesPage::FramesPage(const core::Frames& frames) : Menu("좌표계 (TF)"), tree_(frames) { rebuild(); }

void FramesPage::tick() {
  if (!same(tree_.rows(), shown_)) rebuild();
}

void FramesPage::rebuild() {
  clear_items();
  shown_ = tree_.rows();
  if (shown_.empty()) add<tui::InfoItem>("TF 없음 (tf · tf_static 이 아직 안 왔다)");
  for (const auto& row : shown_) {
    const std::string indent(static_cast<std::size_t>(row.depth) * 2, ' ');
    add<tui::ActionItem>("", indent + (row.depth > 0 ? "└ " : "") + row.frame, [this, frame = row.frame] { selected_ = frame; });
  }
  if (selected_.empty() && !shown_.empty()) selected_ = shown_.front().frame;
}

tui::Lines FramesPage::center_lines() {
  if (selected_.empty()) return {{"좌표계를 고르세요 (↑↓ Enter)", core::Tone::Dim}};
  tui::Lines lines;
  const auto text = tree_.describe(selected_);
  for (std::size_t i = 0; i < text.size(); ++i) lines.push_back({text[i], i == 0 ? core::Tone::Accent : core::Tone::Normal, i == 0});
  lines.push_back({""});
  lines.push_back({"좌표계 " + std::to_string(shown_.size()) + "개 · 보는 로봇의 tf · tf_static", core::Tone::Dim});
  return lines;
}

}  // namespace srf_tf::viz
