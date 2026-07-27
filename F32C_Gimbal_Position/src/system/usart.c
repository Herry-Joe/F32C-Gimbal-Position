/***********************************************
公司：轮趣科技(东莞)有限公司
品牌：WHEELTEC
官网：wheeltec.net
淘宝店铺：shop114407458.taobao.com 
速卖通: https://minibalance.aliexpress.com/store/4455017
版本：V1.0
修改时间：2022-09-05

Brand: WHEELTEC
Website: wheeltec.net
Taobao shop: shop114407458.taobao.com 
Aliexpress: https://minibalance.aliexpress.com/store/4455017
Version: V1.0
Update：2022-09-05

All rights reserved
***********************************************/
#include "sys.h"
#include "usart.h"
#include <stdint.h>
u8 Send_Data[12];
extern int Time_count;
RECEIVE_DATA Receive_Data;
#define CONTROL_DELAY		1000
#if SYSTEM_SUPPORT_OS
#include "includes.h"					//ucos 使用	  
#endif
//////////////////////////////////////////////////////////////////
//printf 重定向到 USART1
//推荐：在 Options for Target -> Target 中勾选 "Use MicroLIB"，
//      此时仅需重定义 fputc 即可（V5 / V6 均适用）。
//若未勾选 MicroLIB（V5 传统做法），用 #pragma import(__use_no_semihosting)
//关闭半主机模式，避免链接出错。
#if defined(__ARMCC_VERSION) && (__ARMCC_VERSION < 6000000)
//仅 V5 需要：关闭半主机
#pragma import(__use_no_semihosting)
#endif
//标准库需要的支持函数
struct __FILE
{
	int handle;
};

FILE __stdout;
//定义_sys_exit()以避免使用半主机模式（仅 V5 需要）
#if defined(__ARMCC_VERSION) && (__ARMCC_VERSION < 6000000)
_sys_exit(int x)
{
	x = x;
}
#endif
//重定义fputc函数
int fputc(int ch, FILE *f)
{
	(void)f;
	while((USART1->SR&0X40)==0);
	USART1->DR = (u8) ch;
	return ch;
}
//GCC / newlib-nano 下 printf 走 _write 而非 fputc，这里重定向到 USART1
//（Keil/ARMCC 走 fputc，不需要此函数）
#if !defined(__ARMCC_VERSION)
__attribute__((used)) int _write(int fd, char *ptr, int len)
{
	int i;
	(void)fd;
	for(i = 0; i < len; i++)
	{
		while((USART1->SR & 0X40) == 0);
		USART1->DR = (u8) ptr[i];
	}
	return len;
}
#endif


