import { t } from 'srf-viz/i18n';
import { JointAxes } from './JointAxes.ts';
import { LinkAxes } from './LinkAxes.ts';
import { RobotArrow } from './RobotArrow.ts';
import { RobotFromAbove } from './RobotFromAbove.ts';
import { RobotModel3d } from './RobotModel3d.ts';
import { TfAxes } from './TfAxes.ts';

/**
 * TF · 로봇 모델 표시 (srf-tf): TF 프레임 축, URDF 로봇 모델 (visual · collision · 링크 축 · 관절 축), 로봇 위치 화살표. 패널은 없다.
 * TF 버퍼와 URDF 해석은 srf-viz 코어가 가진다 (tf · tf_static · robot_description · joint_states 를 코어가 받고, 다른 패널도 쓴다).
 * 여기서는 그리기만 한다. 켜고 끄기 key: robot · urdf_visual · urdf_collision · tf · axes · joint_axes (MoveIt 패널도 읽는다)
 */
export class TfPlugin implements SrfViz.PluginDefinition {
  readonly overlays: SrfViz.Overlay[];

  constructor(host: SrfViz.Host) {
    const tfAxes = new TfAxes(host), linkAxes = new LinkAxes(host), jointAxes = new JointAxes(host);
    const above = new RobotFromAbove(host), arrow = new RobotArrow(host), model = new RobotModel3d(host);
    this.overlays = [
      // 켜고 끄기 칸 — tool 은 위쪽 도구 버튼
      { key: 'robot', topics: ['robot_description'], label: t('srf-tf.tf.robot_model') },
      { key: 'urdf_visual', topics: ['robot_description'], label: t('srf-tf.tf.urdf_visual'), tool: t('srf-tf.tf.visual') },
      { key: 'urdf_collision', topics: ['robot_description'], label: t('srf-tf.tf.urdf_collision'), tool: t('srf-tf.tf.collision'), visible: false },
      { key: 'tf', topics: ['tf', 'tf_static'], label: t('srf-tf.tf.tf_axes'), color: 'linear-gradient(90deg, #ff4040 33%, #40d040 33% 66%, #4080ff 66%)' },  // x 빨강 · y 초록 · z 파랑
      { key: 'axes', topics: ['tf', 'tf_static'], label: t('srf-tf.tf.axes'), tool: t('srf-tf.tf.axes') },
      { key: 'joint_axes', topics: ['joint_states'], label: t('srf-tf.tf.joint_axes'), tool: t('srf-tf.tf.joint_axes_2'), visible: false },
      // 그리는 차례: TF 축 → … → 로봇 모델 → 위치 화살표
      {
        order: 45, order3d: 30,
        draw2d: (context, info) => tfAxes.draw2d(context, info),
        draw3d: (context, info) => { linkAxes.drawMap(context, info); tfAxes.draw3d(context, info); linkAxes.draw(context, info); },
      },
      {
        order: 80, order3d: 40,
        draw2d: (context, info) => { above.draw(context, info); arrow.draw(context, info); },
        draw3d: (context, info) => { model.draw(context, info); jointAxes.draw(context, info); model.drawTip(context, info); },
      },
    ];
  }
}
