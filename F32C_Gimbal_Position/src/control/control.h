#ifndef _CONTROL_H
#define _CONTROL_H
#include "sys.h"

/*****************************************************************
 * 位置闭环画圆 (对照 F32C 使用手册 + 官方位置闭环例程)
 *
 * 关键协议 (手册 4.2 节):
 *   - 上电默认速度模式, 必须先切到位置模式才不会自己转。
 *   - 多圈绝对位置模式(带T型) MODE = 0x0001。
 *   - 目标位置 = 有符号 32 位, 放大十倍发送 (1 单位 = 0.1°)。
 *     例: 转到 36.0° 发送 360; -360° 发送 0xFFFFF1F0。
 *   - 多圈角度清零 FUNC=0x09: 把"已转过角度"归零 -> 上电基准 0。
 *   - 反馈 FUNC=0x0E: 00=速度, 01=转过总角度(×10)。
 *
 * 画圆: 两轴各发正交正弦/余弦绝对位置, 幅值 R (0.1°单位)。
 *   posX = R*sin(θ),  posY = R*cos(θ)  -> 平面圆。
 *****************************************************************/
#define MOTOR_X_ID    1         /* 云台 X 轴(pan) 电机 ID */
#define MOTOR_Y_ID    2         /* 云台 Y 轴(tilt) 电机 ID */

/* 位置模式参数 */
#define POS_MODE       0x0001   /* 多圈绝对位置(带T型轨迹规划) */

/* 圆轨迹: 半径(0.1°单位) 与 角速度 */
#define CIRCLE_RADIUS  80       /* 单轴摆幅 80 = 8.0°, 小圆 */
#define CIRCLE_OMEGA   1.2f     /* 圆角速度 rad/s, 周期 T=2π/ω≈5.2s (慢) */
#define CONTROL_DT    0.010f    /* 位置刷新周期 10ms (100Hz, 电机建议 100~200Hz) */

/* 速度环 PID (位置模式下决定走到位的速度/加减速, 负载重可调大 KP) */
#define SPEED_KP       40
#define SPEED_KI       20

/* 位置模式"运行速度" —— 电机以多快到达目标位置, 必须非 0, 否则不走动!
 * 画圆峰值角速度约 1.6RPM, 这里给 100RPM 留足余量, 电机平滑跟踪。 */
#define POS_RUN_SPEED  100

#define TIM1_ARR       7199     /* TIM1: 72MHz/7200/7200? 用 10ms 中断做节拍(本工程用主循环 delay 即可) */
#define TIM1_PSC       99

/* 相位步增(单位 1/65536 圈) */
#define PHASE_STEP     ((uint16_t)(CIRCLE_OMEGA * CONTROL_DT / (2.0f * PI) * 65536.0f))

#define PI             3.14159265358979f

extern volatile int  MotorX_TPos;      /* X 轴目标位置(0.1°单位, 有符号) */
extern volatile int  MotorY_TPos;      /* Y 轴目标位置(0.1°单位, 有符号) */
extern volatile u8   g_run;            /* 1=已开始画圆(PA0 按下后置位) */

void Circle_Init(void);
void Circle_Update(void);
void PA0_Init(void);
u8   PA0_Pressed(void);   /* 返回 1=检测到一次按键(下降沿) */

#endif
