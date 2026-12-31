type Point = { x: number; y: number };

/** 지금의 strokeStyle · lineWidth 로 선 하나 */
export function line(context: CanvasRenderingContext2D, from: Point, to: Point) {
  context.beginPath();
  context.moveTo(from.x, from.y);
  context.lineTo(to.x, to.y);
  context.stroke();
}
