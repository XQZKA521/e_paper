#include "ti_msp_dl_config.h"
#include "../Project/epaper.h"
#include "../Project/bmp_data.h"
#include "../Project/uart_receiver.h"
#include "key.h"
#include "delay.h"
#include <stdio.h>
#include <string.h>

int count_key4 = 0;
volatile uint32_t timer1_ms_counter = 0;
uint8_t key4_mode = 0;

/* ---- Quotes ---- */
static const char *quotes[] = {
    "Talk is cheap. Show me the code.",
    "Simplicity is the soul of efficiency.",
    "Stay hungry, stay foolish.",
    "Make it work, make it right, make it fast.",
    "Good code is its own best documentation.",
    "Programs must be written for people to read.",
    "First, solve the problem. Then, write the code.",
    "Small steps beat perfect plans.",
    "Code never lies, comments sometimes do.",
    "Fix the cause, not the symptom.",
};
#define QUOTE_COUNT (sizeof(quotes) / sizeof(quotes[0]))

/* ---- Bar Graph ---- */
static void EPD_DrawBar(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, float percent)
{
    EPD_Fill(x0, y0, x1, y0, 1);
    EPD_Fill(x0, y1, x1, y1, 1);
    EPD_Fill(x0, y0, x0, y1, 1);
    EPD_Fill(x1, y0, x1, y1, 1);

    if (percent > 0.0f) {
        uint16_t w = (uint16_t)((float)(x1 - x0 - 1) * percent / 100.0f);
        if (w > 0) EPD_Fill(x0 + 1, y0 + 1, x0 + w, y1 - 1, 1);
    }
}

/* ---- PC Monitor Display Functions ---- */

static void EPD_ShowPCMetrics(void)
{
    char buf[32];
    char date_buf[11] = "";
    char time_buf[6] = "";
    uint8_t q;
    uint16_t qx, tw;

    EPD_ClearBuffer(0);

    /* Date + enlarged time */
    if (g_pc_metrics.time_str[0]) {
        const char *ts = (const char *)g_pc_metrics.time_str;
        memcpy(date_buf, ts, 10);
        date_buf[10] = '\0';
        memcpy(time_buf, ts + 11, 5);
        time_buf[5] = '\0';
        tw = (uint16_t)strlen(date_buf) * 8;
        EPD_ShowString((EPD_WIDTH - tw) / 2, 8, date_buf, 1);
        tw = (uint16_t)strlen(time_buf) * 32;
        EPD_ShowString((EPD_WIDTH - tw) / 2, 30, time_buf, 4);
    }

    /* CPU */
    snprintf(buf, sizeof(buf), "%.1f%%", g_pc_metrics.cpu);
    EPD_ShowString(18, 102, "CPU", 1);
    EPD_DrawBar(58, 102, 318, 118, g_pc_metrics.cpu);
    EPD_ShowString(330, 102, buf, 1);

    /* Memory */
    snprintf(buf, sizeof(buf), "%.1f%%", g_pc_metrics.mem);
    EPD_ShowString(18, 132, "MEM", 1);
    EPD_DrawBar(58, 132, 318, 148, g_pc_metrics.mem);
    EPD_ShowString(330, 132, buf, 1);

    /* Disk */
    snprintf(buf, sizeof(buf), "%.1f%%", g_pc_metrics.dsk);
    EPD_ShowString(18, 162, "DSK", 1);
    EPD_DrawBar(58, 162, 318, 178, g_pc_metrics.dsk);
    EPD_ShowString(330, 162, buf, 1);

    /* GPU */
    snprintf(buf, sizeof(buf), "%.1f%%", g_pc_metrics.gpu);
    EPD_ShowString(18, 192, "GPU", 1);
    EPD_DrawBar(58, 192, 318, 208, g_pc_metrics.gpu);
    EPD_ShowString(330, 192, buf, 1);

    /* Quote */
    q = (g_pc_metrics.valid - 1) % QUOTE_COUNT;
    qx = (EPD_WIDTH - (uint16_t)strlen(quotes[q]) * 8) / 2;
    EPD_ShowString(qx, 234, quotes[q], 1);

    /* Footer: hint left, FPS right */
    EPD_ShowString(16, 268, "Btn 1-4: exit", 1);
    snprintf(buf, sizeof(buf), "FPS:%.0f", g_pc_metrics.fps);
    EPD_ShowString(EPD_WIDTH - (uint16_t)strlen(buf) * 8 - 16, 268, buf, 1);
    EPD_Fill(0, 295, EPD_WIDTH - 1, EPD_HEIGHT - 1, 1);

    //显示微信消息
    EPD_DrawBMP(180, 255, 220, 295, bmp_data_wechat);

    EPD_Refresh_Gram(1);
}

static void EPD_ShowPCMonitorWait(void)
{
    char date_buf[11] = "";
    char time_buf[6] = "";
    uint16_t tw;

    EPD_ClearBuffer(0);

    if (g_pc_metrics.time_str[0]) {
        const char *ts = (const char *)g_pc_metrics.time_str;
        memcpy(date_buf, ts, 10);
        date_buf[10] = '\0';
        memcpy(time_buf, ts + 11, 5);
        time_buf[5] = '\0';
        tw = (uint16_t)strlen(date_buf) * 8;
        EPD_ShowString((EPD_WIDTH - tw) / 2, 8, date_buf, 1);
        tw = (uint16_t)strlen(time_buf) * 24;
        EPD_ShowString((EPD_WIDTH - tw) / 2, 26, time_buf, 3);
    }

    EPD_ShowString(104, 118, "Waiting for", 1);
    EPD_ShowString(112, 136, "PC data...", 1);
    EPD_ShowString(16, 268, "Btn 1-4: exit", 1);
    EPD_Fill(0, 292, EPD_WIDTH - 1, EPD_HEIGHT - 1, 1);
    EPD_Refresh_Gram(1);
}

