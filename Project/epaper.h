#ifndef __EPAPER_H
#define __EPAPER_H

#include "ti_msp_dl_config.h"
#include <stdint.h>
#include <stdbool.h>

/* SSD1619 E-Paper Display: 400x300 */
#define EPD_WIDTH        400
#define EPD_HEIGHT       300
#define EPD_WIDTH_BYTES  (EPD_WIDTH / 8)

/*
 * Framebuffer is stored in the same format as SSD1619 RAM:
 * one byte = 8 horizontal pixels, 1 = white, 0 = black.
 */
extern uint8_t EPD_GRAM[EPD_HEIGHT][EPD_WIDTH_BYTES];

/* ---- GPIO Pin Macros (reuse OLED pins + new BUSY) ---- */

/* CS - Chip Select (active low) */
#define EPD_CS_Clr()    DL_GPIO_clearPins(GPIOC, GPIO_GRP_0_CS_PIN)
#define EPD_CS_Set()    DL_GPIO_setPins(GPIOC, GPIO_GRP_0_CS_PIN)

/* RST - Reset (active low) */
#define EPD_RST_Clr()   DL_GPIO_clearPins(GPIOB, GPIO_GRP_0_RES_PIN)
#define EPD_RST_Set()   DL_GPIO_setPins(GPIOB, GPIO_GRP_0_RES_PIN)

/* DC - Data/Command (0=command, 1=data) */
#define EPD_DC_Clr()    DL_GPIO_clearPins(GPIOC, GPIO_GRP_0_DC_PIN)
#define EPD_DC_Set()    DL_GPIO_setPins(GPIOC, GPIO_GRP_0_DC_PIN)

/* SCK - Serial Clock */
#define EPD_SCLK_Clr()  DL_GPIO_clearPins(GPIOB, GPIO_GRP_0_D0_PIN)
#define EPD_SCLK_Set()  DL_GPIO_setPins(GPIOB, GPIO_GRP_0_D0_PIN)

/* MOSI - Serial Data */
#define EPD_SDIN_Clr()  DL_GPIO_clearPins(GPIOB, GPIO_GRP_0_D1_PIN)
#define EPD_SDIN_Set()  DL_GPIO_setPins(GPIOB, GPIO_GRP_0_D1_PIN)

/* BUSY - Busy Status (input: LOW=busy, HIGH=idle) */
#define EPD_BUSY_READ() DL_GPIO_readPins(GPIOC, GPIO_GRP_0_BUSY_PIN)

/* ---- SSD1619 / SSD1619A-like Command Set ---- */
#define EPD_CMD_DRIVER_OUTPUT_CTRL        0x01
#define EPD_CMD_BOOSTER_SOFT_START        0x0C
#define EPD_CMD_GATE_SCAN_START_POS       0x0F
#define EPD_CMD_DEEP_SLEEP                0x10
#define EPD_CMD_DATA_ENTRY_MODE           0x11
#define EPD_CMD_SW_RESET                  0x12
#define EPD_CMD_TEMP_SENSOR_CTRL          0x18
#define EPD_CMD_MASTER_ACTIVATION         0x20
#define EPD_CMD_DISPLAY_UPDATE_CTRL1      0x21
#define EPD_CMD_DISPLAY_UPDATE_CTRL2      0x22
#define EPD_CMD_WRITE_RAM_BW              0x24
#define EPD_CMD_WRITE_RAM_RED             0x26
#define EPD_CMD_LOAD_LUT                  0x2C
#define EPD_CMD_SET_DUMMY_LINE_PERIOD     0x3A
#define EPD_CMD_SET_GATE_LINE_WIDTH       0x3B
#define EPD_CMD_BORDER_WAVEFORM           0x3C
#define EPD_CMD_SET_RAM_X_RANGE           0x44
#define EPD_CMD_SET_RAM_Y_RANGE           0x45
#define EPD_CMD_AUTO_WRITE_RED_RAM        0x46
#define EPD_CMD_AUTO_WRITE_BW_RAM         0x47
#define EPD_CMD_SET_RAM_X_ADDR            0x4E
#define EPD_CMD_SET_RAM_Y_ADDR            0x4F
#define EPD_CMD_ANALOG_BLOCK_CTRL         0x74
#define EPD_CMD_DIGITAL_BLOCK_CTRL        0x7E

/* ---- API Functions ---- */

/* Low-level */
void EPD_WR_Byte(uint8_t dat, uint8_t cmd);
void EPD_WaitBusy(void);

/*
 * wait parameter for display functions:
 *   0 = return immediately after sending commands
 *   1 = wait until BUSY pin goes low (display update complete)
 */

/* Init / Power */
void EPD_Init(uint8_t wait);
void EPD_DeepSleep(uint8_t wait);

/* Display Update */
void EPD_Update(uint8_t wait);
void EPD_ClearBuffer(uint8_t color);
void EPD_Clear(uint8_t wait);
void EPD_Refresh_Gram(uint8_t wait);
void EPD_ClearThenRefresh_Gram(uint8_t wait);

/* Drawing (operate on GRAM) */
void EPD_DrawPoint(uint16_t x, uint16_t y, uint8_t t);
void EPD_Fill(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint8_t color);

/* Text (reuse oledfont.h fonts, with scaling) */
void EPD_ShowChar(uint16_t x, uint16_t y, uint8_t chr, uint8_t size);
void EPD_ShowString(uint16_t x, uint16_t y, const char *str, uint8_t size);
void EPD_ShowNum(uint16_t x, uint16_t y, uint32_t num, uint8_t len, uint8_t size);
void EPD_ShowCHinese(uint16_t x, uint16_t y, uint8_t no);

/* Bitmap */
void EPD_DrawBMP(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, const uint8_t *bmp);

#endif /* __EPAPER_H */
