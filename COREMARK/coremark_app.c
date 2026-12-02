#include <stdio.h>
#include "stm32h7xx_hal.h"
#include "coremark_app.h"

int coremark_main(void);

void coremark_run(void)
{
    printf("CoreMark build: %s %s\r\n", __DATE__, __TIME__);
    printf("Clock: SYSCLK=%lu Hz, HCLK=%lu Hz, SystemCoreClock=%lu Hz\r\n",
           (unsigned long)HAL_RCC_GetSysClockFreq(),
           (unsigned long)HAL_RCC_GetHCLKFreq(),
           (unsigned long)SystemCoreClock);
    printf("\r\nCoreMark starting (2 KB performance run)...\r\n");
    (void)coremark_main();
    printf("CoreMark finished.\r\n");
}
