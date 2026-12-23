#pragma once

#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>

#include "srf_engine/msgs.hpp"
#include "srf_engine/node.hpp"
#include "srf_engine/parameter.hpp"
#include "srf_tf/tf_topics.hpp"
#include "srf_engine/topic.hpp"
#include "srf_engine/urdf.hpp"

namespace srf_tf {

// URDF로 로봇 내부의 TF를 만든다 (ROS robot_state_publisher).
// robot_description 파라미터를 읽어 robot_description 토픽(latch), 고정 관절(tf_static),
// 움직이는 관절(joint_states -> tf)을 낸다.
class RobotStatePublisherNode final : public srf_engine::Node {
 public:
  explicit RobotStatePublisherNode(srf_engine::Context& context, std::string name = "robot_state_publisher",
                               std::map<std::string, srf_engine::ParamValue> parameters = {});
  ~RobotStatePublisherNode() override { shutdown(); }  // 타이머·구독 콜백이 멤버를 만지기 전에 멈춘다

  [[nodiscard]] const srf_engine::UrdfRobot* robot() const { return robot_ ? &*robot_ : nullptr; }

 private:
  void rebuild(const std::string& text);
  void on_joint_states(const srf_engine::msgs::JointState& message);

  srf_engine::Parameter<std::string> robot_description_;
  std::mutex model_mutex_;  // rebuild 는 파라미터를 바꾼 쪽 스레드, on_joint_states 는 노드 strand: 아래 셋을 지킨다
  std::optional<srf_engine::UrdfRobot> robot_;
  std::unordered_map<std::string, srf_engine::UrdfJoint> movable_;
  std::unordered_set<std::string> warned_unknown_;
  TransformBroadcaster tf_;
  StaticTransformBroadcaster static_tf_;
  srf_engine::Subscription<srf_engine::msgs::JointState> subscription_;
};

}  // namespace srf_tf
