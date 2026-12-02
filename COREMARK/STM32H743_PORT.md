# STM32H743VIT6 CoreMark 移植说明

CoreMark 源码来自 [EEMBC CoreMark](https://github.com/eembc/coremark)，版本 `1f483d5`。`core_main.c` 的入口改名为 `coremark_main`，避免与工程的 `main` 冲突。移植层使用 `HAL_GetTick()` 计时，通过工程现有的 `printf` 串口输出。

`USER/main.h` 中的 `USE_COREMARK_RUN=1` 会在初始化 USART1 后、启动 FreeRTOS 前运行一次。串口为 115200 波特率。基准使用 2 KB performance 配置、单上下文、自动校准迭代次数。启动阶段约增加 19 秒（含校准与约 12 秒正式计时）。

Keil 的 `COREMARK` 分组启用 ARMCC 5.06 的 `-O3 -Otime`；其余分组保留各自设置。使用 `fromelf --text -v OUTFILES/core_list_join.o` 可以查看编译产物中实际记录的编译参数。

## 代码和数据位置

位置由 `OUTFILES/PROJECT.sct` 决定。当前 QSPI 配置的 `LR_IROM1`、`ER_IROM1` 起点均为 `0x90000000`。`Listings/PROJECT.map` 显示 `coremark_main` 在 `0x9000B315`，`coremark_run` 在 `0x9000BC55`，所以 CoreMark 指令直接从 QSPI 映射区执行；它们没有放入 ITCM 或 DTCM。内部 Flash 构建时，相应指令地址为 `0x0800...`。

基准的静态 2000 字节工作数据 `static_memblk` 位于 `0x200006CC`，属于 DTCM。当前 map 中 CoreMark 相关代码段合计约 5.9 KB。工程将 QSPI 区域配置为可缓存，并启用了 I-Cache；芯片有 16 KB I-Cache。自动校准阶段重复运行相同代码，在正式计时前会预热缓存。因此 QSPI 与内部 Flash 分数接近是合理现象；具体缓存命中率尚未直接测量。

## 实测

内部 Flash、400 MHz、`-O3 -Otime`：20000 次迭代，12.330 秒，**1622.060016 CoreMark**，CRC 校验通过。先前 977.430247 的构建采用 `-Ospace` 偏好，旧输出的参数标签漏写了该选项。

分数受编译器、时钟、缓存与运行条件影响。[ST 的 STM32H743 数据手册](https://www.st.com/resource/en/datasheet/stm32h743vi.pdf)给出缓存开启、400 MHz 时 2012 CoreMark 的参考值；比较分数时需对齐测试条件。
