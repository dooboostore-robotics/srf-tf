#include "tui/frames_page.hpp"

#include "srf_viz/core/i18n.hpp"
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

FramesPage::FramesPage(const core::Frames& frames) : Menu(srf_viz::i18n::tr_later("srf-tf.frames.frames_tf")), tree_(frames) { rebuild(); }

void FramesPage::tick() {
  if (!same(tree_.rows(), shown_)) rebuild();
}

void FramesPage::rebuild() {
  clear_items();
  shown_ = tree_.rows();
  if (shown_.empty()) add<tui::InfoItem>(srf_viz::i18n::tr_later("srf-tf.frames.no_tf_no_tf_or"));
  for (const auto& row : shown_) {
    const std::string indent(static_cast<std::size_t>(row.depth) * 2, ' ');
    add<tui::ActionItem>("", indent + (row.depth > 0 ? "└ " : "") + row.frame, [this, frame = row.frame] { selected_ = frame; });
  }
  if (selected_.empty() && !shown_.empty()) selected_ = shown_.front().frame;
}

tui::Lines FramesPage::center_lines() {
  if (selected_.empty()) return {{srf_viz::tr("srf-tf.frames.pick_a_frame_enter"), core::Tone::Dim}};
  tui::Lines lines;
  const auto text = tree_.describe(selected_);
  for (std::size_t i = 0; i < text.size(); ++i) lines.push_back({text[i], i == 0 ? core::Tone::Accent : core::Tone::Normal, i == 0});
  lines.push_back({""});
  lines.push_back({srf_viz::i18n::text("srf-tf.frames.frames_tf_and_tf_static", shown_.size()), core::Tone::Dim});
  return lines;
}

}  // namespace srf_tf::viz
