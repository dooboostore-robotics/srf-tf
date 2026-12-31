import { line } from './line.ts';
import { rootToWorld } from './robot_root.ts';

const LENGTH = 0.05;  // m

/** URDF 관절이 도는 · 미는 축 (3D, key joint_axes) */
export class JointAxes {
  constructor(private readonly host: SrfViz.Host) {}

  draw(context: CanvasRenderingContext2D, { project3d }: SrfViz.View3d) {
    if (!this.host.settings.joint_axes) return;
    const toWorld = rootToWorld(this.host);
    context.lineWidth = 2;
    context.strokeStyle = '#ff7bd5';
    for (const { point: { x, y, z }, axis } of this.host.urdfJointAxes()) {
      const from = project3d(...toWorld(x, y, z)), to = project3d(...toWorld(x + axis.x * LENGTH, y + axis.y * LENGTH, z + axis.z * LENGTH));
      if (from && to) line(context, from, to);
    }
  }
}
