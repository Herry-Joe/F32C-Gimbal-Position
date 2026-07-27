# F32C 无刷电机云台 画圆 —— PlatformIO 版本

> 与 `../F32C_Gimbal_Circle/`（Keil MDK 版本）**并存**，二者源码等价，仅构建系统不同。
> 用途：当 Keil 因编译器版本缺失（V5/V6 路径问题）无法编译时，用 VS Code + PlatformIO 直接构建/烧录。

## 硬件与协议
- MCU：STM32F103C8T6（BluePill）
- 通信：USART3（PB10=TX, PB11=RX, 115200 TTL）→ F32C 无刷电机驱动
- 双轴速度闭环画圆：电机1=X轴(ID1)，电机2=Y轴(ID2)；速度环 PID 在电机内部
- 圆轨迹：X = `-A·ω·sinθ`，Y = `+A·ω·cosθ`，256 点整数正弦表，TIM1 5ms 中断刷新
- 协议帧：`0x7A, ID, FUNC, [payload], BCC, 0x7B`（BCC=XOR 前缀）；速度=有符号16位 RPM(±1000)

## 构建与烧录（VS Code + PlatformIO）
1. 安装 PlatformIO 插件（VS Code 扩展商店搜 PlatformIO IDE）。
2. 用 VS Code 打开本目录 `F32C_Gimbal_Circle_PlatformIO/`。
3. 底部状态栏点击 ✅（Build）编译；▶（Upload）通过 ST-Link 烧录；插头图标（Monitor）看 USART1 调试输出（115200）。
   或用命令行：
   ```bash
   pio run            # 编译
   pio run -t upload  # 烧录（默认 DAPLink / CMSIS-DAP，SWD 接口）
   pio device monitor # 串口监视
   ```
4. 构建产物：`.pio/build/bluepill_f103c8/firmware.elf` / `.bin` / `.hex`

## 烧录器：DAPLink（CMSIS-DAP）已实测可用
- 默认 `upload_protocol = cmsis-dap`，`upload_speed = 1000000`（1 MHz SWD）。
- 接线：DAPLink 的 **SWCLK → 板子 SWCLK(PB14 旁)**、**SWDIO → SWDIO(PB13 旁)**、**GND → GND**、**3.3V → 3.3V**（供电）。
  （BluePill 的 SWD 引脚：SWDIO=PA13，SWCLK=PA14；DAPLink 标注 SWDIO/SWCLK 对应接上即可。）
- 已实测：`pio run -t upload` 通过 OpenOCD 0.12 + CMSIS-DAP 识别到 `SWD DPIDR 0x1ba01477`、
  Cortex-M3，编程 + 校验 OK。
- 若手头只有 ST-Link，取消 `platformio.ini` 里 stlink 两行的注释、注释掉 cmsis-dap 两行即可切换。

## 工程结构
```
platformio.ini          # 构建配置
src/
  main.c                # = Keil 版 USER/MiniBalance.c
  stm32f10x.h           # SPL 设备头（自带的，优先于框架 CMSIS）
  stm32f10x_conf.h
  system_stm32f10x.h/.c # SPL 时钟初始化（板载 8MHz HSE -> 72MHz）
  core_cm3.h/.c         # 旧版 CMSIS 内核（与 SPL3.5 配套，已修 GCC 的 STREX 寄存器冲突）
  stm32f10x_it.c/.h     # 中断入口
  system/               # 各驱动：delay, sys, usart, tim1, TIM2_Cap, encoder, KEY, OLED, adc_electricity
  control/              # 圆轨迹规划 + TIM1 中断（control.c/h）
  fwlib/                # STM32 标准外设库（SPL 3.5）源文件 src/ + 头文件 inc/
```

## 与 Keil 版的关键差异（为什么不能直接复制）
PlatformIO 用 GCC（arm-none-eabi），Keil 用 ARMCC，两者有差异，已在 src 内就地修正：
1. **`printf` 重定向**：GCC/newlib-nano 的 `printf` 走 `_write` 而非 `fputc`，
   故 `system/usart.c` 在 `#if !defined(__ARMCC_VERSION)` 下额外实现 `_write` 重定向到 USART1。
2. **`__nop` → `__NOP()`**（`system/TIM2_Cap.c`）：GCC 用小写 `__nop` 未定义，CMSIS 提供大写 `__NOP()`。
3. **CMSIS 内核版本**：框架自带 `framework-cmsis` 是新版布局，其 `core_cm3.h` 把
   `NVIC->IP[]` 改名 `IPR[]`，与 SPL3.5（`misc.c` 用 `NVIC->IP[]`）冲突。
   故本工程**自带旧版 core_cm3.h/.c**，并通过
   `board_build.cmsis.system_file = noop_disable_framework_system.c` 禁用框架自带的
   `system_stm32f10x.c`，改用本工程 SPL 版。
4. **STREX 寄存器冲突**：旧 CMSIS `core_cm3.c` 的 `__STREXB/H/W` 内联汇编在新 GCC 上
   会把 result 和 value 分配到同一寄存器（报 `strexb r0,r0,[r1]`），已改为
   `"=&r"` early-clobber 约束修复。
5. **启动文件**：用框架提供的 GCC 版 `startup_stm32f103xb.S`（本工程自带的 ARMASM
   版 `startup_stm32f10x_md.s` 仅供 Keil 使用，PlatformIO 不编译它）。

## 烧录方式
- ST-Link（默认 `upload_protocol = stlink`）：直接 `pio run -t upload`。
- 串口 ISP（如用 CH340/USB-TTL 的 DFU 引导）：把 `upload_protocol` 改成 `serial`，
  并确保 BOOT0=1 上电进入系统 bootloader。
- 立创等 Web Flasher：请用 `.bin` 或转成 TI-TXT 格式后再烧。
