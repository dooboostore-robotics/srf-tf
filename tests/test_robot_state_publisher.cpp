#include <memory>
#include <string>
#include <utility>

#include "srf_engine/context.hpp"
#include "srf_engine/math.hpp"
#include "srf_engine/msgs.hpp"
#include "srf_engine/node.hpp"
#include "srf_engine/time/simulated_time_source.hpp"
#include "srf_tf/buffer.hpp"
#include "srf_tf/nodes/robot_state_publisher_node.hpp"
#include "srf_tf/tf_topics.hpp"

#include "test_framework.hpp"

namespace {

const char* kUrdf = R"(
<robot name="test_bot">
  <link name="base_footprint"/>
  <joint name="base_joint" type="fixed">
    <parent link="base_footprint"/><child link="base_link"/>
    <origin xyz="0 0 0.01" rpy="0 0 0"/>
  </joint>
  <link name="base_link"/>
  <joint name="wheel_left_joint" type="continuous">
    <parent link="base_link"/><child link="wheel_left_link"/>
    <origin xyz="0 0.144 0.023"/><axis xyz="0 0 1"/>
  </joint>
  <link name="wheel_left_link"/>
  <joint name="scan_joint" type="fixed">
    <parent link="base_link"/><child link="base_scan"/>
    <origin xyz="-0.064 0 0.122"/>
  </joint>
  <link name="base_scan"/>
</robot>
)";

}  // namespace

SRF_TEST(robot_state_publisher_static_and_joint_tf) {
  srf_engine::Context::Options options;
  options.time_source = std::make_shared<srf_engine::SimulatedTimeSource>();
  srf_engine::Context context(options);
  srf_tf::RobotStatePublisherNode rsp(context, "rsp", {{"robot_description", std::string(kUrdf)}});
  srf_tf::Buffer buffer;
  srf_engine::Node listener_node(context, "listener");
  srf_tf::TransformListener listener(buffer, listener_node);
  CHECK(buffer.can_transform("base_link", "base_scan"));
  const auto static_transform = buffer.lookup_transform("base_link", "base_scan");
  CHECK_NEAR(-0.064, static_transform.transform.translation.x, 1e-9);
  CHECK_NEAR(0.122, static_transform.transform.translation.z, 1e-9);

  srf_engine::msgs::JointState joint_state;
  joint_state.header.stamp = 1.0;
  joint_state.name = {"wheel_left_joint"};
  joint_state.position = {0.5};
  listener_node.publish(srf_engine::JOINT_STATES_TOPIC_NAME, joint_state);
  const auto wheel = buffer.lookup_transform("base_link", "wheel_left_link", 1.0);
  const auto yaw = srf_engine::math::to_rpy(wheel.transform.rotation).yaw;
  CHECK_NEAR(0.5, yaw, 1e-6);
}

// 토픽마다 켜고 끄기: tf · tf_static · robot_description
SRF_TEST(robot_state_publisher_topics_can_be_switched_off) {
  srf_engine::Context context;
  srf_tf::RobotStatePublisherNode rsp(context, "rsp", {{"robot_description", std::string(kUrdf)}});
  srf_engine::Node other(context, "other");
  int moving = 0, fixed = 0, described = 0;
  auto s1 = other.subscribe<srf_engine::msgs::TFMessage>("tf", [&](const srf_engine::msgs::TFMessage&) { ++moving; }, srf_engine::QOS_TF);
  auto s2 = other.subscribe<srf_engine::msgs::TFMessage>("tf_static", [&](const srf_engine::msgs::TFMessage&) { ++fixed; }, srf_engine::QOS_TF_STATIC);
  auto s3 = other.subscribe<srf_engine::msgs::String>("robot_description", [&](const srf_engine::msgs::String& m) { described += !m.data.empty(); }, srf_engine::QOS_LATCHED);
  srf_engine::msgs::JointState joints;
  joints.name = {"wheel_left_joint"};
  joints.position = {0.5};
  const auto move = [&] { other.publish(srf_engine::JOINT_STATES_TOPIC_NAME, joints); return std::exchange(moving, 0); };
  CHECK_EQ(1, move());
  CHECK(fixed == 1 && described == 1);
  const auto declared = context.parameters().declared("rsp");
  for (const char* name : {"publish_tf", "enable_tf_static", "enable_robot_description"}) CHECK(declared.count(name) == 1);
  for (const char* name : {"publish_tf", "enable_tf_static", "enable_robot_description"}) rsp.set_parameter(name, false);
  CHECK_EQ(0, move());
  rsp.set_parameter("robot_description", std::string(kUrdf) + " ");  // 꺼진 동안 바뀐 모양은 켜면 바로 나간다
  CHECK(fixed == 1 && described == 1);
  for (const char* name : {"publish_tf", "enable_tf_static", "enable_robot_description"}) rsp.set_parameter(name, true);
  CHECK(fixed == 2 && described == 2);
  CHECK_EQ(1, move());
}
