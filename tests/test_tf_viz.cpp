#include "tf_tree.hpp"

#include "test_framework.hpp"

namespace {
srf_engine::msgs::Transform at(double x, double yaw = 0.0) {
  srf_engine::msgs::Transform t;
  t.translation = {x, 0.0, 0.0};
  t.rotation = srf_engine::math::from_yaw(yaw);
  return t;
}
}  // namespace

SRF_TEST(tf_viz_frame_rows_depth_first) {
  srf_tf::Buffer buffer;
  buffer.set_transform("map", "odom", 0.0, at(1.0), true);
  buffer.set_transform("odom", "base", 0.0, at(2.0), true);
  buffer.set_transform("base", "lidar", 0.0, at(0.1), true);
  buffer.set_transform("base", "cam", 0.0, at(0.2), true);
  const auto rows = srf_tf::viz::frame_rows(buffer);
  const char* names[] = {"map", "odom", "base", "cam", "lidar"};
  CHECK_EQ(std::size_t(5), rows.size());
  for (std::size_t i = 0; i < rows.size(); ++i) {
    CHECK_EQ(std::string(names[i]), rows[i].frame);
    CHECK_EQ(i < 3 ? int(i) : 3, rows[i].depth);
  }
}

SRF_TEST(tf_viz_describe_frame) {
  srf_tf::Buffer buffer;
  buffer.set_transform("map", "odom", 0.0, at(1.0), true);
  buffer.set_transform("odom", "base", 0.0, at(2.0, srf_engine::math::kPi / 2), true);
  const auto text = srf_tf::viz::describe_frame(buffer, "base", "map");
  CHECK(text.find("odom ← base") != std::string::npos);
  CHECK(text.find("xyz  2.000") != std::string::npos);
  CHECK(text.find("0.0 0.0 90.0 deg") != std::string::npos);
  CHECK(text.find("map ← base") != std::string::npos);
  CHECK(text.find("xyz  3.000") != std::string::npos);
  CHECK(srf_tf::viz::describe_frame(buffer, "map", "map").find("root") != std::string::npos);
  CHECK(srf_tf::viz::transform_text(buffer, "map", "nope").front() == '(');
}
