import { TopImages } from './TopImages.ts';

type Visuals = ReturnType<SrfViz.Host['urdfVisuals']>;
type Primitive = ReturnType<SrfViz.Host['urdfPrimitives']>[number];
type Base = { x: number; y: number; yaw: number };

const RED = [255, 107, 107];

/** 2D 지도에 위에서 본 로봇 모델: URDF 의 visual 과 collision (3D · MoveIt 과 같은 메시) */
export class RobotFromAbove {
  private readonly images: TopImages;

  constructor(private readonly host: SrfViz.Host) { this.images = new TopImages(host.window.document); }

  draw(context: CanvasRenderingContext2D, info: SrfViz.View2d) {
    const { host } = this, { settings } = host, base = settings.robot ? host.frameTransform('base_link') : null;
    if (!base) return;
    if (settings.urdf_visual) this.meshes(context, info, host.urdfVisuals(), base, null, 1);
    if (settings.urdf_collision) {
      for (const primitive of host.urdfPrimitives(null, false)) this.primitive(context, info, primitive, base);
      this.meshes(context, info, host.urdfMeshItems(null, false), base, RED, 0.3);
    }
  }

  /** color: null 이면 메시마다 자기 색 */
  private meshes(context: CanvasRenderingContext2D, { view, worldToScreen }: SrfViz.View2d, items: Visuals, base: Base, color: number[] | null, alpha: number) {
    const bc = Math.cos(base.yaw), bs = Math.sin(base.yaw);
    context.save();
    context.globalAlpha = alpha;
    context.imageSmoothingQuality = 'medium';  // 멀리서 작게 그려도 자글거리지 않게
    for (const { transform: m, triangles, color: own } of [...items].sort((a, b) => a.transform[2][3] - b.transform[2][3])) {
      const yaw = Math.atan2(m[1][0], m[0][0]), c = Math.cos(yaw), s = Math.sin(yaw);
      const tilt = [0, 1, 2].map((r) => [0, 1, 2].map((k) => (r === 0 ? c * m[0][k] + s * m[1][k] : r === 1 ? c * m[1][k] - s * m[0][k] : m[2][k])));
      const image = this.images.of(triangles, tilt, (color ?? own)!);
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

  private primitive(context: CanvasRenderingContext2D, { view, worldToScreen }: SrfViz.View2d, primitive: Primitive, base: Base) {
    const toScreen = ([x, y]: number[]) => {
      const c = Math.cos(base.yaw), s = Math.sin(base.yaw);
      return worldToScreen(base.x + c * x - s * y, base.y + s * x + c * y);
    };
    context.beginPath();
    if (primitive.type === 'box') {
      for (const corner of [1, 3, 7, 5]) {  // corners 는 z 가 + 인 1,3,5,7 이 위쪽 면이다
        const { x, y } = toScreen(primitive.corners[corner]);
        context.lineTo(x, y);
      }
      context.closePath();
    } else if (primitive.type === 'cylinder' || primitive.type === 'sphere') {
      const { x, y } = toScreen(primitive.type === 'sphere' ? primitive.center : this.host.mat4Apply(primitive.transform, [0, 0, 0]));
      context.arc(x, y, Math.max(1, primitive.radius * view.scale), 0, Math.PI * 2);
    } else return;
    context.fillStyle = 'rgba(255, 107, 107, 0.18)';
    context.fill();
    context.strokeStyle = '#ff6b6b';
    context.lineWidth = 1;
    context.stroke();
  }
}
