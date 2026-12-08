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
│   │   ├── P1_FIRSTTASK.ioc        # CubeMX 配置（任务/时钟/优先级都在这里）
│   │   ├── CMakeLists.txt
│   │   └── STM32F103xx_FLASH.ld    # 链接脚本
│   └── 实验数据.md                  # 翻转间隔记录与周期分析
└── README.md
```

> `build/`、`.idea/`、`.vscode/`、`*.bak` 已在 `.gitignore` 中排除，不在仓库里。

## 任务一：FreeRTOS LED 周期任务

**要求**：创建 LED 任务，每 500 ms 翻转一次（完整亮灭周期约 1 s），记录并分析任务周期。

**实现位置**：`task1/P1_FIRSTTASK/Core/Src/freertos.c` → `StartDefaultTask()`

```c
for (;;)
{
    uint32_t nowCycle = DWT->CYCCNT;              /* 翻转瞬间取时间戳 */
    HAL_GPIO_TogglePin(RED_GPIO_Port, RED_Pin);   /* PB0 翻转 */
    ledtogglecount++;

    /* 与上一次的时间戳相减，换算成微秒 */
    ...
    osDelay(500);                                  /* 500 tick = 500 ms */
}
```

**测量方式**：使用 Cortex-M3 的 **DWT 周期计数器（CYCCNT）**，72 MHz 下分辨率约 **14 ns**，
比 1 ms 的 tick 精度高 5 个数量级。换算后记录 `ledinterval`（µs）、最小值、最大值。

开测前需要使能：

```c
CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
DWT->CYCCNT = 0U;
DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
```

**关键配置**（CubeMX → `P1_FIRSTTASK.ioc`）：

| 参数 | 值 | 说明 |
|---|---|---|
| `TICK_RATE_HZ` | 1000 | 1 tick = 1 ms，500 ms = 500 tick |
| `MAX_PRIORITIES` | 56 | CMSIS-RTOS v2 的 `osPriority` 数值映射 |
| `TOTAL_HEAP_SIZE` | 3072 | 单任务 + 空闲任务 + Timer 任务，够用 |
| `MEMORY_MANAGEMENT` | heap_4 | 可释放、会合并空闲块 |
| `configUSE_TIMERS` | 1 | 本任务未用到，可关掉省 1 KB RAM |
| SYS Timebase | TIM4 | 不与 FreeRTOS 抢 SysTick |

**实测数据**：见 [`task1/实验数据.md`](task1/实验数据.md)

| 指标 | 结果 |
|---|---|
| 平均翻转间隔 | 约 500 ms（500 000 µs） |
| 抖动 | 见实验数据表 |
| 完整亮灭周期 | 约 1 s |

**编译方式**：

- STM32CubeIDE：`File → Open Projects from File System` 选中 `task1/P1_FIRSTTASK`，
  Build Configuration 选 **Release**（Debug 的 `-O0` 会导致 FLASH 溢出）
- 参考占用：FLASH 36.8 KB / 64 KB（56%），RAM 8.2 KB / 20 KB（40%）

**烧录与查看**：ST-Link 下载后，用调试器的 `Live Expressions` 观察
`ledtogglecount`、`ledinterval`、`ledintervalmin`、`ledintervalmax` 四个变量。
（本工程未使用串口，测量结果通过调试器读取。）

## 任务二：串口事件任务

（待提交）

## 开发环境

| 项目 | 版本 |
|---|---|
| 芯片 | STM32F103C8T6（Cortex-M3，72 MHz，64 KB Flash / 20 KB RAM） |
| IDE | STM32CubeIDE |
| 库 | STM32Cube FW_F1 + FreeRTOS 10.3.1 + CMSIS-RTOS v2 |
| 编译配置 | Release（-Os） |
