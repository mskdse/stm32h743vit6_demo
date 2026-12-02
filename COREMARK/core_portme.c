/*
 * STM32H743 CoreMark port. Based on EEMBC's Apache-2.0 barebones port.
 * Copyright 2018 Embedded Microprocessor Benchmark Consortium (EEMBC).
 */
#include "coremark.h"
#include "stm32h7xx_hal.h"

volatile ee_s32 seed1_volatile = 0;
volatile ee_s32 seed2_volatile = 0;
volatile ee_s32 seed3_volatile = 0x66;
volatile ee_s32 seed4_volatile = 0; /* Automatic calibration to about 10 s. */
volatile ee_s32 seed5_volatile = 0;

ee_u32 default_num_contexts = 1;
static CORE_TICKS start_ticks;
static CORE_TICKS stop_ticks;

void start_time(void)
{
    start_ticks = HAL_GetTick();
}

void stop_time(void)
{
    stop_ticks = HAL_GetTick();
}

CORE_TICKS get_time(void)
{
    return stop_ticks - start_ticks; /* Unsigned subtraction handles wrap. */
}

secs_ret time_in_secs(CORE_TICKS ticks)
{
    return (secs_ret)ticks / (secs_ret)1000;
}

void portable_init(core_portable *port, int *argc, char *argv[])
{
    (void)argc;
    (void)argv;
    if (sizeof(ee_ptr_int) != sizeof(void *) || sizeof(ee_u32) != 4)
        ee_printf("CoreMark port type mismatch\n");
    port->portable_id = 1;
}

void portable_fini(core_portable *port)
{
    port->portable_id = 0;
}
