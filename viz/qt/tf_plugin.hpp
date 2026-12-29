#pragma once

#include <QObject>
#include <QString>

#include <optional>
#include <string>

#include "srf_engine/urdf.hpp"

#include "srf_viz/qt/viz_plugin.hpp"

class QDockWidget;
class QLabel;
class QTimer;
class QTreeWidget;

namespace srf_tf::viz {

// TF 플러그인: 보기 위의 단추 (Visual · Collision · Axes · Joint Axes) 와 2D 로봇 모양. 웹에는 오른쪽 패널이 없어 프레임 트리 (선택한 프레임의 변환) 는 기본이 아니다: id "tf_frames" 로 고르면 붙는다.
// TF 축 · 3D 로봇 모델은 코어가 그린다. 이 플러그인은 web 의 2D 로봇 모델
// (URDF 를 위에서 본 모양) 을 지도에 더한다.
class TfPlugin final : public QObject, public srf_viz::qt::VizPlugin {
  Q_OBJECT

 public:
  explicit TfPlugin(bool with_frames = false);
  ~TfPlugin() override;

  void initialize(srf_viz::qt::VizHost& host) override;
  void shutdown() override;

 private:
  void add_frames();
  void refresh();
  const srf_engine::UrdfRobot* robot();  // robot_description 이 바뀔 때만 다시 푼다

  srf_viz::qt::VizHost* host_ = nullptr;
  QDockWidget* dock_ = nullptr;
  QTimer* timer_ = nullptr;
  QTreeWidget* tree_ = nullptr;
  QLabel* detail_ = nullptr;
  QString signature_;  // 트리 모양이 바뀔 때만 다시 만든다 (선택을 지키려고)
  bool active_ = false;
  const bool with_frames_;
  std::string robot_source_;
  std::optional<srf_engine::UrdfRobot> robot_;
};

}  // namespace srf_tf::viz
