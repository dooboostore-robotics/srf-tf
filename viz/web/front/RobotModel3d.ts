import { robotRoot, rootToWorld } from './robot_root.ts';

/** 3D 의 로봇 모델: URDF 의 visual 과 collision */
export class RobotModel3d {
  constructor(private readonly host: SrfViz.Host) {}

  draw(context: CanvasRenderingContext2D, info: SrfViz.View3d) {
    const { host } = this, { settings } = host;
    if (!settings.robot) return;
    const root = robotRoot(host);
    if (settings.urdf_visual) {
      const items = host.urdfVisuals(), pose = host.robotPose();
      if (items.length === 0 && pose) host.draw.box3d(pose.x, pose.y, pose.yaw, 0.28, 0.24, 0.13, '#7f899b');
      host.draw.mesh3d(items, root);
      if (!items.some((item) => host.isArmLink(item.name))) this.armLines(context, info);  // URDF 가 아직 없으면 팔은 선으로
    }
    if (settings.urdf_collision) {
      for (const primitive of host.urdfPrimitives(null, false)) host.draw.primitive3d(primitive, root);
      const meshes = host.urdfMeshItems(null, false);  // 반투명 빨강으로 겹쳐 보인다
      if (meshes.length > 0) host.draw.mesh3d(meshes, root, { color: [255, 107, 107], alpha: 0.30 });
    }
  }

  /** 팔 끝 (TCP) 의 점 */
  drawTip(context: CanvasRenderingContext2D, { project3d }: SrfViz.View3d) {
    const tcp = this.host.armPoints().at(-1), point = tcp && project3d(...rootToWorld(this.host)(tcp.x, tcp.y, tcp.z));
    if (!point) return;
    context.fillStyle = '#ffb36b';
    context.beginPath();
    context.arc(point.x, point.y, 5, 0, Math.PI * 2);
    context.fill();
  }

  private armLines(context: CanvasRenderingContext2D, { project3d }: SrfViz.View3d) {
    const toWorld = rootToWorld(this.host), points = this.host.armPoints().map(({ x, y, z }) => project3d(...toWorld(x, y, z))).filter((point) => point !== null);
    if (points.length < 2) return;
    context.strokeStyle = '#d7dde8';
    context.lineWidth = 2;
    context.beginPath();
    points.forEach(({ x, y }, i) => (i ? context.lineTo(x, y) : context.moveTo(x, y)));
    context.stroke();
    context.fillStyle = '#9aa6b9';
    for (const { x, y } of points) {
      context.beginPath();
      context.arc(x, y, 3, 0, Math.PI * 2);
      context.fill();
    }
  }
}
