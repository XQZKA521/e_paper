#include "epaper.h"
#include "delay.h"
#include "oledfont.h"

/* Framebuffer: 300 rows x 50 bytes per row */
uint8_t EPD_GRAM[EPD_HEIGHT][EPD_WIDTH_BYTES];

/* ---- Low-level SPI ---- */

/* Bit-bang one byte via SPI, NO CS control */
static void EPD_SPI_WriteByte(uint8_t dat)
{
    uint8_t i;
    for (i = 0; i < 8; i++) {
        EPD_SCLK_Clr();
        if (dat & 0x80)
            EPD_SDIN_Set();
        else
            EPD_SDIN_Clr();
        EPD_SCLK_Set();
        dat <<= 1;
    }
}

/* Send a command byte (DC=low, CS managed externally) */
void EPD_Cmd(uint8_t cmd)
{
    EPD_DC_Clr();
    EPD_CS_Clr();
    EPD_SPI_WriteByte(cmd);
    EPD_DC_Set();   /* restore DC high for subsequent data */
    EPD_CS_Set();
}

/* Send one data byte (DC=high, CS managed externally) */
void EPD_Data(uint8_t dat)
{
    EPD_DC_Set();
    EPD_CS_Clr();
    EPD_SPI_WriteByte(dat);
    EPD_CS_Set();
}

/*
 * Multi-byte command: command byte + N parameter bytes.
 * CS stays LOW for the entire sequence as SSD1619 requires.
 */
void EPD_CmdWithArgs(uint8_t cmd, const uint8_t *args, uint8_t count)
{
    uint8_t i;
    EPD_DC_Clr();
    EPD_CS_Clr();
    EPD_SPI_WriteByte(cmd);
    EPD_DC_Set();
    for (i = 0; i < count; i++) {
        EPD_SPI_WriteByte(args[i]);
    }
    EPD_CS_Set();
}

/* Legacy: EPD_WR_Byte for backward compat */
void EPD_WR_Byte(uint8_t dat, uint8_t cmd)
{
    if (cmd)
        EPD_Data(dat);
    else
        EPD_Cmd(dat);
}

void EPD_WaitBusy(void)
{
    uint32_t timeout = 1000; /* up to 10s full refresh */
    /* On this board: BUSY=HIGH means busy, LOW means idle */
    while (!(EPD_BUSY_READ())) {
        delay_ms(10);
        if (--timeout == 0) break;
    }
}

static void EPD_Reset(void)
{
    EPD_RST_Clr();
    delay_ms(20);
    EPD_RST_Set();
    delay_ms(20);
}

static void EPD_SetRamAddress(uint8_t x_addr, uint16_t y_addr)
{
    uint8_t x_args[] = { x_addr };
    uint8_t y_args[] = {
        (uint8_t)(y_addr & 0xFF),
        (uint8_t)((y_addr >> 8) & 0xFF)
    };

    EPD_CmdWithArgs(EPD_CMD_SET_RAM_X_ADDR, x_args, 1);
    EPD_CmdWithArgs(EPD_CMD_SET_RAM_Y_ADDR, y_args, 2);
}

static void EPD_WritePlane(uint8_t cmd, const uint8_t *buffer, uint8_t fill, bool use_buffer)
{
    uint16_t i;
    uint16_t len = EPD_HEIGHT * EPD_WIDTH_BYTES;

    EPD_SetRamAddress(0x00, EPD_HEIGHT - 1);

    EPD_DC_Clr();
    EPD_CS_Clr();
    EPD_SPI_WriteByte(cmd);
    EPD_DC_Set();

    for (i = 0; i < len; i++) {
        EPD_SPI_WriteByte(use_buffer ? buffer[i] : fill);
    }

    EPD_CS_Set();
}

/* ---- Init / Power ---- */

