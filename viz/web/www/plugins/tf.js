// TF · 로봇 모델 표시 (srf-tf): TF 프레임 축, URDF 로봇 모델 (visual · collision · 링크 축 · 관절 축), 로봇 위치 화살표.
// TF 버퍼와 URDF 해석은 srf-viz 코어가 가진다 (tf · tf_static · robot_description · joint_states 를 코어가 받고, 다른 패널도 쓴다).
// 여기서는 그리기만 한다. 켜고 끄기 key: robot · urdf_visual · urdf_collision · tf · axes · joint_axes (MoveIt 패널도 읽는다)
// ---- srf-viz 코어 app.js 에서 옮긴 그리기 함수가 그대로 돌게, 코어의 전역 이름을 host 로 잇는다 ----
import { tr } from '../i18n.js';
let host = null;
let state = null;  // settings · latest · tf — 코어 state 와 같은 모양
let context = null, context3d = null, view = null, worldToScreen = null, project3d = null, canvas = null;
const robotPose = (...args) => host.robotPose(...args);
const frameTransform = (...args) => host.frameTransform(...args);
const mat4Apply = (...args) => host.mat4Apply(...args);
const armPoints = (...args) => host.armPoints(...args);
const urdfJointAxes = (...args) => host.urdfJointAxes(...args);
const urdfPrimitives = (...args) => host.urdfPrimitives(...args);
const urdfLinkFrames = (...args) => host.urdfLinkFrames(...args);
const urdfMeshItems = (...args) => host.urdfMeshItems(...args);
const isArmLink = (...args) => host.isArmLink(...args);
const draw3dBox = (...args) => host.draw.box3d(...args);
const draw3dPrimitive = (...args) => host.draw.primitive3d(...args);
const draw3dMesh = (...args) => host.draw.mesh3d(...args);
function bindHost(viewerHost) {
  host = viewerHost;
  state = { settings: host.settings, latest: { get: host.latest }, tf: { keys: () => host.tfFrames().values() } };
}
const in2d = (draw) => (ctx, info) => {
  context = ctx;
  worldToScreen = info.worldToScreen;
  view = info.view;
  canvas = { clientWidth: info.width, clientHeight: info.height };
  draw();
};
const in3d = (draw) => (ctx, info) => {
  context3d = ctx;
  project3d = info.project3d;
  draw();
};

// Qt Viz와 같이 모든 TF 프레임의 x/y 축을 그린다 (2D 맵 뷰).
function drawTfAxes() {
  if (!state.settings.tf) return;
  context.lineWidth = 1.2;
  for (const frame of state.tf.keys()) {
    const pose = frameTransform(frame);
    if (!pose) continue;
    const origin = worldToScreen(pose.x, pose.y);
    const cos = Math.cos(pose.yaw);
    const sin = Math.sin(pose.yaw);
    const size = Math.max(0.12 * view.scale, 4);
    context.strokeStyle = 'rgba(255, 90, 90, 0.9)';
    context.beginPath();
    context.moveTo(origin.x, origin.y);
    context.lineTo(origin.x + cos * size, origin.y - sin * size);
    context.stroke();
    context.strokeStyle = 'rgba(90, 235, 120, 0.9)';
    context.beginPath();
    context.moveTo(origin.x, origin.y);
    context.lineTo(origin.x - sin * size, origin.y - cos * size);
    context.stroke();
    if (frame === 'map' || frame === 'odom' || view.scale >= 90) {
      context.fillStyle = 'rgba(190, 200, 215, 0.9)';
      context.font = '10px system-ui';
      context.fillText(frame, origin.x + 4, origin.y - 4);
    }
  }
}

// odom / odometry/filtered 위치와 방향 (Qt Viz의 분홍/하늘색 화살표).

