#pragma once
// 좌표계 나무 (화면 셋 공용 모델): 보는 로봇의 TF 버퍼 (core::Frames) 를 루트부터 깊이 우선 줄로, 고른 좌표계의 변환을 글로.
// 같은 부모 아래는 이름순, 순환이 있어도 한 번씩만. 화면 스레드에서 부른다 (Frames 버퍼는 스레드 안전).
#include <string>
#include <vector>

namespace srf_viz::core {
class Frames;
}

namespace srf_tf::viz {

struct FrameRow {
  std::string frame;
  int depth = 0;
};

class FrameTree {
 public:
  explicit FrameTree(const srf_viz::core::Frames& frames) : frames_(frames) {}

  [[nodiscard]] std::vector<FrameRow> rows() const;
  // 이름 · 부모 기준 변환 · 고정 좌표계 기준 변환 (줄마다 하나). 못 구하면 그 이유 한 줄
  [[nodiscard]] std::vector<std::string> describe(const std::string& frame) const;

 private:
  [[nodiscard]] std::vector<std::string> transform_lines(const std::string& target, const std::string& source) const;

  const srf_viz::core::Frames& frames_;
};

}  // namespace srf_tf::viz
