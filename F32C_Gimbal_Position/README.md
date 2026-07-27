# F32C 无刷电机云台 —— 位置闭环画圆固件（PlatformIO 版）

> STM32F103C8T6（BluePill）通过 USART3 TTL 控制 WHEELTEC F32C 无刷电机二自由度云台，
> 用**多圈绝对位置模式**驱动 X/Y 两轴走出一个圆，**PA0 按键启动**。
>
> 本仓库只提交这一个文件夹（位置控制版）。配套说明见 [`SAFETY_REVIEW.md`](./SAFETY_REVIEW.md)（硬件安全审查）。
> 预编译固件：[`firmware_position.hex`](./firmware_position.hex)。

---

## 1. 硬件连接

| STM32F103C8T6 | F32C 电机驱动板（云台） | 说明 |
| --- | --- | --- |
| GND | GND | 共地 |
| PB10 (TX) | RXD | MCU→电机 |
| PB11 (RX) | TXD | 电机→MCU（反馈） |
| PA0 | 用户按键（板载/外接） | 上拉输入，按下启动画圆 |
| 3.3V / 5V | 电机驱动板供电 | 建议先给电机上电 |

- **电机 ID**：X 轴（pan，方位）= `1`，Y 轴（tilt，俯仰）= `2`，两轴级联在同一串口上。
- **波特率**：115200，8N1。
- **上电顺序**（手册要求）：先给电机驱动板通电，再给单片机通电；代码里 `delay_ms(1500)` 等电机启动完成后再发命令。

---

## 2. 控制协议（WHEELTEC F32C TTL）

帧格式：

```
0x7A, ID, FUNC, [payload...], BCC, 0x7B
```

- `BCC` = 前面所有字节（含 `0x7A`、ID、FUNC、payload）的**异或（XOR）**。
- 代码实现见 `src/system/usart.c` 的 `F32C_SendFrame()`、`F32C_ParseFeedback()`。

| 功能 | FUNC | payload | 说明 |
| --- | --- | --- | --- |
| 使能 | `0x06` | 无（5 字节帧） | 电机上电默认禁用，必须先使能 |
| 设置模式 | `0x00` | 16 位模式 | `0x0001` = 多圈绝对位置（带 T 型轨迹规划） |
| 运行速度 | `0x01` | 有符号 16 位 RPM（±1000） | **位置模式下这是“到达目标位置的速度”，必须非 0，否则不走动** |
| 目标位置 | `0x02` | 有符号 32 位 | 放大 10 倍发送，1 单位 = 0.1° |
| 角度清零 | `0x09` | 无 | 把“已转过总角度”归零，作为上电基准 0 |
| 请求反馈 | `0x0E` | 1 字节类型 | `0x00`=速度，`0x01`=已转过总角度(×10) |

反馈帧（9 字节）：`0x7A, ID, TYPE, D0..D3, BCC, 0x7B`，`D0..D3` 为 32 位有符号值（BCC = 前 7 字节 XOR）。

**示例**（官方例程编号，已逐字节核对手册）：转到 `36.0°` → 位置 = `360`（×10）

```
7A 01 02 00 00 0E 10 67 7B
   └ID┘ └FUNC=位置┘ └── 360=0x00000E10 ──┘ └BCC┘ └尾┘
```

---

## 3. 初始化时序（严格照官方 `MiniBalance.c`，已实测可动）

`main()` 中顺序（`src/main.c`）：

1. `delay_ms(1500)` 等电机上电启动；
2. `USART3_SEND(&dummy, 1)` 激活串口，避免首字节丢失；
3. `F32C_Enable(X)` → `F32C_Enable(Y)`；
4. `F32C_SetMode(X, POS_MODE)` → `F32C_SetMode(Y, POS_MODE)`（`POS_MODE = 0x0001`）；
5. `F32C_SetSpeed(X, POS_RUN_SPEED)` → `F32C_SetSpeed(Y, POS_RUN_SPEED)`（`POS_RUN_SPEED = 100` RPM）；
6. `Circle_Init()`，`g_run = 0`。

之后进入**主循环持续下发位置命令**（与官方例程一致，命令不能停）：

- PA0 未按：`MotorX_TPos = MotorY_TPos = 0`，电机停在 0°，但链路有心跳保活使能；
- PA0 按下（`PA0_Pressed()` 下降沿检测）：`g_run = 1`，切换为圆轨迹目标；
- 每轴 `F32C_SetPosition()` 间隔 10 ms；每 10 次循环请求一次位置反馈并打印到 USART1（调试）。

> **关键踩坑（已修复）**：本工程**不调用** `F32C_SetSpeedPID` / `F32C_ClearAngle`。
> 早期曾用猜测的帧格式写 PID，把速度环 KP 写成 0 → 电机无力矩、看似“掉使能”。
> 官方例程全程用出厂默认 PID，故这里保持默认。

---

## 4. 画圆原理

多圈绝对位置模式下，直接给两轴发**正交的绝对目标位置**：

```
posX = R · sin(θ)
posY = R · cos(θ)
```

电机各自走到目标即停，不会自转让；两个正交正弦合成即平面圆。

