import { line } from './line.ts';

const X_COLOR = 'rgba(255, 90, 90, 0.9)', Y_COLOR = 'rgba(90, 235, 120, 0.9)', NAME_COLOR = 'rgba(190, 200, 215, 0.9)';
const LENGTH = 0.12;  // m
const LOWEST = 0.04;  // m, 바닥에 있는 프레임은 바닥에 묻히지 않게 띄운다

/** 모든 TF 프레임의 x · y 축 (Qt Viz 와 같이). 기울어진 프레임은 기울어진 대로 */
export class TfAxes {
  constructor(private readonly host: SrfViz.Host) {}

  draw2d(context: CanvasRenderingContext2D, { view, worldToScreen }: SrfViz.View2d) {
    context.lineWidth = 1.2;
    for (const [frame, { r, t }] of this.frames()) {
      const origin = worldToScreen(t[0], t[1]), size = Math.max(LENGTH * view.scale, 4);
      context.strokeStyle = X_COLOR;
      line(context, origin, { x: origin.x + r[0] * size, y: origin.y - r[3] * size });
      context.strokeStyle = Y_COLOR;
      line(context, origin, { x: origin.x + r[1] * size, y: origin.y - r[4] * size });
      if (frame === 'map' || frame === 'odom' || view.scale >= 90) this.name(context, frame, origin, 10);
    }
  }

  /** 프레임의 높이 (z) 에 */
  draw3d(context: CanvasRenderingContext2D, { project3d }: SrfViz.View3d) {
    context.lineWidth = 1.4;
    for (const [frame, { r, t: [x, y, height] }] of this.frames()) {
      const z = Math.max(height, LOWEST), origin = project3d(x, y, z);
      if (!origin) continue;
      [X_COLOR, Y_COLOR].forEach((color, axis) => {
        const end = project3d(x + r[axis] * LENGTH, y + r[3 + axis] * LENGTH, z + r[6 + axis] * LENGTH);
        if (!end) return;
        context.strokeStyle = color;
        line(context, origin, end);
      });
      if (frame === 'map' || frame === 'odom') this.name(context, frame, origin, 11);
    }
  }

  private *frames() {
    if (!this.host.settings.tf) return;
    for (const frame of this.host.tfFrames()) {
      const at = this.host.frameTransform3d(frame);
      if (at) yield [frame, at] as const;
    }
  }

  private name(context: CanvasRenderingContext2D, frame: string, { x, y }: { x: number; y: number }, size: number) {
    context.fillStyle = NAME_COLOR;
    context.font = `${size}px system-ui`;
    context.fillText(frame, x + 4, y - 4);
  }
}