void EPD_Init(uint8_t wait)
{
    EPD_CS_Set();

    EPD_Reset();
    EPD_WaitBusy();

    {
        uint8_t args1[] = { 0x54 };
        EPD_CmdWithArgs(EPD_CMD_ANALOG_BLOCK_CTRL, args1, 1);
    }
    {
        uint8_t args1[] = { 0x3B };
        EPD_CmdWithArgs(EPD_CMD_DIGITAL_BLOCK_CTRL, args1, 1);
    }

    EPD_Cmd(EPD_CMD_SW_RESET);
    EPD_WaitBusy();

    {
        uint8_t args3[] = {
            (uint8_t)((EPD_HEIGHT - 1) & 0xFF),
            (uint8_t)(((EPD_HEIGHT - 1) >> 8) & 0xFF),
            0x00
        };
        EPD_CmdWithArgs(EPD_CMD_DRIVER_OUTPUT_CTRL, args3, 3);
    }
    {
        uint8_t args1[] = { 0x01 };
        EPD_CmdWithArgs(EPD_CMD_DATA_ENTRY_MODE, args1, 1);
    }
    {
        uint8_t args2[] = { 0x00, (uint8_t)(EPD_WIDTH_BYTES - 1) };
        EPD_CmdWithArgs(EPD_CMD_SET_RAM_X_RANGE, args2, 2);
    }
    {
        uint8_t args4[] = {
            0x00, 0x00,
            (uint8_t)((EPD_HEIGHT - 1) & 0xFF),
            (uint8_t)(((EPD_HEIGHT - 1) >> 8) & 0xFF)
        };
        EPD_CmdWithArgs(EPD_CMD_SET_RAM_Y_RANGE, args4, 4);
    }

    EPD_SetRamAddress(0x00, EPD_HEIGHT - 1);

    {
        uint8_t args1[] = { 0x05 };
        EPD_CmdWithArgs(EPD_CMD_BORDER_WAVEFORM, args1, 1);
    }
    {
        uint8_t args1[] = { 0x80 };
        EPD_CmdWithArgs(EPD_CMD_TEMP_SENSOR_CTRL, args1, 1);
    }
    {
        uint8_t args1[] = { 0x2C };
        EPD_CmdWithArgs(EPD_CMD_SET_DUMMY_LINE_PERIOD, args1, 1);
    }
    {
        uint8_t args1[] = { 0x0A };
        EPD_CmdWithArgs(EPD_CMD_SET_GATE_LINE_WIDTH, args1, 1);
    }
    {
        uint8_t args3[] = { 0xD7, 0xD6, 0x9D };
        EPD_CmdWithArgs(EPD_CMD_BOOSTER_SOFT_START, args3, 3);
    }
    {
        uint8_t args2[] = { 0x00, 0x80 };
        EPD_CmdWithArgs(EPD_CMD_DISPLAY_UPDATE_CTRL1, args2, 2);
    }
    {
        uint8_t args1[] = { 0xB1 };
        EPD_CmdWithArgs(EPD_CMD_LOAD_LUT, args1, 1);
    }
    EPD_Cmd(EPD_CMD_MASTER_ACTIVATION);
    if (wait) EPD_WaitBusy();
}

void EPD_DeepSleep(uint8_t wait)
{
    uint8_t args1[] = { 0x01 };
    EPD_CmdWithArgs(EPD_CMD_DEEP_SLEEP, args1, 1);
    delay_ms(10);
    if (wait) EPD_WaitBusy();
}

/* ---- Display Update ---- */

void EPD_Update(uint8_t wait)
{
    uint8_t args1[] = { 0xF7 };
    EPD_CmdWithArgs(EPD_CMD_DISPLAY_UPDATE_CTRL2, args1, 1);
    EPD_Cmd(EPD_CMD_MASTER_ACTIVATION);
    delay_ms(50);
    if (wait) {
        EPD_WaitBusy();
        delay_ms(100);
    }
}

void EPD_ClearBuffer(uint8_t color)
{
    uint16_t y;
    uint16_t x;
    uint8_t fill = color ? 0x00 : 0xFF;

    for (y = 0; y < EPD_HEIGHT; y++) {
        for (x = 0; x < EPD_WIDTH_BYTES; x++) {
            EPD_GRAM[y][x] = fill;
        }
    }
}

void EPD_Clear(uint8_t wait)
{
    EPD_ClearBuffer(0);
    EPD_WritePlane(EPD_CMD_WRITE_RAM_BW, &EPD_GRAM[0][0], 0xFF, false);
    EPD_WritePlane(EPD_CMD_WRITE_RAM_RED, &EPD_GRAM[0][0], 0x00, false);
    EPD_Update(wait);
}

void EPD_Refresh_Gram(uint8_t wait)
{
    EPD_WritePlane(EPD_CMD_WRITE_RAM_BW, &EPD_GRAM[0][0], 0xFF, true);
    EPD_WritePlane(EPD_CMD_WRITE_RAM_RED, &EPD_GRAM[0][0], 0x00, false);
    EPD_Update(wait);
}

