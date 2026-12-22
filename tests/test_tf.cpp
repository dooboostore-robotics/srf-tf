#include <chrono>
#include <cmath>
#include <thread>

#include "srf_tf/buffer.hpp"

#include "test_framework.hpp"

using namespace std::chrono_literals;

namespace {
srf_engine::msgs::Transform translation(double x, double y = 0.0, double z = 0.0) {
  srf_engine::msgs::Transform transform;
  transform.translation = {x, y, z};
  return transform;
}
}  // namespace

SRF_TEST(tf_static_and_dynamic_interpolation) {
  srf_tf::Buffer buffer;
  buffer.set_transform("odom", "base", 0.0, translation(0.0), false);
  buffer.set_transform("odom", "base", 1.0, translation(1.0), false);
  const auto at_half = buffer.lookup_transform("odom", "base", 0.5);
  CHECK_NEAR(0.5, at_half.transform.translation.x, 1e-9);
  CHECK_EQ(std::string("odom"), at_half.header.frame_id);
  CHECK_EQ(std::string("base"), at_half.child_frame_id);
  buffer.set_transform("base", "laser", 0.0, translation(0.1), true);
  const auto laser = buffer.lookup_transform("odom", "laser", 0.25);
  CHECK_NEAR(0.35, laser.transform.translation.x, 1e-9);
  const auto point = buffer.transform_point("odom", "laser", srf_engine::msgs::Vector3{0.0, 0.0, 0.0}, 0.5);
  CHECK_NEAR(0.6, point.x, 1e-9);
  CHECK(buffer.can_transform("odom", "base"));
  CHECK(!buffer.can_transform("odom", "unknown"));
  CHECK_THROWS_AS(buffer.lookup_transform("odom", "unknown"), srf_tf::LookupException);
  CHECK_THROWS_AS(buffer.lookup_transform("odom", "base", 3.0), srf_tf::ExtrapolationException);
}

SRF_TEST(tf_connectivity_and_cycles) {
  srf_tf::Buffer buffer;
  buffer.set_transform("map", "odom", 0.0, translation(0.0), true);
  buffer.set_transform("odom", "base", 0.0, translation(0.0), true);
  buffer.set_transform("other", "frame", 0.0, translation(0.0), true);
  CHECK_THROWS_AS(buffer.lookup_transform("map", "frame"), srf_tf::ConnectivityException);
  CHECK_THROWS_AS(buffer.set_transform("base", "map", 0.0, translation(0.0), true), srf_tf::ConnectivityException);
  CHECK_THROWS_AS(buffer.set_transform("self", "self", 0.0, translation(0.0), true), std::invalid_argument);
  const auto frames = buffer.all_frames();
  CHECK_EQ(5u, frames.size());
  CHECK(buffer.parent_of("odom").has_value());
  CHECK(!buffer.parent_of("map").has_value());
  CHECK(buffer.all_frames_as_string().find("Frame base exists") != std::string::npos);
  buffer.clear();
  CHECK(buffer.all_frames().empty());
}

SRF_TEST(tf_timeout_waits_for_transform) {
  srf_tf::Buffer buffer;
  std::thread publisher([&] {
    std::this_thread::sleep_for(30ms);
    buffer.set_transform("odom", "base", 0.0, translation(0.7), true);
  });
  const auto stamped = buffer.lookup_transform("odom", "base", std::nullopt, 1.0);
  CHECK_NEAR(0.7, stamped.transform.translation.x, 1e-9);
  publisher.join();
}

SRF_TEST(tf_starts_over_when_the_clock_goes_back) {  // simulator reset, bag loop: the frame must not stay frozen at the old time
  srf_tf::Buffer buffer;
  buffer.set_transform("odom", "base", 100.0, translation(5.0), false);
  buffer.set_transform("odom", "base", 101.0, translation(6.0), false);
  buffer.set_transform("odom", "base", 1.0, translation(0.5), false);
  buffer.set_transform("odom", "base", 2.0, translation(1.5), false);
  CHECK_NEAR(1.0, buffer.lookup_transform("odom", "base", 1.5).transform.translation.x, 1e-9);
  CHECK_NEAR(1.5, buffer.lookup_transform("odom", "base").transform.translation.x, 1e-9);
}

SRF_TEST(tf_time_travel_through_a_fixed_frame) {  // tf2 lookupTransform(target, target_time, source, source_time, fixed_frame)
  srf_tf::Buffer buffer;
  // 몸이 odom 에서 x 로 1 m/s 간다. 센서는 몸 뒤 0.1 m 에 고정
  buffer.set_transform("odom", "base", 0.0, translation(0.0), false);
  buffer.set_transform("odom", "base", 1.0, translation(1.0), false);
  buffer.set_transform("base", "rear", 0.0, translation(-0.1), true);
  // 0.2 s 에 센서가 본 점 (센서 좌표 0) 은 0.7 s 의 몸 좌표에서 0.2 - 0.1 - 0.7 = -0.6
  const auto travelled = buffer.lookup_transform("base", 0.7, "rear", 0.2, "odom");
  CHECK_NEAR(-0.6, travelled.transform.translation.x, 1e-9);
  CHECK_NEAR(0.7, travelled.header.stamp, 1e-12);
  CHECK_EQ(std::string("base"), travelled.header.frame_id);
  CHECK_EQ(std::string("rear"), travelled.child_frame_id);
  // 같은 시각이면 보통 조회와 같다
  CHECK_NEAR(-0.1, buffer.lookup_transform("base", 0.5, "rear", 0.5, "odom").transform.translation.x, 1e-9);
  CHECK_THROWS_AS(buffer.lookup_transform("base", 3.0, "rear", 0.2, "odom"), srf_tf::ExtrapolationException);
  CHECK_THROWS_AS(buffer.lookup_transform("base", 0.5, "rear", 0.2, "nowhere"), srf_tf::LookupException);
}