// 위에서 본 메시: 메시 · 기울기마다 그림을 한 번 만들어 두고, 그릴 때는 자리와 방향 (yaw) 만 바꾼다 — 로봇이 여럿이어도 링크마다 drawImage 한 번이다
const topImages = new Map();
const meshIds = new WeakMap();  // 삼각형 배열 → 번호
let nextMeshId = 0;
function topImage(triangles, tilt, color) {
  if (!meshIds.has(triangles)) meshIds.set(triangles, nextMeshId++);
  const key = `${meshIds.get(triangles)}|${color}|${tilt.flat().map((value) => Math.round(value * 20))}`;  // 팔이 움직이면 약 3° 마다 새로 만든다
  let image = topImages.get(key);
  if (image) return image;
  let x0 = Infinity, x1 = -Infinity, y0 = Infinity, y1 = -Infinity;
  const faces = triangles.map((triangle) => {
    const p = triangle.map((v) => tilt.map((row) => row[0] * v[0] + row[1] * v[1] + row[2] * v[2]));
    for (const [x, y] of p) { x0 = Math.min(x0, x); x1 = Math.max(x1, x); y0 = Math.min(y0, y); y1 = Math.max(y1, y); }
    const [ux, uy, uz, vx, vy, vz] = [0, 1, 2].map((k) => p[1][k] - p[0][k]).concat([0, 1, 2].map((k) => p[2][k] - p[0][k]));
    const up = Math.abs(ux * vy - uy * vx) / (Math.hypot(uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx) || 1);
    return { p, z: p[0][2] + p[1][2] + p[2][2], shade: 0.4 + 0.6 * up };  // 위를 보는 면이 밝다
  }).sort((a, b) => a.z - b.z);
  const scale = Math.min(1000, 512 / Math.max(x1 - x0, y1 - y0, 1e-3));  // 1 mm 한 칸, 큰 메시는 512 칸까지
  const canvas = document.createElement('canvas');
  canvas.width = Math.ceil((x1 - x0) * scale) + 2;
  canvas.height = Math.ceil((y1 - y0) * scale) + 2;
  const paint = canvas.getContext('2d');
  for (const { p, shade } of faces) {
    paint.fillStyle = paint.strokeStyle = `rgb(${color.map((value) => Math.round(value * shade))})`;
    paint.beginPath();
    for (const [x, y] of p) paint.lineTo((x - x0) * scale + 1, (y1 - y) * scale + 1);
    paint.closePath();
    paint.fill();
    paint.stroke();  // 삼각형 사이 실금을 메운다
  }
  if (topImages.size > 400) topImages.clear();
  topImages.set(key, image = { canvas, scale, x0, y1 });
  return image;
}

function drawFromAbove(items, base, color, alpha) {
  context.save();
  context.globalAlpha = alpha;
  context.imageSmoothingQuality = 'medium';  // 멀리서 작게 그려도 자글거리지 않게
  for (const { transform: m, triangles, color: own } of [...items].sort((a, b) => a.transform[2][3] - b.transform[2][3])) {
    const yaw = Math.atan2(m[1][0], m[0][0]);
    const c = Math.cos(yaw), s = Math.sin(yaw);
    const image = topImage(triangles, [0, 1, 2].map((r) => [0, 1, 2].map((k) => (r === 0 ? c * m[0][k] + s * m[1][k] : r === 1 ? c * m[1][k] - s * m[0][k] : m[2][k]))), color ?? own);
    const [bc, bs] = [Math.cos(base.yaw), Math.sin(base.yaw)];
    const at = worldToScreen(base.x + bc * m[0][3] - bs * m[1][3], base.y + bs * m[0][3] + bc * m[1][3]);
    context.save();
    context.translate(at.x, at.y);
    context.rotate(-(base.yaw + yaw));
    context.scale(view.scale / image.scale, view.scale / image.scale);
    context.drawImage(image.canvas, image.x0 * image.scale - 1, -image.y1 * image.scale - 1);
    context.restore();
  }
  context.restore();
}