void EPD_ClearThenRefresh_Gram(uint8_t wait)
{
    EPD_WritePlane(EPD_CMD_WRITE_RAM_BW, &EPD_GRAM[0][0], 0xFF, false);
    EPD_WritePlane(EPD_CMD_WRITE_RAM_RED, &EPD_GRAM[0][0], 0xFF, false);
    EPD_Update(1);

    EPD_WritePlane(EPD_CMD_WRITE_RAM_BW, &EPD_GRAM[0][0], 0xFF, true);
    EPD_WritePlane(EPD_CMD_WRITE_RAM_RED, &EPD_GRAM[0][0], 0x00, false);
    EPD_Update(wait);
}

/* ---- Drawing ---- */

void EPD_DrawPoint(uint16_t x, uint16_t y, uint8_t t)
{
    uint8_t x_byte, bit_mask;

    if (x >= EPD_WIDTH || y >= EPD_HEIGHT) return;

    x_byte = x / 8;
    bit_mask = (uint8_t)(0x80 >> (x % 8));

    if (t) {
        EPD_GRAM[y][x_byte] &= (uint8_t)~bit_mask;
    } else {
        EPD_GRAM[y][x_byte] |= bit_mask;
    }
}

void EPD_Fill(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint8_t color)
{
    uint16_t x, y;
    for (y = y0; y <= y1; y++) {
        for (x = x0; x <= x1; x++) {
            EPD_DrawPoint(x, y, color);
        }
    }
}

/* ---- Text Rendering ---- */

void EPD_ShowChar(uint16_t x, uint16_t y, uint8_t chr, uint8_t size)
{
    uint8_t c, col, bit;
    uint16_t sx, sy;

    if (chr < ' ') return;
    c = chr - ' ';

    for (col = 0; col < 8; col++) {
        uint8_t upper = F8X16[c * 16 + col];
        uint8_t lower = F8X16[c * 16 + 8 + col];

        for (bit = 0; bit < 8; bit++) {
            if (upper & (1U << bit)) {
                for (sy = 0; sy < size; sy++) {
                    for (sx = 0; sx < size; sx++) {
                        EPD_DrawPoint(x + col * size + sx, y + bit * size + sy, 1);
                    }
                }
            }
            if (lower & (1U << bit)) {
                for (sy = 0; sy < size; sy++) {
                    for (sx = 0; sx < size; sx++) {
                        EPD_DrawPoint(x + col * size + sx, y + (bit + 8) * size + sy, 1);
                    }
                }
            }
        }
    }
}

void EPD_ShowString(uint16_t x, uint16_t y, const char *str, uint8_t size)
{
    while (*str) {
        EPD_ShowChar(x, y, (uint8_t)*str, size);
        x += 8 * size;
        if (x + 8 * size > EPD_WIDTH) {
            x = 0;
            y += 16 * size;
        }
        str++;
    }
}

static uint32_t epd_pow(uint8_t m, uint8_t n)
{
    uint32_t result = 1;
    while (n--) result *= m;
    return result;
}

void EPD_ShowNum(uint16_t x, uint16_t y, uint32_t num, uint8_t len, uint8_t size)
{
    uint8_t t, temp;
    uint8_t enshow = 0;

    for (t = 0; t < len; t++) {
        temp = (num / epd_pow(10, len - t - 1)) % 10;
        if (enshow == 0 && t < (len - 1)) {
            if (temp == 0) {
                EPD_ShowChar(x + (8 * size) * t, y, ' ', size);
                continue;
            } else {
                enshow = 1;
            }
        }
        EPD_ShowChar(x + (8 * size) * t, y, temp + '0', size);
    }
}

void EPD_ShowCHinese(uint16_t x, uint16_t y, uint8_t no)
{
    uint8_t t, j;

    for (t = 0; t < 16; t++) {
        uint8_t dat = Hzk[2 * no][t];
        for (j = 0; j < 8; j++) {
            if (dat & (0x80 >> j)) {
                EPD_DrawPoint(x + j, y + t, 1);
            }
        }
    }

    for (t = 0; t < 16; t++) {
        uint8_t dat = Hzk[2 * no + 1][t];
        for (j = 0; j < 8; j++) {
            if (dat & (0x80 >> j)) {
                EPD_DrawPoint(x + 8 + j, y + t, 1);
            }
        }
    }
}

void EPD_DrawBMP(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, const uint8_t *bmp)
{
    uint16_t x, y;
    uint16_t idx = 0;

    for (y = y0; y < y1; y++) {
        for (x = x0; x < x1; x += 8) {
            uint8_t dat = bmp[idx++];
            uint8_t j;
            for (j = 0; j < 8; j++) {
                if (x + j < x1) {
                    EPD_DrawPoint(x + j, y, (dat & (0x80 >> j)) ? 0 : 1);
                }
            }
        }
    }
}
