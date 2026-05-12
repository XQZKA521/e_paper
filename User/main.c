#include "ti_msp_dl_config.h"
#include "../Project/epaper.h"
#include "key.h"
#include "delay.h"
int main(void)
{
    uint16_t x;
    uint16_t y;
    int key;
    SYSCFG_DL_init();
    EPD_Init(1);
/*
    // Test 1: all white
    EPD_Clear(1);
    delay_cycles(320000000);

    // Test 2: all black
    EPD_ClearBuffer(0);
    EPD_Fill(0, 0, EPD_WIDTH - 1, EPD_HEIGHT - 1, 1);
    EPD_Refresh_Gram(1);
    delay_cycles(320000000);

    // Test 3: vertical stripes
    EPD_ClearBuffer(0);
    for (x = 0; x < EPD_WIDTH; x++) {
        if (((x / 16) & 0x01) == 0) {
            for (y = 0; y < EPD_HEIGHT; y++) {
                EPD_DrawPoint(x, y, 1);
            }
        }
    }
    EPD_Refresh_Gram(1);
    delay_cycles(320000000);

    // Test 4: horizontal stripes
    EPD_ClearBuffer(0);
    for (y = 0; y < EPD_HEIGHT; y++) {
        if (((y / 16) & 0x01) == 0) {
            for (x = 0; x < EPD_WIDTH; x++) {
               EPD_DrawPoint(x, y, 1);
           }
        }
    }
    EPD_Refresh_Gram(1);
    delay_cycles(320000000);

    // Test 5: border + centered text
    EPD_ClearBuffer(0);
    EPD_Fill(0, 0, EPD_WIDTH - 1, 7, 1);
    EPD_Fill(0, EPD_HEIGHT - 8, EPD_WIDTH - 1, EPD_HEIGHT - 1, 1);
    EPD_Fill(0, 0, 7, EPD_HEIGHT - 1, 1);
    EPD_Fill(EPD_WIDTH - 8, 0, EPD_WIDTH - 1, EPD_HEIGHT - 1, 1);
    EPD_ShowString(112, 134, "Hello World", 2);
    EPD_Refresh_Gram(1);
*/
    while (1) {
       key = getKeyValue();
       delay_ms(1);
       if(getKeyValue() == key)

        {

            if(key == 1)

            {
                EPD_Clear(1);
            }
            else if (key == 2)
            {
                EPD_ClearBuffer(0);
                EPD_ShowString(112, 134, "Hello World", 2);
                EPD_Refresh_Gram(1);
              }
           if (key == 3)
            {
                EPD_ClearBuffer(0);
                 //   EPD_Clear();
                 // EPD_ClearBuffer(0);
                EPD_Fill(0, 0, EPD_WIDTH - 1, EPD_HEIGHT - 1, 1);
    
                EPD_Refresh_Gram(1);
            }
         }   
    }
}
