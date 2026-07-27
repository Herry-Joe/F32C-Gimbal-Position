/***********************************************
公司：轮趣科技(东莞)有限公司
品牌：WHEELTEC
官网：wheeltec.net
淘宝店铺：shop114407458.taobao.com 
速卖通: https://minibalance.aliexpress.com/store/4455017
版本：V1.0
修改时间：2022-09-01

Brand: WHEELTEC
Website: wheeltec.net
Taobao shop: shop114407458.taobao.com 
Aliexpress: https://minibalance.aliexpress.com/store/4455017
Version: V1.0
Update：2022-09-01

All rights reserved
***********************************************/
#ifndef __USART_H
#define __USART_H
#include "stdio.h"	
#include "sys.h" 
#define RECEIVE_DATA_SIZE 11             //接收的数组大小
#define FRAME_HEADER      0X7B          //帧头
#define FRAME_tail        0X7D          //帧尾
typedef struct _RECEIVE_DARA_
{
	u8 buffer[RECEIVE_DATA_SIZE];
	unsigned char PC_buffer[12];
}RECEIVE_DATA;
extern u8 Send_Data[12];

void uart_init(u32 bound);
void usart1_send(u8 data);
u8 CRC_Sum(unsigned char Count_Number);
float Speed_transition(u8 High,u8 Low);
u32 Position_transition(u8 High,u8 Low);
float SPeed_transition(u8 High,u8 Low);
float Angle_transition(u8 High,u8 Low);
float Baud_transition(u8 High,u8 middle,u8 Low);
void uart3_init(u32 bound);
void USART3_SEND(u8* data,u8 len);
/* ===== F32C 无刷电机驱动 (WHEELTEC TTL 协议, 走 USART3) ===== */
void F32C_Enable(u8 id);                       // 使能电机
void F32C_SetMode(u8 id, u16 mode);            // 设置控制模式 (1=多圈位置T型)
void F32C_SetPosition(u8 id, int32_t pos);     // 目标位置(有符号, ×10, 1单位=0.1°)
void F32C_SetSpeed(u8 id, int rpm);            // 设置"到达目标位置的运行速度"(有符号 RPM, 位置模式必需!)
void F32C_ClearAngle(u8 id);                   // 多圈角度清零(归零基准)
void F32C_RequestFeedback(u8 id, u8 type);     // 请求反馈 (0=速度 1=总角度)
void F32C_SetSpeedPID(u8 id, u8 kp, u8 ki);    // 设置速度环 PID (0~256)
u8   F32C_ParseFeedback(void);                 // 解析 USART3 回传的反馈帧, 更新当前位置
extern volatile int motor1_current_pos;        // 电机1 当前位置(0.1°单位, 来自反馈)
extern volatile int motor2_current_pos;        // 电机2 当前位置(0.1°单位, 来自反馈)
extern volatile u32 f32c_rx_total;             // 调试: USART3 收到总字节数
extern volatile u32 f32c_rx_good;              // 调试: 成功解析帧数
extern volatile u32 f32c_rx_badcrc;            // 调试: 校验失败帧数
void data_transition(void);
void USART1_SEND(u8* data,u8 len);
u8 CRC_Sum1(unsigned char Count_Number);
void USART2_SEND(u8* data,u8 len);
u8 BCC_Sum1(u8* usart_data,unsigned char Count_Number);
void uart2_init(u32 bound);
void usart2_send(u8 data);
#endif


