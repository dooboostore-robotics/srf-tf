#pragma once

#include <map>
#include <string>

#include "srf_engine/node.hpp"
#include "srf_tf/buffer.hpp"
#include "srf_tf/tf_topics.hpp"
#include "srf_engine/time/timer.hpp"

namespace srf_tf {

// target_frame에서 본 source_frame의 변환을 rate(Hz)마다 로그로 찍는다 (tf2_echo).
class TfEchoNode final : public srf_engine::Node {
 public:
  ~TfEchoNode() override;
  explicit TfEchoNode(srf_engine::Context& context, std::string name = "tf_echo", std::map<std::string, srf_engine::ParamValue> parameters = {});

 private:
  void tick();

  srf_engine::Parameter<std::string> target_frame_;
  srf_engine::Parameter<std::string> source_frame_;
  srf_engine::Parameter<double> rate_;
  Buffer buffer_;
  TransformListener listener_;
  srf_engine::Timer timer_;
  std::string last_error_;
};

}  // namespace srf_tf
