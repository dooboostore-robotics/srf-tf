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

// TF 플러그인: 프레임 트리 + 선택한 프레임의 변환 (부모 기준 · 고정 프레임 기준). web 의 TF 목록 · 프레임 정보에 해당한다.
// TF 축 · 3D 로봇 모델 · 축 단추 (Visual · Collision · Axes · Joint Axes) 는 코어가 이미 그린다. 이 플러그인은 web 의 2D 로봇 모델
// (URDF 를 위에서 본 모양) 을 지도에 더한다.
class TfPlugin final : public QObject, public srf_viz::qt::VizPlugin {
  Q_OBJECT

 public:
  TfPlugin();
  ~TfPlugin() override;

  void initialize(srf_viz::qt::VizHost& host) override;
  void shutdown() override;

 private:
  void refresh();
  const srf_engine::UrdfRobot* robot();  // robot_description 이 바뀔 때만 다시 푼다

  srf_viz::qt::VizHost* host_ = nullptr;
  QDockWidget* dock_ = nullptr;
  QTimer* timer_ = nullptr;
  QTreeWidget* tree_ = nullptr;
  QLabel* detail_ = nullptr;
  QString signature_;  // 트리 모양이 바뀔 때만 다시 만든다 (선택을 지키려고)
  bool active_ = false;
  std::string robot_source_;
  std::optional<srf_engine::UrdfRobot> robot_;
};

}  // namespace srf_tf::viz