/**************************************************************************
Function: Serial port 1 initialization
Input   : bound：Baud rate
Output  : none
函数功能：串口1初始化
入口参数：bound：波特率
返回  值：无
**************************************************************************/
void uart_init(u32 bound)
{
  //GPIO端口设置
  GPIO_InitTypeDef GPIO_InitStructure;
	USART_InitTypeDef USART_InitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;
	 
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1|RCC_APB2Periph_GPIOA, ENABLE);	//使能USART1，GPIOA时钟
  
	//USART1_TX   GPIOA.9
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9; //PA.9
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;	//复用推挽输出
  GPIO_Init(GPIOA, &GPIO_InitStructure);//初始化GPIOA.9
   
  //USART1_RX	  GPIOA.10初始化
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;//PA10
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;//浮空输入
  GPIO_Init(GPIOA, &GPIO_InitStructure);//初始化GPIOA.10  
   //USART 初始化设置

	//Usart1 NVIC 配置
    NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority=1 ;//抢占优先级1
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;		//子优先级1
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			//IRQ通道使能
	NVIC_Init(&NVIC_InitStructure);	//根据指定的参数初始化VIC寄存器
	
	
	USART_InitStructure.USART_BaudRate = bound;//串口波特率
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;//字长为8位数据格式
	USART_InitStructure.USART_StopBits = USART_StopBits_1;//一个停止位
	USART_InitStructure.USART_Parity = USART_Parity_No;//无奇偶校验位
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;//无硬件数据流控制
	USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;	//收发模式

    USART_Init(USART1, &USART_InitStructure); //初始化串口1
    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);//开启串口接收中断
    USART_Cmd(USART1, ENABLE);                    //使能串口1 
}
u8 usart2_receive_data[10];
/**************************************************************************
Function: Serial port 1 initialization
Input   : bound：Baud rate
Output  : none
函数功能：串口1初始化
入口参数：bound：波特率
返回  值：无
**************************************************************************/
void uart2_init(u32 bound)
{
  //GPIO端口设置
  GPIO_InitTypeDef GPIO_InitStructure;
	USART_InitTypeDef USART_InitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;
	 DMA_InitTypeDef DMA_InitStructure; 
	
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);	//使能GPIOA时钟
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);	//使能USART2
    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA1,ENABLE);
	
	//USART1_TX   GPIOA.9
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2; //PA.9
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;	//复用推挽输出
  GPIO_Init(GPIOA, &GPIO_InitStructure);//初始化GPIOA.9
   
  //USART1_RX	  GPIOA.10初始化
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3;//PA10
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;//浮空输入
  GPIO_Init(GPIOA, &GPIO_InitStructure);//初始化GPIOA.10  
   //USART 初始化设置

	
	
	USART_InitStructure.USART_BaudRate = bound;//串口波特率
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;//字长为8位数据格式
	USART_InitStructure.USART_StopBits = USART_StopBits_1;//一个停止位
	USART_InitStructure.USART_Parity = USART_Parity_No;//无奇偶校验位
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;//无硬件数据流控制
	USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;	//收发模式
	USART_Init(USART2, &USART_InitStructure);

    DMA_DeInit(DMA1_Channel6);
	DMA_InitStructure.DMA_BufferSize = 10;//接收最大长度威47字节
	DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralSRC;//串口接收，外设到内存
	DMA_InitStructure.DMA_M2M = DMA_M2M_Disable;
	DMA_InitStructure.DMA_MemoryBaseAddr = (u32)usart2_receive_data;
	DMA_InitStructure.DMA_MemoryDataSize = 	DMA_MemoryDataSize_Byte;
	DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;
	DMA_InitStructure.DMA_Mode = DMA_Mode_Normal;
	DMA_InitStructure.DMA_PeripheralBaseAddr = (u32)(&USART2->DR);
	DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;
	DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
	DMA_InitStructure.DMA_Priority = DMA_Priority_High;
	DMA_Init(DMA1_Channel6,&DMA_InitStructure);
	DMA_ClearFlag(DMA1_FLAG_TC6);
	DMA_Cmd(DMA1_Channel6,ENABLE);
    
	//Usart1 NVIC 配置
    NVIC_InitStructure.NVIC_IRQChannel = USART2_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority=1 ;//抢占优先级1
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;		//子优先级1
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			//IRQ通道使能
	NVIC_Init(&NVIC_InitStructure);	//根据指定的参数初始化VIC寄存器
	
	
    USART_ITConfig(USART2, USART_IT_IDLE, ENABLE);//开启串口接收中断
	USART_DMACmd(USART2,USART_DMAReq_Rx,ENABLE);
    USART_Cmd(USART2, ENABLE);                    //使能串口1 
}



/**************************************************************************
Function: Serial port 1 sends data
Input   : The data to send
Output  : none
函数功能：串口1发送数据
入口参数：要发送的数据
返回  值：无
**************************************************************************/
void usart1_send(u8 data)
{
	USART1->DR = data;
	while((USART1->SR&0x40)==0);	
}

/**************************************************************************
Function: Serial port 1 sends data
Input   : none
Output  : none
函数功能：串口1发送数据
入口参数：无
返回  值：无
**************************************************************************/
void USART1_SEND(u8* data,u8 len)
{
     u8 i = 0;	
	for(i=0; i<len; i++)
	{
		usart1_send(data[i]);
	}
}

/**************************************************************************
Function: Serial port 1 sends data
Input   : The data to send
Output  : none
函数功能：串口1发送数据
入口参数：要发送的数据
返回  值：无
**************************************************************************/
void usart2_send(u8 data)
{
	USART2->DR = data;
	while((USART2->SR&0x40)==0);	
}

/**************************************************************************
Function: Serial port 1 sends data
Input   : none
Output  : none
函数功能：串口1发送数据
入口参数：无
返回  值：无
**************************************************************************/
void USART2_SEND(u8* data,u8 len)
{
     u8 i = 0;	
	for(i=0; i<len; i++)
	{
		usart2_send(data[i]);
	}
}



