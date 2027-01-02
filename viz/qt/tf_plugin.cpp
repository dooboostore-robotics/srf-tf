#include "tf_plugin.hpp"

#include <QDockWidget>
#include <QPainter>
#include <QPointer>
#include <QLabel>
#include <QTimer>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>
#include <optional>

#include "srf_engine/math.hpp"
#include "srf_engine/urdf.hpp"
#include "srf_viz/core/i18n.hpp"
#include "srf_viz/qt/map_view.hpp"
#include "srf_viz/qt/scene_view.hpp"
#include "srf_viz/qt/viz_model.hpp"
#include "srf_viz/qt/viz_window.hpp"
#include "srf_viz/qt/translator.hpp"
#include "core/tf_tree.hpp"

namespace srf_tf::viz {

using namespace srf_viz::qt;
namespace msgs = srf_engine::msgs;

namespace {

bool is_arm_link(const std::string& name) {  // web host.isArmLink 와 같다
  return name == "end_effector_link" || name.rfind("gripper", 0) == 0 ||
         (name.size() == 5 && name.rfind("link", 0) == 0 && name[4] >= '1' && name[4] <= '5');
}

// web tf.js drawRobotModel2d: URDF primitive 를 위에서 본 모양 (상자 = 윗면, 원통 · 구 = 원). 링크 자리는 map ← 링크 TF.
// shortcut: mesh (팔 STL) 는 2D 에 안 그린다 — 3D 장면은 코어가 mesh 를 그린다, 2D 에서도 팔 모양이 필요하면 mesh 위에서 본 삼각형을 더한다.
void draw_urdf_2d(QPainter& painter, const std::function<QPointF(double, double)>& at, double zoom, const srf_engine::UrdfRobot& robot,
                  const srf_tf::Buffer& buffer, bool visual, bool collision) {
  const auto draw = [&](const msgs::Transform& link, const srf_engine::UrdfVisual& item, const QColor& fill, const QColor& stroke) {
    const msgs::Transform t = srf_engine::math::compose(
        link, {{item.xyz[0], item.xyz[1], item.xyz[2]}, srf_engine::math::from_rpy(item.rpy[0], item.rpy[1], item.rpy[2])});
    const auto& g = item.geometry;
    painter.setPen(QPen(stroke, 1));
    painter.setBrush(fill);
    if (g.type == srf_engine::UrdfGeometryType::Box) {
      QPolygonF top;
      for (const auto& [sx, sy] : {std::pair{1, 1}, {1, -1}, {-1, -1}, {-1, 1}}) {
        const auto p = srf_engine::math::apply(t, msgs::Vector3{sx * g.size[0] / 2, sy * g.size[1] / 2, g.size[2] / 2});
        top << at(p.x, p.y);
      }
      painter.drawPolygon(top);
    } else if (g.type == srf_engine::UrdfGeometryType::Cylinder || g.type == srf_engine::UrdfGeometryType::Sphere) {
      const double r = std::max(1.0, g.radius * zoom);
      painter.drawEllipse(at(t.translation.x, t.translation.y), r, r);
    }
  };
  for (const auto& link : robot.links) {
    msgs::Transform in_map;
    try {
      in_map = buffer.lookup_transform("map", link.name).transform;
    } catch (const std::exception&) {
      continue;  // 이 링크의 TF 가 아직 없다
    }
    if (visual) {
      const bool base = link.name == "base_link", arm = is_arm_link(link.name);
      const QColor fill = base ? QColor(84, 209, 140, 77) : arm ? QColor(150, 165, 185, 51) : QColor(190, 170, 110, 56);
      for (const auto& v : link.visuals) draw(in_map, v, fill, base ? QColor("#54d18c") : QColor("#b8c2d2"));
    }
    if (collision) {
      for (const auto& c : link.collisions) draw(in_map, c, QColor(255, 107, 107, 46), QColor("#ff6b6b"));
    }
  }
}

}  // namespace

TfPlugin::TfPlugin(bool with_frames) : VizPlugin({with_frames ? "tf_frames" : "tf", "TF", "1.0", {"tf"}}), with_frames_(with_frames) {}
TfPlugin::~TfPlugin() { shutdown(); }

void TfPlugin::initialize(VizHost& host) {
  host.add_lang(SRF_TF_LANG);
  if (active_) return;
  host_ = &host;
  for (const char* key : {"model", "collision", "axes", "joint_axes"}) host.add_display_tool(key);
  if (with_frames_) add_frames();

  // 2D 지도에 URDF 로봇 모양 (web 'Robot model' 2D). 켜고 끄기는 3D 화면의 같은 단추 (Visual = model, Collision = collision) 를 따른다.
  const QPointer<TfPlugin> guard(this);
  host.map_view().add_overlay([guard](QPainter& painter, const std::function<QPointF(double, double)>& at, double zoom) {
    if (!guard || !guard->active_) return;
    const auto& map = guard->host_->map_view();
    const bool visual = map.draws("model"), collision = map.draws("collision");
    if (!visual && !collision) return;
    if (const auto* robot = guard->robot()) draw_urdf_2d(painter, at, zoom, *robot, guard->host_->model().tf_buffer(), visual, collision);
  });

  active_ = true;
}

void TfPlugin::add_frames() {
  dock_ = new QDockWidget("TF", &host_->window());
  dock_->setObjectName("tfDock");
  dock_->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea | Qt::BottomDockWidgetArea);
  dock_->setFeatures(QDockWidget::DockWidgetMovable | QDockWidget::DockWidgetFloatable | QDockWidget::DockWidgetClosable);
  auto* panel = new QWidget(dock_);
  auto* layout = new QVBoxLayout(panel);
  layout->setContentsMargins(8, 8, 8, 8);
  tree_ = new QTreeWidget(panel);
  srf_viz::qt::on_language(tree_, [this] { tree_->setHeaderLabel(QObject::tr("srf-tf.tf.frames")); });
  detail_ = srf_viz::qt::say(new QLabel(panel), "srf-tf.tf.pick_a_frame_to_see");
  detail_->setTextInteractionFlags(Qt::TextSelectableByMouse);
  detail_->setStyleSheet("font-family: monospace; color: #8e9bb0;");
  layout->addWidget(tree_, 1);
  layout->addWidget(detail_);
  dock_->setWidget(panel);
  host_->add_dock(dock_, Qt::RightDockWidgetArea);
  timer_ = new QTimer(this);
  connect(timer_, &QTimer::timeout, this, &TfPlugin::refresh);
  timer_->start(500);
  refresh();
}

