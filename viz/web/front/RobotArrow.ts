import { line } from './line.ts';

const AXIS_PX = 28;

/** 2D 지도에서 로봇의 자리와 방향 */
export class RobotArrow {
  constructor(private readonly host: SrfViz.Host) {}

  draw(context: CanvasRenderingContext2D, { worldToScreen }: SrfViz.View2d) {
    const { host } = this, pose = host.settings.robot ? host.robotPose() : null;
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
    if (!host.settings.tf) return;
    const c = Math.cos(pose.yaw) * AXIS_PX, s = Math.sin(pose.yaw) * AXIS_PX;
    context.strokeStyle = '#ff6b6b';
    line(context, screen, { x: screen.x + c, y: screen.y - s });
    context.strokeStyle = '#6aa9ff';
    line(context, screen, { x: screen.x - s, y: screen.y - c });
  }
}