- 位置单位 = 0.1°（放大十倍），`R = CIRCLE_RADIUS = 80` → 单轴摆幅 ±8.0°（小圆）；
- `CIRCLE_OMEGA = 1.2` rad/s → 周期 `T = 2π/ω ≈ 5.2 s`（慢速）；
- `CONTROL_DT = 0.010 s`（100 Hz 刷新，电机建议 100~200 Hz）；
- 相位用 256 点 Q15 正弦表（`sin_table[256]`）+ 16 位相位累加器 `PHASE_STEP` 实现，无浮点运算；
- `Circle_Init()` 令 `g_phase = 0`，即**上电初始位置置位 0**。

---

## 5. 构建与烧录（VS Code + PlatformIO）

1. 安装 PlatformIO 插件（扩展商店搜 PlatformIO IDE）；
2. 用 VS Code 打开本目录 `F32C_Gimbal_Position/`；
3. 底部状态栏：✅ Build 编译；▶ Upload 烧录；插头 Monitor 看 USART1 调试输出（115200）。
   或命令行：
   ```bash
   pio run            # 编译
   pio run -t upload  # 烧录（默认 DAPLink / CMSIS-DAP，SWD 接口）
   pio device monitor # 串口监视（USART1，115200）
   ```
4. 构建产物：`.pio/build/bluepill_f103c8/firmware.elf` / `.bin` / `.hex`；
5. 直接烧录可用预编译的 [`firmware_position.hex`](./firmware_position.hex)（立创 Web Flasher 等需 TI-TXT 格式时请自行转换）。

**烧录器**：
- 默认 `upload_protocol = cmsis-dap`（DAPLink / CMSIS-DAP，SWD：SWCLK→PA14，SWDIO→PA13，GND，3.3V）。实测 OpenOCD 0.12 识别 `SWD DPIDR 0x1ba01477`、编程+校验 OK。
- 手头只有 ST-Link：把 `platformio.ini` 里 `stlink` 两行取消注释、注释掉 `cmsis-dap` 两行即可。

---

## 6. 与 Keil/ARMCC 版本的差异（为什么不能直接复制）

本工程用 GCC（`arm-none-eabi`），已在 `src/` 内就地修正：

1. **`printf` 重定向**：GCC/newlib-nano 走 `_write` 而非 `fputc`，`system/usart.c` 在 `#if !defined(__ARMCC_VERSION)` 下额外实现 `_write` 重定向到 USART1；
2. **`__nop` → `__NOP()`**：GCC 小写 `__nop` 未定义，CMSIS 提供大写 `__NOP()`；
3. **CMSIS 内核版本**：框架自带新版 `framework-cmsis` 把 `NVIC->IP[]` 改名为 `IPR[]`，与 SPL3.5（`misc.c` 用 `NVIC->IP[]`）冲突，故本工程自带旧版 `core_cm3.h/.c`，并用 `board_build.cmsis.system_file` 禁用框架自带 `system_stm32f10x.c`；
4. **STREX 寄存器冲突**：旧 CMSIS `core_cm3.c` 的 `__STREXB/H/W` 内联汇编在新 GCC 上会把 result/value 分配到同一寄存器，已改为 `"=&r"` early-clobber 约束修复；
5. **启动文件**：用框架提供的 GCC 版 `startup_stm32f103xb.S`（自带的 ARMASM 版 `startup_stm32f10x_md.s` 仅供 Keil 使用）。

---

## 7. 安全说明

本固件用于桌面演示，闭环控制运行在 F32C 电机内部（智能电机），STM32 仅下发目标位置。
硬件安全审查结论见 [`SAFETY_REVIEW.md`](./SAFETY_REVIEW.md)：

- **P0-4（建议）**：当前未使能独立看门狗（IWDG），建议量产前加上并在主循环喂狗（不要在中断里喂）；
- **P0-1（建议）**：`F32C_SetPosition()` 在写入前可加硬限位钳位 `if(pos>POS_LIMIT)pos=POS_LIMIT;`（当前圆幅 ±8° 远小于机械行程，桌面演示安全）；
- 其余 P0/P1 项（上电默认禁用、SWD 保留、非阻塞发送、上电时序、电源顺序）均已满足。

---

## 8. 工程结构

```
platformio.ini              # 构建/烧录配置
firmware_position.hex       # 预编译固件
README.md                   # 本说明
SAFETY_REVIEW.md            # 硬件安全审查（60 项）
src/
  main.c                    # 主流程：初始化时序 + 主循环保活 + PA0 启动
  stm32f10x.h / _conf.h     # SPL 设备头（自带，优先于框架 CMSIS）
  core_cm3.h / .c           # 旧版 CMSIS 内核（修 GCC STREX 冲突）
  system_stm32f10x.h/.c     # SPL 时钟初始化（8MHz HSE → 72MHz）
  stm32f10x_it.c/.h         # 中断入口
  system/                   # 各驱动：delay, sys, usart(含 F32C 协议), tim1,
                            #         TIM2_Cap, encoder, key, oled, adc_electricity
  control/                  # 圆轨迹规划 + PA0 按键（control.c/h）
  fwlib/                    # STM32 标准外设库 SPL 3.5（src/ + inc/）
```
