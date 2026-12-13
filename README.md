# TZZRM · RM 电控梯队任务

> STM32F103C8T6 · FreeRTOS · 电控梯队学习任务仓库

## 目录结构

```
.
├── task1/                          # 任务一：FreeRTOS LED 周期任务
│   ├── P1_FIRSTTASK/               # CubeIDE 工程（可直接打开编译烧录）
│   │   ├── Core/
│   │   │   ├── Inc/                # 头文件：main.h / FreeRTOSConfig.h / ...
│   │   │   └── Src/                # 源文件：main.c / freertos.c / ...
│   │   ├── Drivers/                # ST 官方 HAL 库
│   │   ├── Middlewares/            # FreeRTOS 内核 + CMSIS-RTOS v2
│   │   ├── cmake/                  # 构建脚本
│   │   ├── P1_FIRSTTASK.ioc        # CubeMX 配置
│   │   ├── CMakeLists.txt
│   │   └── STM32F103xx_FLASH.ld    # 链接脚本
│   └── 实验数据.md                  # 翻转间隔记录与周期分析
├── task2/                          # 任务二：消息队列驱动的串口事件任务
│   ├── rmtask2/                    # CubeIDE 工程
│   │   ├── Core/
│   │   │   ├── Inc/                # app_uart.h / app_proto.h / FreeRTOSConfig.h ...
│   │   │   └── Src/                # freertos.c / app_uart.c / app_proto.c ...
│   │   ├── Drivers/  Middlewares/  cmake/
│   │   ├── rmtask2.ioc             # CubeMX 配置
│   │   ├── CMakeLists.txt
│   │   └── STM32F103xx_FLASH.ld
│   └── 说明.md                      # 分层说明与测试记录
└── README.md
```

> `build/`、`.idea/`、`.vscode/`、`*.bak` 已在 `.gitignore` 中排除。

## 任务一：FreeRTOS LED 周期任务

**要求**：创建 LED 任务，每 500 ms 翻转一次（完整亮灭周期约 1 s），记录并分析任务周期。

**实现位置**：`task1/P1_FIRSTTASK/Core/Src/freertos.c` → `StartDefaultTask()`

```c
for (;;)
{
    HAL_GPIO_TogglePin(RED_GPIO_Port, RED_Pin);
    osDelay(500);                 // 间隔 500 ms
}
```

**测量方式**：DWT 周期计数器（CYCCNT），72 MHz 下分辨率约 14 ns，比 1 ms 的 tick 高五个数量级。

**实测数据**：见 [`task1/实验数据.md`](task1/实验数据.md)

| 指标 | 结果 |
|---|---|
| 平均翻转间隔 | 约 500 ms |
| 抖动 | 见实验数据表 |
| 完整亮灭周期 | 约 1 s |

## 任务二：消息队列驱动的串口事件任务

**要求**：DMA 接收上位机发来的模拟电机反馈帧，中断回调只负责"复制数据入队 + 重启接收"，
组帧与 CRC 校验放在事件任务中完成；队列无消息时任务阻塞等待。

### 分层

```
main.c            启动：HAL 初始化 + 启动调度器
freertos.c        任务层：LED 任务 + 串口事件任务
app_uart.c/h      应用层：DMA 启动、接收回调、队列投递
app_proto.c/h     业务层：组帧、CRC 校验、解 float
```

**中断里只有三件事**：

```c
memcpy(message.data, uart_buffer, Size);                    // 拷贝
osMessageQueuePut(uartQueueHandle, &message, 0u, 0u);       // 入队
HAL_UARTEx_ReceiveToIdle_DMA(&huart2, uart_buffer, 64);     // 重启接收
```

**任务里只有一件事**：

```c
if (app_uart_fetch(&message, osWaitForever) == 0)   // 队列空则阻塞
    app_proto_feed(message.data, message.len);      // 解析
```

### 协议与 CRC

帧格式 20 字节，小端：

```
AA 55 | 01 | 0C | speed(4) position(4) current(4) | CRC_L CRC_H | 0D 0A
```

CRC16 与团队提供的 `CRC8_CRC16.c`（DJI 库）一致：

| 参数 | 值 |
|---|---|
| 多项式 | 0x1021（反射形式 0x8408） |
| 初值 | 0xFFFF |
| 最终异或 | 无 |

自检：`"123456789"` → `0x6F91`；`100.0 / 90.0 / 1.5` → `0x86D3`（帧内 `D3 86`）。

> 注意：`Verify_CRC16_Check_Sum()` 假设 CRC 位于帧尾，而本协议 CRC 之后还有帧尾 `0D 0A`，
> 因此只使用 `Get_CRC16_Check_Sum()` 自行比对。

### 关键配置

| 参数 | 值 | 说明 |
|---|---|---|
| `TICK_RATE_HZ` | 1000 | 1 tick = 1 ms |
| `TOTAL_HEAP_SIZE` | 8192 | 3 个任务 + 16 条队列 |
| `uartQueue` | 16 × 66 字节 | 队列深度与消息大小 |
| `ledtask` / `uarttask` 栈 | 256 / 512 word | LED 任务里要跑 printf |
| SYS Timebase | TIM4 | 不与 FreeRTOS 抢 SysTick |
| USART2 中断优先级 | 5 | 可调用 FreeRTOS API |

### 编译占用

```
FLASH: 47488 B / 64 KB (72.46%)
RAM:   14072 B / 20 KB (68.71%)
```

### 测试帧

正常帧（100.0 / 90.0 / 1.5）：

```
AA 55 01 0C 00 00 C8 42 00 00 B4 42 00 00 C0 3F D3 86 0D 0A
```

坏 CRC（第 5 字节 `00`→`01`，校验位不变）：

```
AA 55 01 0C 01 00 C8 42 00 00 B4 42 00 00 C0 3F D3 86 0D 0A
```

## 开发环境

| 项目 | 版本 |
|---|---|
| 芯片 | STM32F103C8T6（Cortex-M3，72 MHz，64 KB Flash / 20 KB RAM） |
| IDE | CLion / STM32CubeIDE |
| 库 | STM32Cube FW_F1 + FreeRTOS 10.3.1 + CMSIS-RTOS v2 |
| 编译配置 | Release（-Os） |
