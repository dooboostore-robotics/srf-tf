import { line } from './line.ts';
import { rootToWorld } from './robot_root.ts';

const COLORS = ['#ff6b6b', '#54d18c', '#6aa9ff'];  // x · y · z

/** 3D 의 축 (key axes): 지도의 원점과 URDF 링크마다. 방향은 고정 프레임의 것 */
export class LinkAxes {
  constructor(private readonly host: SrfViz.Host) {}

  /** 지도의 원점 */
  drawMap(context: CanvasRenderingContext2D, info: SrfViz.View3d) {
    if (this.host.settings.axes) this.axes(context, info, [0, 0, 0], 0.6, 2);
  }

  draw(context: CanvasRenderingContext2D, info: SrfViz.View3d) {
    if (!this.host.settings.axes) return;
    const toWorld = rootToWorld(this.host);
    for (const { name, point: [x, y, z] } of this.host.urdfLinkFrames()) if (name !== 'base_link') this.axes(context, info, toWorld(x, y, z), 0.03, 1);
  }

  private axes(context: CanvasRenderingContext2D, { project3d }: SrfViz.View3d, [x, y, z]: [number, number, number], length: number, width: number) {
    const origin = project3d(x, y, z);
    if (!origin) return;
    context.lineWidth = width;
    [project3d(x + length, y, z), project3d(x, y + length, z), project3d(x, y, z + length)].forEach((end, axis) => {
      if (!end) return;
      context.strokeStyle = COLORS[axis];
      line(context, origin, end);
    });
  }
}