function drawRobotModel2d() {
  if (!state.settings.robot) return;
  const base = frameTransform('base_link');
  if (!base) return;
  const c = Math.cos(base.yaw);
  const s = Math.sin(base.yaw);
  const toScreen = (point) => worldToScreen(
      base.x + c * point[0] - s * point[1],
      base.y + s * point[0] + c * point[1]);
  const drawPrimitive2d = (primitive, fill, stroke) => {
    if (primitive.type === 'box') {
      // urdfPrimitives의 corners 순서: z가 +인 1,3,5,7이 위쪽 면이다.
      const top = [1, 3, 7, 5].map((index) => toScreen(primitive.corners[index]));
      context.beginPath();
      context.moveTo(top[0].x, top[0].y);
      for (const point of top.slice(1)) context.lineTo(point.x, point.y);
      context.closePath();
      context.fillStyle = fill;
      context.fill();
      context.strokeStyle = stroke;
      context.lineWidth = 1;
      context.stroke();
    } else if (primitive.type === 'cylinder') {
      const center = mat4Apply(primitive.transform, [0, 0, 0]);
      const screen = toScreen(center);
      context.beginPath();
      context.arc(screen.x, screen.y, Math.max(1, primitive.radius * view.scale), 0, Math.PI * 2);
      context.fillStyle = fill;
      context.fill();
      context.strokeStyle = stroke;
      context.lineWidth = 1;
      context.stroke();
    } else if (primitive.type === 'sphere') {
      const screen = toScreen(primitive.center);
      context.beginPath();
      context.arc(screen.x, screen.y, Math.max(1, primitive.radius * view.scale), 0, Math.PI * 2);
      context.fillStyle = fill;
      context.fill();
      context.strokeStyle = stroke;
      context.lineWidth = 1;
      context.stroke();
    }
  };
  if (state.settings.urdf_visual) drawFromAbove(host.urdfVisuals(), base, null, 1);  // 3D · MoveIt 과 같은 URDF 메시
  if (state.settings.urdf_collision) {
    for (const primitive of urdfPrimitives(null, false)) {
      drawPrimitive2d(primitive, 'rgba(255, 107, 107, 0.18)', '#ff6b6b');
    }
    drawFromAbove(urdfMeshItems(null, false), base, [255, 107, 107], 0.3);
  }
}

function drawRobot() {
  if (!state.settings.robot) return;
  const pose = robotPose();
  if (!pose) return;
  const screen = worldToScreen(pose.x, pose.y);
  context.save();
  context.translate(screen.x, screen.y);
  context.rotate(-pose.yaw);
  context.beginPath();
  context.moveTo(16, 0);
  context.lineTo(-10, -9);
  context.lineTo(-6, 0);
  context.lineTo(-10, 9);
  context.closePath();
  context.fillStyle = '#54d18c';
  context.fill();
  context.restore();
  if (state.settings.tf) {
    const size = 28;
    context.strokeStyle = '#ff6b6b';
    context.beginPath(); context.moveTo(screen.x, screen.y);
    context.lineTo(screen.x + Math.cos(pose.yaw) * size, screen.y - Math.sin(pose.yaw) * size);
    context.stroke();
    context.strokeStyle = '#6aa9ff';
    context.beginPath(); context.moveTo(screen.x, screen.y);
    context.lineTo(screen.x - Math.sin(pose.yaw) * size, screen.y - Math.cos(pose.yaw) * size);
    context.stroke();
  }
}

function draw3dRobot() {
  if (!state.settings.robot) return;
  const pose = robotPose();
  const transform = frameTransform('base_link') || { x: 0, y: 0, yaw: 0 };
  const c = Math.cos(transform.yaw);
  const s = Math.sin(transform.yaw);
  if (state.settings.urdf_visual) {
    const items = host.urdfVisuals();
    if (items.length === 0 && pose) draw3dBox(pose.x, pose.y, pose.yaw, 0.28, 0.24, 0.13, '#7f899b');
    draw3dMesh(items, transform);
    if (!items.some((item) => isArmLink(item.name))) {  // URDF 가 아직 없으면 팔은 선으로
      const points = [];
      for (const point of armPoints()) {
        const projected = project3d(transform.x + c * point.x - s * point.y,
                                   transform.y + s * point.x + c * point.y, (transform.z || 0) + point.z);
        if (projected) points.push(projected);
      }
      if (points.length > 1) {
        context3d.strokeStyle = '#d7dde8';
        context3d.lineWidth = 2;
        context3d.beginPath();
        context3d.moveTo(points[0].x, points[0].y);
        for (let i = 1; i < points.length; ++i) context3d.lineTo(points[i].x, points[i].y);
        context3d.stroke();
        context3d.fillStyle = '#9aa6b9';
        for (const point of points) {
          context3d.beginPath();
          context3d.arc(point.x, point.y, 3, 0, Math.PI * 2);
          context3d.fill();
        }
      }
    }
  }
  if (state.settings.urdf_collision) {
    // base + arm collision primitive 전부
    for (const primitive of urdfPrimitives(null, false)) {
      draw3dPrimitive(primitive, transform);
    }
    // mesh collision 은 반투명 빨강으로 겹쳐 보여준다
    const collisionMeshes = urdfMeshItems(null, false);
    if (collisionMeshes.length > 0) {
      draw3dMesh(collisionMeshes, transform, { color: [255, 107, 107], alpha: 0.30 });
    }
  }
}