void TfPlugin::shutdown() {
  if (!active_) return;
  active_ = false;
  if (timer_ != nullptr) timer_->stop();
  if (dock_ != nullptr) {
    dock_->deleteLater();
    dock_ = nullptr;
  }
}

const srf_engine::UrdfRobot* TfPlugin::robot() {
  const auto description = host_->model().robot_description();
  const std::string text = description ? description->data : std::string();
  if (text != robot_source_) {
    robot_source_ = text;
    robot_.reset();
    try {
      if (!text.empty()) robot_ = srf_engine::parse_urdf(text);
    } catch (const std::exception&) {
      // 잘못된 URDF — 2D 모양만 안 그린다 (3D 는 코어가 따로 알린다)
    }
  }
  return robot_ ? &*robot_ : nullptr;
}

void TfPlugin::refresh() {
  if (!active_) return;
  const auto rows = frame_rows(host_->model().tf_buffer());
  QString signature;
  for (const auto& row : rows) signature += QString::number(row.depth) + QString::fromStdString(row.frame) + '\n';
  const auto* current = tree_->currentItem();
  QString selected = current != nullptr ? current->text(0) : QString();
  if (signature != signature_) {
    signature_ = signature;
    tree_->clear();
    std::vector<QTreeWidgetItem*> path;  // path[d] = 깊이 d 의 마지막 항목
    for (const auto& row : rows) {
      const QString name = QString::fromStdString(row.frame);
      path.resize(static_cast<std::size_t>(row.depth));
      auto* item = path.empty() ? new QTreeWidgetItem(tree_) : new QTreeWidgetItem(path.back());
      item->setText(0, name);
      path.push_back(item);
      if (name == selected) tree_->setCurrentItem(item);
    }
    tree_->expandAll();
  }
  current = tree_->currentItem();
  detail_->setText(current != nullptr ? QString::fromStdString(describe_frame(host_->model().tf_buffer(), current->text(0).toStdString(),
                                                                              host_->model().fixed_frame()))
                                      : QObject::tr("srf-tf.tf.pick_a_frame_to_see"));
}

}  // namespace srf_tf::viz
