#include "bsp_openmv_usart.h"
#include <stdlib.h>

#define OPENMV_LINE_BUF_LEN 32U

/*
 * 本文件只处理一种最简单的 OpenMV 数据格式：距离文本。
 * 推荐 OpenMV 端发送：
 *   "15\n"          // 纯数字
 *   "D:15\n"        // 带简短前缀
 *   "distance=15\n" // 带英文前缀
 *
 * 注意：这里故意不解析 "$...#" 完整协议帧，避免把协议里的多个数字
 * 拼成一个错误距离。完整协议以后要用 yb_protocol.c 另接。
 */

/* 接收数字用的小缓冲区。8 字节足够放 7 位距离数字 + 字符串结束符 '\0'。 */
static char  rx_buf[8];

/* 当前已经存入 rx_buf 的数字字符个数。 */
static uint8_t rx_idx = 0;

/*
 * 当前这一行是否已经判定为无效。
 * 一旦收到非法字符或数字过长，本行会被标记无效，直到换行或 '#' 才清掉。
 */
static uint8_t rx_invalid_line = 0;

/* Full UART line reserved for the future startup-stop message matcher. */
static char line_buf[OPENMV_LINE_BUF_LEN];
static uint8_t line_idx = 0;
static uint8_t line_overflow = 0;

/* Set in the UART RX interrupt and read by the RaceController main loop. */
static volatile uint8_t startup_stop_event = 0;

/*
 * OpenMV 距离结果，单位 cm。
 * volatile 表示它们会在 UART 中断里改、在 main 主循环里读，防止编译器优化错。
 */
volatile int   openmv_distance = 0;
volatile uint8_t openmv_new_data = 0;   // 收到新数据标志

/* 只清掉数字缓冲，不清当前行的有效/无效状态。 */
static void OpenMV_ResetRx(void)
{
    rx_idx = 0;
}

/* 一整行处理完后，恢复到“准备接收下一行”的状态。 */
static void OpenMV_ResetLine(void)
{
    rx_idx = 0;
    rx_invalid_line = 0;
    line_idx = 0;
    line_overflow = 0;
}

/*
 * Extension point for the final OpenMV stop message.
 * Keep this disabled until the exact UART line format is agreed.
 */
static bool OpenMV_IsStartupStopLine(const char *line, uint8_t length)
{
    (void)line;
    (void)length;
    return false;
}

static void OpenMV_RecordLineByte(uint8_t c)
{
    if (line_overflow) {
        return;
    }
    if (line_idx < (OPENMV_LINE_BUF_LEN - 1U)) {
        line_buf[line_idx++] = (char)c;
    } else {
        line_overflow = 1U;
    }
}

/*
 * 遇到换行时调用：把 rx_buf 里的数字转换成整数距离。
 * 如果这一行之前已经被标记为无效，或者没有收到任何数字，就直接丢弃。
 */
static void OpenMV_CommitDistance(void)
{
    if (rx_invalid_line || rx_idx == 0) {
        OpenMV_ResetLine();
        return;
    }

    /* atoi 需要 C 字符串，所以先补 '\0'。例如 {'1','5'} -> "15"。 */
    rx_buf[rx_idx] = '\0';

    /* 更新给主循环使用的距离值，并置位“有新数据”标志。 */
    openmv_distance = atoi(rx_buf);
    openmv_new_data = 1;

    OpenMV_ResetLine();
}

/**
 * 处理OpenMV接收到的单个字节。
 * 该函数从ISR中调用，逐字节拼出距离文本，并在完整行时提交距离数据。
 */
void OpenMV_RxByte(uint8_t c)
{
    /* '\n' 或 '\r' 表示一行结束，可以尝试提交这次距离。 */
    if (c == '\n' || c == '\r')
    {
        if (!line_overflow && OpenMV_IsStartupStopLine(line_buf, line_idx)) {
            startup_stop_event = 1U;
        }
        OpenMV_CommitDistance();
    }
    else
    {
        OpenMV_RecordLineByte(c);

        if (!rx_invalid_line && c >= '0' && c <= '9') {
            /* 数字字符才真正写入 rx_buf。 */
            if (rx_idx < sizeof(rx_buf) - 1) {
                rx_buf[rx_idx++] = c;
            } else {
                /* 数字过长，认为本行不可信，丢弃到行尾。 */
                rx_invalid_line = 1;
                OpenMV_ResetRx();
            }
        } else if (!rx_invalid_line &&
                   (c == ' ' || c == '\t' || c == ':' || c == '=' ||
                    (c >= 'A' && c <= 'Z') ||
                    (c >= 'a' && c <= 'z'))) {
            /* 允许 "D:15\n"、"distance=15\n" 或 "15cm\n" 这类简单文本 */
        } else if (c == '#') {
            /* 如果误收到 "$...#" 协议帧，遇到帧尾就重置，避免污染下一行。 */
            OpenMV_ResetLine();
        } else {
            /* 负号、小数点、逗号、'$' 等字符都让本行变成无效行。 */
            rx_invalid_line = 1;
            OpenMV_ResetRx();
        }
    }
}

void OpenMV_ResetStartupStopEvent(void)
{
    startup_stop_event = 0U;
}

bool OpenMV_StartupStopEventPending(void)
{
    return startup_stop_event != 0U;
}
