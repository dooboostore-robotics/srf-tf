#include "core/frame_tree.hpp"

#include <algorithm>
#include <cstdio>
#include <map>
#include <set>

#include "srf_engine/math.hpp"
#include "srf_tf/buffer.hpp"
#include "srf_viz/core/i18n.hpp"
#include "srf_viz/core/frames.hpp"

namespace srf_tf::viz {

std::vector<FrameRow> FrameTree::rows() const {
  const Buffer& buffer = frames_.buffer();
  std::map<std::string, std::vector<std::string>> children;
  std::vector<std::string> roots;
  for (const auto& frame : buffer.all_frames()) {
    const auto parent = buffer.parent_of(frame);
    if (parent && *parent != frame) {
      children[*parent].push_back(frame);
    } else {
      roots.push_back(frame);
    }
  }
  std::vector<FrameRow> out;
  std::set<std::string> seen;
  const auto walk = [&](auto&& self, const std::string& frame, int depth) -> void {
    if (!seen.insert(frame).second) return;
    out.push_back({frame, depth});
    auto& list = children[frame];
    std::sort(list.begin(), list.end());
    for (const auto& child : list) self(self, child, depth + 1);
  };
  std::sort(roots.begin(), roots.end());
  for (const auto& root : roots) walk(walk, root, 0);
  // 부모를 따라가면 돌아오는 순환 (루트 없음) 도 빠뜨리지 않는다
  for (const auto& [parent, list] : children) {
    for (const auto& child : list) walk(walk, child, 0);
  }
  return out;
}

std::vector<std::string> FrameTree::transform_lines(const std::string& target, const std::string& source) const {
  try {
    const auto t = frames_.buffer().lookup_transform(target, source).transform;
    const auto rpy = srf_engine::math::to_rpy(t.rotation);
    constexpr double kDeg = 180.0 / srf_engine::math::kPi;
    char xyz[96], angles[96], quat[96];
    std::snprintf(xyz, sizeof(xyz), "xyz  %.3f %.3f %.3f m", t.translation.x, t.translation.y, t.translation.z);
    std::snprintf(angles, sizeof(angles), "rpy  %.1f %.1f %.1f°", rpy.roll * kDeg, rpy.pitch * kDeg, rpy.yaw * kDeg);
    std::snprintf(quat, sizeof(quat), "quat %.3f %.3f %.3f %.3f", t.rotation.x, t.rotation.y, t.rotation.z, t.rotation.w);
    return {xyz, angles, quat};
  } catch (const TransformException& e) {
    return {std::string("(") + srf_engine::i18n::local_message(e) + ")"};
  }
}

std::vector<std::string> FrameTree::describe(const std::string& frame) const {
  std::vector<std::string> out;
  const auto parent = frames_.parent(frame);
  out.push_back(frame + (parent ? "" : srf_viz::tr("srf-tf.common.root")));
  const auto append = [&](const std::string& target) {
    out.emplace_back();
    out.push_back(target + " ← " + frame);
    for (auto& line : transform_lines(target, frame)) out.push_back(std::move(line));
  };
  if (parent) append(*parent);
  const std::string& fixed = frames_.fixed_frame();
  if (frame != fixed && (!parent || *parent != fixed)) append(fixed);
  return out;
}

}  // namespace srf_tf::viz
