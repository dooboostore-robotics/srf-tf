type Triangles = ReturnType<SrfViz.Host['urdfVisuals']>[number]['triangles'];
/** scale: 그림의 칸 / m, (x0, y1): 그림의 왼쪽 위 */
interface TopImage { canvas: HTMLCanvasElement; scale: number; x0: number; y1: number }

const MOST = 400;

/** 위에서 본 메시의 그림: 메시 · 기울기 · 색마다 한 번 만들어 두고, 그리는 쪽은 자리와 방향 (yaw) 만 바꾼다 — 로봇이 여럿이어도 링크마다 drawImage 한 번이다 */
export class TopImages {
  private readonly made = new Map<string, TopImage>();
  private readonly ids = new WeakMap<Triangles, number>();  // 삼각형 배열 → 번호
  private nextId = 0;

  constructor(private readonly document: Document) {}

  /** tilt: yaw 를 뺀 회전 */
  of(triangles: Triangles, tilt: number[][], color: number[]) {
    if (!this.ids.has(triangles)) this.ids.set(triangles, this.nextId++);
    const key = `${this.ids.get(triangles)}|${color}|${tilt.flat().map((value) => Math.round(value * 20))}`;  // 팔이 움직이면 약 3° 마다 새로 만든다
    let image = this.made.get(key);
    if (image) return image;
    if (this.made.size > MOST) this.made.clear();
    this.made.set(key, image = this.paint(triangles, tilt, color));
    return image;
  }

  private paint(triangles: Triangles, tilt: number[][], color: number[]): TopImage {
    let x0 = Infinity, x1 = -Infinity, y0 = Infinity, y1 = -Infinity;
    const faces = triangles.map((triangle) => {
      const p = triangle.map((v) => tilt.map((row) => row[0] * v[0] + row[1] * v[1] + row[2] * v[2]));
      for (const [x, y] of p) { x0 = Math.min(x0, x); x1 = Math.max(x1, x); y0 = Math.min(y0, y); y1 = Math.max(y1, y); }
      const [ux, uy, uz, vx, vy, vz] = [0, 1, 2].map((k) => p[1][k] - p[0][k]).concat([0, 1, 2].map((k) => p[2][k] - p[0][k]));
      const up = Math.abs(ux * vy - uy * vx) / (Math.hypot(uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx) || 1);
      return { p, z: p[0][2] + p[1][2] + p[2][2], shade: 0.4 + 0.6 * up };  // 위를 보는 면이 밝다
    }).sort((a, b) => a.z - b.z);
    const scale = Math.min(1000, 512 / Math.max(x1 - x0, y1 - y0, 1e-3));  // 1 mm 한 칸, 큰 메시는 512 칸까지
    const canvas = this.document.createElement('canvas');
    canvas.width = Math.ceil((x1 - x0) * scale) + 2;
    canvas.height = Math.ceil((y1 - y0) * scale) + 2;
    const paint = canvas.getContext('2d')!;
    for (const { p, shade } of faces) {
      paint.fillStyle = paint.strokeStyle = `rgb(${color.map((value) => Math.round(value * shade))})`;
      paint.beginPath();
      for (const [x, y] of p) paint.lineTo((x - x0) * scale + 1, (y1 - y) * scale + 1);
      paint.closePath();
      paint.fill();
      paint.stroke();  // 삼각형 사이 실금을 메운다
    }
    return { canvas, scale, x0, y1 };
  }
}