function draw3dArm() {
  const arm = armPoints();
  if (arm.length === 0) return;
  const transform = frameTransform('base_link') || { x: 0, y: 0, yaw: 0 };
  const c = Math.cos(transform.yaw);
  const s = Math.sin(transform.yaw);
  const tcp = arm[arm.length - 1];
  const point = project3d(transform.x + c * tcp.x - s * tcp.y,
                          transform.y + s * tcp.x + c * tcp.y, (transform.z || 0) + tcp.z);
  if (!point) return;
  context3d.fillStyle = '#ffb36b';
  context3d.beginPath();
  context3d.arc(point.x, point.y, 5, 0, Math.PI * 2);
  context3d.fill();
}

function draw3dLinkAxes() {
  if (!state.settings.axes) return;
  const transform = frameTransform('base_link') || { x: 0, y: 0, yaw: 0 };
  const c = Math.cos(transform.yaw);
  const s = Math.sin(transform.yaw);
  for (const frame of urdfLinkFrames()) {
    if (frame.name === 'base_link') continue;
    const x = transform.x + c * frame.point[0] - s * frame.point[1];
    const y = transform.y + s * frame.point[0] + c * frame.point[1];
    const z = (transform.z || 0) + frame.point[2];
    const origin = project3d(x, y, z);
    if (!origin) continue;
    const axes = [
      [project3d(x + 0.03, y, z), '#ff6b6b'],
      [project3d(x, y + 0.03, z), '#54d18c'],
      [project3d(x, y, z + 0.03), '#6aa9ff'],
    ];
    context3d.lineWidth = 1;
    for (const [end, color] of axes) {
      if (!end) continue;
      context3d.strokeStyle = color;
      context3d.beginPath(); context3d.moveTo(origin.x, origin.y); context3d.lineTo(end.x, end.y); context3d.stroke();
    }
  }
}

function draw3dAxes() {
  if (!state.settings.axes) return;
  const origin = project3d(0, 0, 0);
  if (!origin) return;
  const axes = [
    [project3d(0.6, 0, 0), '#ff6b6b'],
    [project3d(0, 0.6, 0), '#54d18c'],
    [project3d(0, 0, 0.6), '#6aa9ff'],
  ];
  context3d.lineWidth = 2;
  for (const [point, color] of axes) {
    if (!point) continue;
    context3d.strokeStyle = color;
    context3d.beginPath();
    context3d.moveTo(origin.x, origin.y);
    context3d.lineTo(point.x, point.y);
    context3d.stroke();
  }
}

function draw3dJointAxes() {
  if (!state.settings.joint_axes) return;
  const transform = frameTransform('base_link') || { x: 0, y: 0, yaw: 0 };
  const c = Math.cos(transform.yaw);
  const s = Math.sin(transform.yaw);
  const toWorld = (point) => ({
    x: transform.x + c * point.x - s * point.y,
    y: transform.y + s * point.x + c * point.y,
    z: (transform.z || 0) + point.z,
  });
  context3d.lineWidth = 2;
  for (const joint of urdfJointAxes()) {
    const point = joint.point;
    const origin = project3d(toWorld(point).x, toWorld(point).y, toWorld(point).z);
    if (!origin) continue;
    const length = 0.05;
    const endPoint = {
      x: point.x + joint.axis.x * length,
      y: point.y + joint.axis.y * length,
      z: point.z + joint.axis.z * length,
    };
    const endWorld = toWorld(endPoint);
    const end = project3d(endWorld.x, endWorld.y, endWorld.z);
    if (!end) continue;
    context3d.strokeStyle = '#ff7bd5';
    context3d.beginPath();
    context3d.moveTo(origin.x, origin.y);
    context3d.lineTo(end.x, end.y);
    context3d.stroke();
  }
}

