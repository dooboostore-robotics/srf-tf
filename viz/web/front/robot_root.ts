/** 로봇의 링크를 재는 자리: 뿌리 링크 (urdfLinkFrames 의 첫째: base_link, 없으면 world …) 의 TF */
export const robotRoot = (host: SrfViz.Host) => host.frameTransform(host.urdfLinkFrames()[0]?.name ?? 'base_link') || { x: 0, y: 0, z: 0, yaw: 0 };

/** 그 자리에서 잰 점 → 화면의 고정 프레임 */
export function rootToWorld(host: SrfViz.Host) {
  const root = robotRoot(host), c = Math.cos(root.yaw), s = Math.sin(root.yaw);
  return (x: number, y: number, z: number): [number, number, number] => [root.x + c * x - s * y, root.y + s * x + c * y, (root.z || 0) + z];
}
