/*****************************************************************
 * F32C 无刷电机云台 —— 位置闭环画圆 (USART3 TTL)
 *
 * 硬件连接:
 *   STM32F103C8T6            F32C 电机驱动板
 *   GND        —————        GND
 *   PB10(TX)   —————        RXD
 *   PB11(RX)   —————        TXD
 *   PA0        —————        用户按键(上拉, 按下启动画圆)
 *   电机 ID: X轴(pan)=1, Y轴(tilt)=2, 级联同串口。
 *
 * 严格照官方位置例程 MiniBalance.c 时序(已验证可动):
 *   1) 使能两电机 -> 多圈位置模式(带T型) -> 设运行速度(用出厂默认PID, 不碰PID命令!)
 *   2) 立即进主循环持续下发位置命令(与例程一致, 不等待/不空闲, 否则电机掉使能)
 *   3) PA0 仅在循环里切换"保持0" / "画圆", 命令始终在发
 * 注意: 官方例程全程未调用 SetSpeedPID / ClearAngle, 本职代码曾因 PID 帧格式错误
 *       把 KP 写成 0 导致电机无力矩, 此处去掉这两个调用。
 *****************************************************************/
#include "stm32f10x.h"
#include "sys.h"
#include "usart.h"
#include "delay.h"
#include "control.h"

/* 兼容参考例程 USART2 中断引用的全局量(本项目用 USART3, 不会被改写) */
int motor1_Current_Speed = 0;
int motor2_Current_Speed = 0;

int main(void)
{
    u8 dummy = 0;
    u16 loop = 0;
    char dbg[64];
    int  len;

    MY_NVIC_PriorityGroupConfig(2);
    delay_init();
    JTAG_Set(JTAG_SWD_DISABLE);
    JTAG_Set(SWD_ENABLE);

    uart_init(115200);              /* USART1: 调试打印 */
    uart3_init(115200);             /* USART3: F32C TTL */
    PA0_Init();                     /* PA0 按键 */
    USART1_SEND((u8*)"F32C Pos Circle (press PA0 to start)\r\n", 38);

    delay_ms(1500);                 /* 等电机启动(与例程一致: 同上时电等1.5s) */

    USART3_SEND(&dummy, 1);         /* 激活串口, 避免首字节丢失 */
    delay_ms(5);

    /* === 初始化时序严格照官方例程(不碰 PID / 不清零) === */
    /* 1) 使能 */
    F32C_Enable(MOTOR_X_ID);  delay_ms(1);
    F32C_Enable(MOTOR_Y_ID);  delay_ms(1);
    /* 2) 多圈位置模式(带T型) */
    F32C_SetMode(MOTOR_X_ID, POS_MODE);  delay_ms(1);
    F32C_SetMode(MOTOR_Y_ID, POS_MODE);  delay_ms(1);
    /* 3) 设运行速度(轨迹速度, 必须非0; 用出厂默认PID) */
    F32C_SetSpeed(MOTOR_X_ID, POS_RUN_SPEED);  delay_ms(10);
    F32C_SetSpeed(MOTOR_Y_ID, POS_RUN_SPEED);  delay_ms(1);

    Circle_Init();
    g_run = 0;
    USART1_SEND((u8*)"INIT done. Holding at 0. Press PA0 to draw.\r\n", 42);

    /* === 主循环: 持续下发位置命令(与例程一致, 命令不断) ===
     * PA0 未按时目标保持 0(电机停在0°, 不动但链路有心跳);
     * PA0 按下后切换为圆轨迹目标。 */
    while(1)
    {
        if(PA0_Pressed()) g_run = 1;

        if(g_run) Circle_Update();
        else { MotorX_TPos = 0; MotorY_TPos = 0; }

        /* 下发两轴目标位置(每轴间隔10ms, 与例程一致) */
        F32C_SetPosition(MOTOR_X_ID, MotorX_TPos);  delay_ms(10);
        F32C_SetPosition(MOTOR_Y_ID, MotorY_TPos);  delay_ms(10);

        /* 每 ~10 次循环打印一次调试(位置反馈需接 PB11 RX, 否则 pX/pY=0) */
        if(g_run && (++loop >= 10))
        {
            loop = 0;
            F32C_RequestFeedback(MOTOR_X_ID, 1);   /* 1=总角度 */
            delay_ms(5);
            F32C_RequestFeedback(MOTOR_Y_ID, 1);
            delay_ms(5);
            F32C_ParseFeedback();
            len = sprintf(dbg,
                "tX=%5d tY=%5d | pX=%5d pY=%5d\r\n",
                MotorX_TPos, MotorY_TPos,
                motor1_current_pos, motor2_current_pos);
            USART1_SEND((u8*)dbg, (u8)len);
        }
    }
}