// 3D: TF 프레임 축 — 프레임의 높이 (z) 에 그린다. 바닥에 있는 프레임은 바닥에 묻히지 않게 4 cm 띄운다 (기울기는 보지 않는다).

function draw3dTfAxes() {
  if (!state.settings.tf) return;
  context3d.lineWidth = 1.4;
  for (const frame of state.tf.keys()) {
    const pose = frameTransform(frame);
    if (!pose) continue;
    const z = Math.max(pose.z || 0, 0.04);
    const origin = project3d(pose.x, pose.y, z);
    if (!origin) continue;
    const cos = Math.cos(pose.yaw);
    const sin = Math.sin(pose.yaw);
    const xEnd = project3d(pose.x + cos * 0.12, pose.y + sin * 0.12, z);
    const yEnd = project3d(pose.x - sin * 0.12, pose.y + cos * 0.12, z);
    if (xEnd) {
      context3d.strokeStyle = 'rgba(255, 90, 90, 0.9)';
      context3d.beginPath(); context3d.moveTo(origin.x, origin.y); context3d.lineTo(xEnd.x, xEnd.y); context3d.stroke();
    }
    if (yEnd) {
      context3d.strokeStyle = 'rgba(90, 235, 120, 0.9)';
      context3d.beginPath(); context3d.moveTo(origin.x, origin.y); context3d.lineTo(yEnd.x, yEnd.y); context3d.stroke();
    }
    if (frame === 'map' || frame === 'odom') {
      context3d.fillStyle = 'rgba(190, 200, 215, 0.9)';
      context3d.font = '11px system-ui';
      context3d.fillText(frame, origin.x + 4, origin.y - 4);
    }
  }
}

export function init(viewerHost) {
  bindHost(viewerHost);
  // 켜고 끄기 칸 (그리기 함수가 state.settings 로 읽는다) — tool 은 위쪽 도구 버튼
  host.addOverlay({ key: 'robot', topics: ['robot_description'], label: tr('srf-tf.tf.robot_model') });
  host.addOverlay({ key: 'urdf_visual', topics: ['robot_description'], label: tr('srf-tf.tf.urdf_visual'), tool: tr('srf-tf.tf.visual') });
  host.addOverlay({ key: 'urdf_collision', topics: ['robot_description'], label: tr('srf-tf.tf.urdf_collision'), tool: tr('srf-tf.tf.collision'), visible: false });
  host.addOverlay({ key: 'tf', topics: ['tf', 'tf_static'], label: tr('srf-tf.tf.tf_axes'), color: 'linear-gradient(90deg, #ff4040 33%, #40d040 33% 66%, #4080ff 66%)' });  // x 빨강 · y 초록 · z 파랑
  host.addOverlay({ key: 'axes', topics: ['tf', 'tf_static'], label: tr('srf-tf.tf.axes'), tool: tr('srf-tf.tf.axes') });
  host.addOverlay({ key: 'joint_axes', topics: ['joint_states'], label: tr('srf-tf.tf.joint_axes'), tool: tr('srf-tf.tf.joint_axes_2'), visible: false });
  // 그리는 순서는 코어에 있던 그대로 (TF 축 → … → 로봇 모델 → 위치 화살표)
  host.addOverlay({ order: 45, order3d: 30, draw2d: in2d(drawTfAxes), draw3d: in3d(() => { draw3dAxes(); draw3dTfAxes(); draw3dLinkAxes(); }) });
  host.addOverlay({ order: 80, order3d: 40, draw2d: in2d(() => { drawRobotModel2d(); drawRobot(); }), draw3d: in3d(() => { draw3dRobot(); draw3dJointAxes(); draw3dArm(); }) });
}
