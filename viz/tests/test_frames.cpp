// 좌표계 기능 시험: 나무 줄 · 변환 글 · 터미널 화면 (실제 tf 토픽으로)
#include <chrono>
#include <thread>

#include "core/frame_tree.hpp"
#include "tui/frames_plugin.hpp"
#include "srf_engine/context.hpp"
#include "srf_engine/msgs.hpp"
#include "srf_engine/node.hpp"
#include "srf_tf/tf_topics.hpp"
#include "srf_viz/tui/app.hpp"
#include "srf_viz/tui/testing/tui_driver.hpp"
#include "test_framework.hpp"

using namespace std::chrono_literals;
namespace msgs = srf_engine::msgs;

namespace {
msgs::TransformStamped link(const char* parent, const char* child, double x) {
  msgs::TransformStamped t;
  t.header.frame_id = parent;
  t.child_frame_id = child;
  t.transform.translation.x = x;
  t.transform.rotation.w = 1.0;
  return t;
}
}  // namespace

SRF_TEST(frames_tree_and_screen_follow_real_tf) {
  srf_engine::Context context;
  srf_engine::Node robot(context, "robot", {{"node_diagnostics_period", 0.0}});
  srf_viz::tui::App app(context, {.title = "t"});
  app.install(std::make_unique<srf_tf::viz::FramesTuiPlugin>());
  srf_viz::tui::TuiDriver drive(app, 110, 30);

  msgs::TFMessage statics;
  statics.transforms = {link("base_link", "laser", 0.2), link("base_link", "camera", 0.1)};
  robot.publish(srf_tf::TF_STATIC_TOPIC_NAME, statics, srf_engine::QOS_TF_STATIC);
  msgs::TFMessage moving;
  moving.transforms = {link("map", "odom", 1.0), link("odom", "base_link", 2.0)};
  for (int i = 0; i < 100 && app.frames().names().size() < 5; ++i) {
    robot.publish(srf_tf::TF_TOPIC_NAME, moving, srf_engine::QOS_TF);
    std::this_thread::sleep_for(10ms);
  }
  const srf_tf::viz::FrameTree tree(app.frames());
  const auto rows = tree.rows();
  CHECK_EQ(5, static_cast<int>(rows.size()));
  CHECK(rows[0].frame == "map" && rows[0].depth == 0);
  CHECK(rows[2].frame == "base_link" && rows[2].depth == 2);
  CHECK(rows[3].frame == "camera" && rows[4].frame == "laser");  // 같은 부모 아래 이름순

  const auto laser = tree.describe("laser");
  CHECK(laser[0] == "laser");
  bool fixed = false;
  for (const auto& line : laser) fixed = fixed || line.find("xyz  3.200 0.000 0.000 m") != std::string::npos;  // map ← laser = 1 + 2 + 0.2
  CHECK(fixed);

  drive.press("f");  // 탭 글자 = 바로 그 탭
  CHECK(drive.shows("Main › Frames (TF)"));
  CHECK(drive.shows("    └ base_link"));
  drive.press("down").press("down").press("down").press("down").press("enter");  // laser
  CHECK(drive.shows("base_link ← laser"));
  CHECK(drive.shows("xyz  0.200 0.000 0.000 m"));
}
