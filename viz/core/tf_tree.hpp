#pragma once

// Qt · 터미널 뷰어가 같이 쓰는 TF 표시 논리: 프레임 트리 줄 목록과 선택한 프레임의 변환 글.
// Buffer 만 읽는다 (GUI 를 모른다).
#include <algorithm>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "srf_engine/math.hpp"
#include "srf_tf/buffer.hpp"
#include "srf_engine/util/i18n/error.hpp"

namespace srf_tf::viz {

struct FrameRow {
  std::string frame;
  int depth = 0;
};

// 루트 (부모 없는 프레임) 부터 깊이 우선, 같은 부모 아래는 이름순. 순환이 있어도 한 번씩만 낸다.
inline std::vector<FrameRow> frame_rows(const Buffer& buffer) {
  std::map<std::string, std::vector<std::string>> children;
  std::vector<std::string> roots;
  for (const auto& frame : buffer.all_frames()) {
    const auto parent = buffer.parent_of(frame);
    if (parent && *parent != frame) children[*parent].push_back(frame); else roots.push_back(frame);
  }
  std::vector<FrameRow> rows;
  std::set<std::string> seen;
  const auto walk = [&](auto&& self, const std::string& frame, int depth) -> void {
    if (!seen.insert(frame).second) return;
    rows.push_back({frame, depth});
    auto& list = children[frame];
    std::sort(list.begin(), list.end());
    for (const auto& child : list) self(self, child, depth + 1);
  };
  std::sort(roots.begin(), roots.end());
  for (const auto& root : roots) walk(walk, root, 0);
  return rows;
}

// "parent ← frame" 한 덩어리: 위치 (m) · 회전 (roll pitch yaw 도 · 쿼터니언). 못 구하면 이유 한 줄.
inline std::string transform_text(const Buffer& buffer, const std::string& target, const std::string& source) {
  try {
    const auto t = buffer.lookup_transform(target, source).transform;
    const auto rpy = srf_engine::math::to_rpy(t.rotation);
    constexpr double kDeg = 180.0 / srf_engine::math::kPi;
    char text[256];
    std::snprintf(text, sizeof(text), "xyz  %.3f %.3f %.3f m\nrpy  %.1f %.1f %.1f deg\nquat %.3f %.3f %.3f %.3f", t.translation.x,
                  t.translation.y, t.translation.z, rpy.roll * kDeg, rpy.pitch * kDeg, rpy.yaw * kDeg, t.rotation.x, t.rotation.y,
                  t.rotation.z, t.rotation.w);
    return text;
  } catch (const TransformException& e) {
    return std::string("(") + srf_engine::i18n::local_message(e) + ")";
  }
}

// 선택한 프레임: 부모 기준 변환 + 고정 프레임 (fixed) 기준 변환.
inline std::string describe_frame(const Buffer& buffer, const std::string& frame, const std::string& fixed) {
  std::string out = frame;
  if (const auto parent = buffer.parent_of(frame)) {
    out += "\n\n" + *parent + " ← " + frame + "\n" + transform_text(buffer, *parent, frame);
  } else {
    out += srf_engine::i18n::tr("srf-tf.common.root");
  }
  if (frame != fixed) out += "\n\n" + fixed + " ← " + frame + "\n" + transform_text(buffer, fixed, frame);
  return out;
}

}  // namespace srf_tf::viz