void TIMER_1_INST_IRQHandler(void)
{
    DL_TimerA_clearInterruptStatus(TIMER_1_INST, DL_TIMERA_INTERRUPT_ZERO_EVENT);
    timer1_ms_counter++;
}

int main(void)
{
    uint16_t x;
    uint16_t y;
    int key;
    uint8_t pc_monitor_mode = 0;
    SYSCFG_DL_init();
    DL_TimerA_startCounter(TIMER_1_INST);
    EPD_Init(1);
    UART_Receiver_Init();

 
    while (1) {
        if (key4_mode) {
            NVIC_EnableIRQ(TIMER_1_INST_INT_IRQN);
        } else {
            NVIC_DisableIRQ(TIMER_1_INST_INT_IRQN);
            timer1_ms_counter = 0;
        }

        key = getKeyValue();
        delay_ms(1);
        if (getKeyValue() == key) {

            /* ---- Enter PC Monitor Mode ---- */
            if (key == 0) {
                pc_monitor_mode = 1;
                key4_mode = 0;
                if (g_pc_metrics.valid) {
                    EPD_ShowPCMetrics();
                } else {
                    EPD_ShowPCMonitorWait();
                }
            }
            /* ---- Exit PC Monitor Mode ---- */
            else if (pc_monitor_mode && key >= 1 && key <= 4) {
                pc_monitor_mode = 0;
                EPD_ClearBuffer(0);
                EPD_ShowString(112, 134, "Hello World", 2);
                EPD_Refresh_Gram(1);
            }
            /* ---- Normal Mode Keys ---- */
            else if (!pc_monitor_mode) {
                if (key == 1) {
                    key4_mode = 0;
                    EPD_Clear(1);
                } else if (key == 2) {
                    key4_mode = 0;
                    EPD_ClearBuffer(0);
                    EPD_ShowString(112, 134, "Hello World", 2);
                    EPD_Refresh_Gram(1);
                } else if (key == 3) {
                    key4_mode = 0;
                    EPD_ClearBuffer(0);
                    EPD_Fill(0, 0, EPD_WIDTH - 1, EPD_HEIGHT - 1, 1);
                    EPD_Refresh_Gram(1);
                } else if (key == 4) {
                    key4_mode = 1;
                    count_key4++;
                    if (count_key4 > 4) {
                        count_key4 = 0;
                    }
                    switch (count_key4) {
                    case 0:
                        EPD_ClearBuffer(0);
                        EPD_DrawBMP(0, 0, 400, 300, bmp_data_first);
                        EPD_Refresh_Gram(0);
                        break;
                    case 1:
                        EPD_ClearBuffer(0);
                        EPD_DrawBMP(0, 0, 400, 300, bmp_data_second);
                        EPD_Refresh_Gram(0);
                        break;
                    case 2:
                        EPD_ClearBuffer(0);
                        EPD_DrawBMP(0, 0, 400, 300, bmp_data_third);
                        EPD_Refresh_Gram(0);
                        break;
                    case 3:
                        EPD_ClearBuffer(0);
                        EPD_DrawBMP(0, 0, 400, 300, bmp_data_fourth);
                        EPD_Refresh_Gram(0);
                        break;
                    case 4:
                    default:
                        EPD_ClearBuffer(0);
                        EPD_DrawBMP(0, 0, 400, 300, bmp_data);
                        EPD_Refresh_Gram(0);
                        break;
                    }
                }
            }
        }

        /* ---- PC Monitor Mode: poll UART and refresh ---- */
        if (pc_monitor_mode) {
            UART_Receiver_Process();

            if (g_pc_data_ready) {
                g_pc_data_ready = 0;
                DL_GPIO_togglePins(LED_PORT, LED_LED4_PIN);
                EPD_ShowPCMetrics();

            }
        }

        /* ---- Auto-switch images every 60 seconds ---- */
        if (!pc_monitor_mode && key4_mode && timer1_ms_counter >= 30000) {
            timer1_ms_counter = 0;
            count_key4++;
            if (count_key4 > 4) count_key4 = 0;
            switch (count_key4) {
            case 0:
                EPD_ClearBuffer(0);
                EPD_DrawBMP(0, 0, 400, 300, bmp_data_first);
                EPD_Refresh_Gram(0);
                break;
            case 1:
                EPD_ClearBuffer(0);
                EPD_DrawBMP(0, 0, 400, 300, bmp_data_second);
                EPD_Refresh_Gram(0);
                break;
            case 2:
                EPD_ClearBuffer(0);
                EPD_DrawBMP(0, 0, 400, 300, bmp_data_third);
                EPD_Refresh_Gram(0);
                break;
            case 3:
                EPD_ClearBuffer(0);
                EPD_DrawBMP(0, 0, 400, 300, bmp_data_fourth);
                EPD_Refresh_Gram(0);
                break;
            case 4:
            default:
                EPD_ClearBuffer(0);
                EPD_DrawBMP(0, 0, 400, 300, bmp_data);
                EPD_Refresh_Gram(0);
                break;
            }
        }
    }
}



//   static const uint8_t bmp_data[] = {
//
 //    // 尺寸: 400x300, 字节数: 15000
//};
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