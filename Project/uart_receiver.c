#include "uart_receiver.h"
#include "ti_msp_dl_config.h"

/* ---- Ring Buffer ---- */
#define RX_BUF_SIZE  128
#define RX_BUF_MASK  (RX_BUF_SIZE - 1)

static volatile uint8_t rx_buf[RX_BUF_SIZE];
static volatile uint8_t rx_head = 0;
static volatile uint8_t rx_tail = 0;

/* ---- Line Accumulator ---- */
#define LINE_BUF_SIZE  32
static uint8_t line_buf[LINE_BUF_SIZE];
static uint8_t line_idx = 0;

/* ---- Global Data ---- */
volatile pc_metrics_t g_pc_metrics = {0};
volatile uint8_t g_pc_data_ready = 0;

/* ---- ISR (keep minimal, never call disable/clear inside) ---- */
void UART_1_INST_IRQHandler(void)
{
    switch (DL_UART_Main_getPendingInterrupt(UART_1_INST)) {
        case DL_UART_MAIN_IIDX_RX:
        {
            uint8_t ch = (uint8_t)DL_UART_Main_receiveData(UART_1_INST);
            uint8_t next = (rx_head + 1) & RX_BUF_MASK;

            if (next != rx_tail) {
                rx_buf[rx_head] = ch;
                rx_head = next;
            }
            break;
        }
        default:
            break;
    }
}

/* ---- Init ---- */
void UART_Receiver_Init(void)
{
    NVIC_ClearPendingIRQ(UART_1_INST_INT_IRQN);
    DL_UART_Main_enableInterrupt(UART_1_INST, DL_UART_MAIN_INTERRUPT_RX);
    NVIC_EnableIRQ(UART_1_INST_INT_IRQN);
}

/* ---- Line Parser ---- */
static float parse_float(const uint8_t *str, uint8_t len)
{
    uint8_t i = 0;
    float val = 0.0f;
    uint8_t decimal = 0;

    while (i < len && (str[i] < '0' || str[i] > '9')) i++;

    while (i < len && str[i] >= '0' && str[i] <= '9') {
        val = val * 10.0f + (float)(str[i] - '0');
        i++;
    }

    if (i < len && str[i] == '.') {
        i++;
        if (i < len && str[i] >= '0' && str[i] <= '9') {
            val += (float)(str[i] - '0') / 10.0f;
            i++;
        }
    }

    return val;
}

static void ParseLine(const uint8_t *line, uint8_t len)
{
    float val;

    if (len < 3) return;

    /* END frame marker */
    if (line[0] == 'E' && line[1] == 'N' && line[2] == 'D') {
        g_pc_metrics.valid++;
        g_pc_data_ready = 1;
        return;
    }

    /* TIME: 4-char key, colon at position 4 */
    if (len >= 6 && line[0] == 'T' && line[1] == 'I' && line[2] == 'M' &&
        line[3] == 'E' && line[4] == ':') {
        uint8_t n = len - 6;
        uint8_t i;
        if (n > 16) n = 16;
        for (i = 0; i < n; i++) g_pc_metrics.time_str[i] = (char)line[i + 6];
        g_pc_metrics.time_str[n] = '\0';
        return;
    }

    /* CPU / MEM / DSK: 3-char key, colon at position 3 */
    if (len >= 6 && line[3] == ':' && line[4] == ' ') {
        val = parse_float(line + 5, len - 5);

        if (line[0] == 'C' && line[1] == 'P' && line[2] == 'U') {
            g_pc_metrics.cpu = val;
        } else if (line[0] == 'M' && line[1] == 'E' && line[2] == 'M') {
            g_pc_metrics.mem = val;
        } else if (line[0] == 'D' && line[1] == 'S' && line[2] == 'K') {
            g_pc_metrics.dsk = val;
        } else if (line[0] == 'G' && line[1] == 'P' && line[2] == 'U') {
            g_pc_metrics.gpu = val;
        } else if (line[0] == 'F' && line[1] == 'P' && line[2] == 'S') {
            g_pc_metrics.fps = val;
        }
    }
}

/* ---- Process (call from main loop) ---- */
void UART_Receiver_Process(void)
{
    while (rx_head != rx_tail) {
        uint8_t ch = rx_buf[rx_tail];
        rx_tail = (rx_tail + 1) & RX_BUF_MASK;

        if (ch == '\n') {
            if (line_idx > 0) {
                line_buf[line_idx] = '\0';
                ParseLine(line_buf, line_idx);
                line_idx = 0;
            }
        } else if (ch == '\r') {
        } else if (line_idx < (LINE_BUF_SIZE - 1)) {
            line_buf[line_idx++] = ch;
        }
    }
}