/***********************************************************
Function: Calculates the check bits of data to be received
Inpuut  : Count_Number:the first few digits of a check;
Output  : Check result
函数功能：计算接收数据的校验结果
入口参数：校验的前几位
返回值  ：校验结果
*************************************************************/
u8 BCC_Sum1(u8* usart_data,unsigned char Count_Number)
{
    unsigned char crc_sum = 0,k;	
	for(k=0;k<Count_Number;k++)
	{
		
		crc_sum=crc_sum^usart_data[k];
	}
	return crc_sum;
}


/***************************************************************************
Function:Serial port 1 receives interrupted
Input   :none
Output  :none
函数功能：串口1接收中断
入口参数：无
返回  值：无
***************************************************************************/
void USART1_IRQHandler(void)
{
	u8 Usart1_Receive;
	static u8 Count=0;
	if(USART_GetITStatus(USART1,USART_IT_RXNE)!=RESET)
	{
	 	Usart1_Receive=USART_ReceiveData(USART1);//读取数据
		USART_ClearITPendingBit(USART1,USART_IT_RXNE);

	}
}

/***************************************************************************
Function:Serial port 1 receives interrupted
Input   :none
Output  :none
函数功能：串口1接收中断
入口参数：无
返回  值：无
***************************************************************************/
void USART2_IRQHandler(void)
{
	u8 Usart2_Receive;
	if(USART_GetITStatus(USART2,USART_IT_IDLE)!=RESET)
	{
		Usart2_Receive=USART_ReceiveData(USART2);//读取数据	
		DMA_Cmd(DMA1_Channel6,DISABLE);
		if(usart2_receive_data[7]==BCC_Sum1(usart2_receive_data,7))
		{		
			
			if(usart2_receive_data[1]==0x01)
			{	
				if(usart2_receive_data[2] == 0x00)//反馈数据类型
		           motor1_Current_Speed = (usart2_receive_data[3]<<24)+(usart2_receive_data[4]<<16)+(usart2_receive_data[5]<<8)+usart2_receive_data[6];
			}
			if(usart2_receive_data[1]==0x02)
			{	
				if(usart2_receive_data[2] == 0x00)
		           motor2_Current_Speed = (usart2_receive_data[3]<<24)+(usart2_receive_data[4]<<16)+(usart2_receive_data[5]<<8)+usart2_receive_data[6];
			}
		}
		USART1_SEND(usart2_receive_data,9);	
		DMA_SetCurrDataCounter(DMA1_Channel6,10);
	    DMA_Cmd(DMA1_Channel6,ENABLE);
	}
}

/******************************************************************************
 * F32C 无刷电机驱动 (WHEELTEC TTL 协议) —— 使用 USART3 (PB10=TX, PB11=RX)
 * 帧格式: 0x7A, ID, FUNC, [payload], BCC, 0x7B
 *   BCC = 前面所有字节(0x7A..最后一个payload)的异或(XOR)
 * 速度指令 FUNC=0x01, payload = 速度高8位, 速度低8位 (signed 16-bit, 单位 RPM)
 ******************************************************************************/
#define F32C_HEADER  0x7A
#define F32C_TAIL    0x7B

volatile int motor1_current_pos = 0;   /* 电机1 当前位置(0.1°单位, 来自反馈) */
volatile int motor2_current_pos = 0;   /* 电机2 当前位置(0.1°单位, 来自反馈) */

/* USART3 RX 环形缓冲 (接收电机反馈) */
#define F32C_RX_LEN   64
static volatile u8  f32c_rx_buf[F32C_RX_LEN];
static volatile u8  f32c_rx_head = 0;
static volatile u8  f32c_rx_tail = 0;
/* 反馈解析状态机 */
static u8  f32c_fb[9];
static u8  f32c_fb_idx = 0;
static u8  f32c_fb_state = 0;

/* 调试统计: 收到字节数 / 解析成功帧数 / 校验失败帧数 */
volatile u32 f32c_rx_total  = 0;
volatile u32 f32c_rx_good   = 0;
volatile u32 f32c_rx_badcrc = 0;

