#include "ti_msp_dl_config.h"
#include "../Project/epaper.h"

int main(void)
{
    uint16_t x;
    uint16_t y;

    SYSCFG_DL_init();
    EPD_Init();

    /* Test 1: all white */
    EPD_Clear();
    delay_cycles(320000000);

    /* Test 2: all black */
    EPD_ClearBuffer(0);
    EPD_Fill(0, 0, EPD_WIDTH - 1, EPD_HEIGHT - 1, 1);
    EPD_Refresh_Gram();
    delay_cycles(320000000);

    /* Test 3: vertical stripes */
    EPD_ClearBuffer(0);
    for (x = 0; x < EPD_WIDTH; x++) {
        if (((x / 16) & 0x01) == 0) {
            for (y = 0; y < EPD_HEIGHT; y++) {
                EPD_DrawPoint(x, y, 1);
            }
        }
    }
    EPD_Refresh_Gram();
    delay_cycles(320000000);

    /* Test 4: horizontal stripes */
    EPD_ClearBuffer(0);
    for (y = 0; y < EPD_HEIGHT; y++) {
        if (((y / 16) & 0x01) == 0) {
            for (x = 0; x < EPD_WIDTH; x++) {
               EPD_DrawPoint(x, y, 1);
           }
        }
    }
    EPD_Refresh_Gram();
    delay_cycles(320000000);

    /* Test 5: border + centered text */
    EPD_ClearBuffer(0);
    EPD_Fill(0, 0, EPD_WIDTH - 1, 7, 1);
    EPD_Fill(0, EPD_HEIGHT - 8, EPD_WIDTH - 1, EPD_HEIGHT - 1, 1);
    EPD_Fill(0, 0, 7, EPD_HEIGHT - 1, 1);
    EPD_Fill(EPD_WIDTH - 8, 0, EPD_WIDTH - 1, EPD_HEIGHT - 1, 1);
    EPD_ShowString(112, 134, "Hello World", 2);
    EPD_Refresh_Gram();

    while (1) {
        __WFI();
    }
}
