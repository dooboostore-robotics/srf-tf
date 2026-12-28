// 웹 플러그인 (artifacts/viz/web/srf_tf.js) 이 그리는 자리를 손으로 센 답과 견준다: 기울어진 프레임의 축, 뿌리가 base_link 가 아닌 로봇.
//   node test_web.mjs <srf-viz 폴더> [srf_tf.js]
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { resolve } from 'node:path';

const viz = resolve(process.argv[2]);
const { state } = await import(viz + '/src/web/front/src/utils/state.ts');
const { applyTransforms, frameTransform, frameTransform3d } = await import(viz + '/src/web/front/src/utils/transforms.ts');
const built = readFileSync(process.argv[3] ?? new URL('../../artifacts/viz/web/srf_tf.js', import.meta.url), 'utf8').replaceAll('"/i18n.js"', '"data:text/javascript,export const t = (key) => key"');
const { plugins } = await import('data:text/javascript,' + encodeURIComponent(built));

const overlays = [], settings = {};
let links = [], models = [];
plugins.tf({
  addOverlay: (overlay) => overlays.push(overlay), settings, onTopic() {}, tfFrames: () => [...state.tf.keys()], frameTransform, frameTransform3d,
  robotPose: () => null, isArmLink: () => true, armPoints: () => [], urdfVisuals: () => [{ name: 'link' }], urdfLinkFrames: () => links.map((name) => ({ name, point: [0, 0, 0] })),
  draw: { mesh3d: (_, base) => models.push(base) },
}, { name: 'tf' });

const quaternion = (axis, angle) => ({ x: 0, y: 0, z: 0, [axis]: Math.sin(angle / 2), w: Math.cos(angle / 2) });
const link = (parent, child, [x, y, z], rotation = { x: 0, y: 0, z: 0, w: 1 }) => ({ header: { frame: parent }, child, translation: { x, y, z }, rotation });
const near = (is, want, what) => is.forEach((value, i) => assert.ok(Math.abs(value - want[i]) < 1e-9, `${what}: ${is.map((v) => v.toFixed(3))}, 답 ${want}`));
// 켠 표시만 그리고 선마다 [시작, 끝] 을 돌려준다. 점은 화면으로 옮기지 않고 그대로
function draw(on, which) {
  for (const key of Object.keys(settings)) delete settings[key];
  for (const key of on) settings[key] = true;
  const lines = [];
  const canvas = { beginPath() {}, stroke() {}, fill() {}, arc() {}, fillText() {}, moveTo: (p) => lines.push([p]), lineTo: (p) => lines.at(-1).push(p) };
  const info = { view: { scale: 1 }, worldToScreen: (x, y) => ({ x, y }), project3d: (x, y, z) => ({ x: [x, y, z], y: 0 }) };
  if (which === 'draw2d') Object.assign(canvas, { moveTo: (x, y) => lines.push([[x, y]]), lineTo: (x, y) => lines.at(-1).push([x, y]) });
  for (const overlay of overlays) overlay[which]?.(canvas, info);
  return lines;
}

// 터틀봇 꼴: 바닥의 몸 (1, 2) 이 왼쪽을 보고, 어깨는 앞으로 90° 누웠고 (x 둘레), 손은 그 어깨의 z 로 30 cm
applyTransforms([link('map', 'base_link', [1, 2, 0.1], quaternion('z', Math.PI / 2)), link('base_link', 'shoulder', [0, 0, 0.5], quaternion('x', Math.PI / 2)), link('shoulder', 'hand', [0, 0, 0.3])], state.tf);
const axes = draw(['tf'], 'draw3d');
assert.equal(axes.length, 6);
const L = 0.12;
[['base_link', [1, 2, 0.1], [0, 1, 0], [-1, 0, 0]],   // 기울지 않은 것
  ['shoulder', [1, 2, 0.6], [0, 1, 0], [0, 0, 1]],
  ['hand', [1.3, 2, 0.6], [0, 1, 0], [0, 0, 1]]].forEach(([name, at, x, y], i) => {
  near(axes[2 * i][0], at, name);
  near(axes[2 * i][1], at.map((v, k) => v + L * x[k]), name + ' x');
  near(axes[2 * i + 1][1], at.map((v, k) => v + L * y[k]), name + ' y');
});
near(draw(['tf'], 'draw2d')[4][0], [1.3, 2], 'hand (2D)');

// 뿌리가 base_link 가 아닌 로봇은 그 뿌리의 자리에 (Qt 는 링크마다 TF 로 놓는다)
const model = () => { models = []; draw(['robot', 'urdf_visual'], 'draw3d'); return models[0]; };
links = ['base_link', 'shoulder'];
near([model().x, model().y, model().yaw], [1, 2, Math.PI / 2], 'base_link 로봇');
state.tf.clear();
applyTransforms([link('map', 'world', [3, 4, 0.2])], state.tf);
links = ['world', 'arm'];
near([model().x, model().y, model().z], [3, 4, 0.2], 'world 로봇');
console.log('test_web ok');