/* 组装并发送一帧: header, id, func, payload..., BCC, tail */
static void F32C_SendFrame(u8 id, u8 func, u8* payload, u8 plen)
{
    u8 buf[12];
    u8 i, bcc = 0, len = 3 + plen;
    buf[0] = F32C_HEADER;
    buf[1] = id;
    buf[2] = func;
    for(i = 0; i < plen; i++) buf[3 + i] = payload[i];
    for(i = 0; i < len; i++) bcc ^= buf[i];   /* BCC = XOR(前 len 字节) */
    buf[len]     = bcc;
    buf[len + 1] = F32C_TAIL;
    USART3_SEND(buf, len + 2);
}

void uart3_init(u32 bound)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3, ENABLE);

    /* PB10 -> TX (复用推挽), PB11 -> RX (浮空输入) */
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    USART_InitStructure.USART_BaudRate = bound;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USART3, &USART_InitStructure);

    /* 开启 RX 中断以便接收速度反馈 */
    USART_ITConfig(USART3, USART_IT_RXNE, ENABLE);
    NVIC_InitStructure.NVIC_IRQChannel = USART3_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 2;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    USART_Cmd(USART3, ENABLE);
}

void USART3_SEND(u8* data, u8 len)
{
    u8 i;
    for(i = 0; i < len; i++)
    {
        USART3->DR = data[i];
        while((USART3->SR & 0x40) == 0);
    }
}

void USART3_IRQHandler(void)
{
    if(USART_GetITStatus(USART3, USART_IT_RXNE) != RESET)
    {
        u8 c = USART_ReceiveData(USART3);
        f32c_rx_buf[f32c_rx_head] = c;
        f32c_rx_head = (f32c_rx_head + 1) & (F32C_RX_LEN - 1);
        f32c_rx_total++;
        USART_ClearITPendingBit(USART3, USART_IT_RXNE);
    }
}

void F32C_Enable(u8 id)
{
    F32C_SendFrame(id, 0x06, 0, 0);   /* FUNC=0x06 使能, 无 payload (5字节帧) */
}

/* 模式选择 FUNC=0x00: payload = 模式(16位). 1=多圈位置(T型) */
void F32C_SetMode(u8 id, u16 mode)
{
    u8 payload[2];
    payload[0] = (u8)(mode >> 8);     /* 高8位 */
    payload[1] = (u8)(mode & 0xFF);   /* 低8位 */
    F32C_SendFrame(id, 0x00, payload, 2);
}

/* 目标位置 FUNC=0x02: 32位有符号, 放大十倍(1单位=0.1°).
 * 多圈位置模式下坐标为"已转过总角度", 上电清零后从 0 起算。 */
void F32C_SetPosition(u8 id, int32_t pos)
{
    u8 payload[4];
    payload[0] = (u8)((u32)pos >> 24);
    payload[1] = (u8)((u32)pos >> 16);
    payload[2] = (u8)((u32)pos >> 8);
    payload[3] = (u8)((u32)pos & 0xFF);
    F32C_SendFrame(id, 0x02, payload, 4);
}

/* 运行速度 FUNC=0x01: payload = 速度高8位, 速度低8位 (signed 16-bit, 单位 RPM)
 * 位置模式下这是"到达目标位置的运行速度", 必须先设为非 0 值, 否则电机不走动!
 * (手册: 位置模式"可以设定电机到达目标位置的速度"; 官方例程进位置循环前先 F32C_Speed(id,50)) */
void F32C_SetSpeed(u8 id, int rpm)
{
    u8 payload[2];
    int16_t v = (int16_t)rpm;
    if(v >  1000) v =  1000;          /* 电机最大 1000RPM */
    if(v < -1000) v = -1000;
    payload[0] = (u8)(v >> 8);        /* 高8位 */
    payload[1] = (u8)(v & 0xFF);      /* 低8位 (负数即补码) */
    F32C_SendFrame(id, 0x01, payload, 2);
}

/* 多圈角度清零 FUNC=0x09: 把"已转过角度"归零 -> 上电基准 0 */
void F32C_ClearAngle(u8 id)
{
    F32C_SendFrame(id, 0x09, 0, 0);
}

/* 速度环 PID FUNC=0x0F(KP)/0x10(KI): payload = 00 KP/KI */
void F32C_SetSpeedPID(u8 id, u8 kp, u8 ki)
{
    u8 payload[2];
    payload[0] = 0x00; payload[1] = kp;
    F32C_SendFrame(id, 0x0F, payload, 2);   /* 速度环 KP */
    payload[0] = 0x00; payload[1] = ki;
    F32C_SendFrame(id, 0x10, payload, 2);   /* 速度环 KI */
}

/* 请求反馈 FUNC=0x0E: type 00=速度 01=转过总角度 */
void F32C_RequestFeedback(u8 id, u8 type)
{
    u8 payload[1];
    payload[0] = type;
    F32C_SendFrame(id, 0x0E, payload, 1);
}

/* 扫描环形缓冲, 解析反馈帧: 0x7A ID TYPE D0 D1 D2 D3 BCC 0x7B (9字节)
 * 增强: 帧同步复位 —— 若已处于收帧状态但遇到新的 0x7A, 立即重新对齐到帧头;
 *       若收满 9 字节但帧尾/校验非法, 也复位状态机, 避免卡死。 */
u8 F32C_ParseFeedback(void)
{
    u8 parsed = 0;
    u8 c, i, bcc;
    while(f32c_rx_tail != f32c_rx_head)
    {
        c = f32c_rx_buf[f32c_rx_tail];
        f32c_rx_tail = (f32c_rx_tail + 1) & (F32C_RX_LEN - 1);

        if(f32c_fb_state == 0)
        {
            /* 空闲态: 只接受帧头 */
            if(c == F32C_HEADER) { f32c_fb[0] = c; f32c_fb_idx = 1; f32c_fb_state = 1; }
        }
        else
        {
            /* 收帧态: 若又收到帧头, 说明上一帧损坏, 重新对齐 */
            if(c == F32C_HEADER)
            {
                f32c_fb[0] = c; f32c_fb_idx = 1; f32c_fb_state = 1;
                continue;
            }
            f32c_fb[f32c_fb_idx++] = c;
            if(f32c_fb_idx >= 9)            /* 收到完整 9 字节 */
            {
                if(f32c_fb[8] == F32C_TAIL) /* 校验帧尾 */
                {
                    bcc = 0;
                    for(i = 0; i < 7; i++) bcc ^= f32c_fb[i];   /* BCC = XOR(前7字节) */
                    if(bcc == f32c_fb[7])
                    {
                        int32_t val = ((int32_t)f32c_fb[3] << 24) | ((int32_t)f32c_fb[4] << 16) |
                                      ((int32_t)f32c_fb[5] << 8)  | (int32_t)f32c_fb[6];
                        if(f32c_fb[2] == 0x00)  /* 速度反馈 */
                        {
                            if(f32c_fb[1] == 1)      motor1_current_pos = (int)val;
                            else if(f32c_fb[1] == 2) motor2_current_pos = (int)val;
                            parsed++;
                            f32c_rx_good++;
                        }
                        else if(f32c_fb[2] == 0x01)  /* 转过总角度反馈(位置) */
                        {
                            if(f32c_fb[1] == 1)      motor1_current_pos = (int)val;
                            else if(f32c_fb[1] == 2) motor2_current_pos = (int)val;
                            parsed++;
                            f32c_rx_good++;
                        }
                    }
                    else
                    {
                        f32c_rx_badcrc++;
                    }
                }
                f32c_fb_state = 0; f32c_fb_idx = 0;
            }
        }
    }
    return parsed;
}

/* ID 探测: 对每个候选 ID 请求一次速度反馈, 并打印有回传的 ID。
 * 返回: 探测到的在线 ID 个数(最多填 online_ids[4])。 */
u8 F32C_ProbeIDs(u8* online_ids)
{
    u8 id, found = 0;
    u32 snap;
    for(id = 1; id <= 4; id++)
    {
        f32c_rx_total = 0; f32c_rx_good = 0; f32c_rx_badcrc = 0;
        /* 先清空缓冲, 避免之前残留干扰 */
        f32c_rx_head = f32c_rx_tail = 0; f32c_fb_state = 0; f32c_fb_idx = 0;
        F32C_RequestFeedback(id, 0);
        /* 等待 ~150ms 看有无回传 */
        snap = 0;
        while(snap < 150)
        {
            F32C_ParseFeedback();
            delay_ms(1);
            snap++;
            if(f32c_rx_good > 0) break;
        }
        if(f32c_rx_good > 0)
        {
            online_ids[found++] = id;
        }
    }
    return found;
}


