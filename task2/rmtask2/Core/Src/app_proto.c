// app_proto.c -- 协议解析：字节流 -> 20 字节帧 -> 3 个 float
// 帧格式：AA 55 | 01 | 0C | speed(4) position(4) current(4) | CRC_L CRC_H | 0D 0A

#include "app_proto.h"
#include <string.h>
#include <stdbool.h>

#define PROTO_BUF_SIZE   128u

static uint8_t  parse_buf[PROTO_BUF_SIZE];
static uint16_t parse_len;

volatile motor_feedback g_motor;
volatile uint32_t proto_bytes;
volatile uint32_t proto_ok;
volatile uint32_t proto_crc_err;
volatile uint32_t proto_fmt_err;

// 一帧的判定结果
typedef enum
{
    FRAME_OK = 0,
    FRAME_INCOMPLETE,
    FRAME_BAD_HEADER,
    FRAME_BAD_LEN,
    FRAME_BAD_TAIL,
    FRAME_BAD_CRC,
} frame_result;

// 追加数据；一波就超缓冲说明协议对不上，清空重来
static void buf_append(const uint8_t *data, uint16_t len)
{
    if ((uint32_t)parse_len + (uint32_t)len > (uint32_t)PROTO_BUF_SIZE)
    {
        parse_len = 0;
        proto_fmt_err++;
    }
    memcpy(&parse_buf[parse_len], data, len);
    parse_len = (uint16_t)(parse_len + len);
}

// 从头部丢弃 n 字节
static void buf_drop(uint16_t n)
{
    if (n >= parse_len)
    {
        parse_len = 0;
        return;
    }
    memmove(parse_buf, parse_buf + n, (size_t)(parse_len - n));
    parse_len = (uint16_t)(parse_len - n);
}

static uint16_t       buf_len(void)  { return parse_len; }
static const uint8_t *buf_head(void) { return parse_buf; }

// CRC16：0x1021 的反射形式(0x8408)、初值 0xFFFF，与 DJI get_CRC16_check_sum 一致
static uint16_t crc16_calc(const uint8_t *d, uint16_t n)
{
    uint16_t crc = 0xFFFFu;

    while (n--)
    {
        crc ^= *d++;
        for (int i = 0; i < 8; i++)
        {
            crc = (crc & 1u) ? (uint16_t)((crc >> 1) ^ 0x8408u)
                             : (uint16_t)(crc >> 1);
        }
    }
    return crc;
}

static bool proto_check_header(const uint8_t *f) { return (f[0] == PROTO_H1) && (f[1] == PROTO_H2); }
static bool proto_check_len(const uint8_t *f)    { return f[3] == PROTO_PAYLOAD_LEN; }
static bool proto_check_tail(const uint8_t *f)   { return (f[18] == PROTO_TAIL0) && (f[19] == PROTO_TAIL1); }

static bool proto_check_crc(const uint8_t *f)
{
    uint16_t crc_rx = (uint16_t)(f[16] | ((uint16_t)f[17] << 8));   // 低字节在前

    return crc_rx == crc16_calc(f, PROTO_FRAME_LEN - 4);
}

static void proto_decode(const uint8_t *f, motor_feedback *out)
{
    memcpy(&out->speed,    &f[4],  sizeof(float));
    memcpy(&out->position, &f[8],  sizeof(float));
    memcpy(&out->current,  &f[12], sizeof(float));
}

// 判一帧：返回结论；*consumed = 成功 20 / 失败 1 / 数据不够 0
static frame_result proto_extract(const uint8_t *buf, uint16_t avail,
                                  uint16_t *consumed, motor_feedback *out)
{
    *consumed = 1;

    if (avail < PROTO_FRAME_LEN)  { *consumed = 0; return FRAME_INCOMPLETE; }
    if (!proto_check_header(buf)) { return FRAME_BAD_HEADER; }
    if (!proto_check_len(buf))    { return FRAME_BAD_LEN; }
    if (!proto_check_tail(buf))   { return FRAME_BAD_TAIL; }
    if (!proto_check_crc(buf))    { return FRAME_BAD_CRC; }

    proto_decode(buf, out);
    *consumed = PROTO_FRAME_LEN;
    return FRAME_OK;
}

void app_proto_feed(const uint8_t *data, uint16_t len)
{
    proto_bytes += len;
    buf_append(data, len);

    while (buf_len() >= PROTO_FRAME_LEN)
    {
        uint16_t       consumed = 0;
        motor_feedback fb;

        switch (proto_extract(buf_head(), buf_len(), &consumed, &fb))
        {
        case FRAME_OK:         g_motor = fb; proto_ok++;  break;
        case FRAME_BAD_CRC:    proto_crc_err++;           break;
        case FRAME_BAD_LEN:
        case FRAME_BAD_TAIL:   proto_fmt_err++;           break;
        case FRAME_BAD_HEADER:                            break;   // 帧头不符，静默滑过
        case FRAME_INCOMPLETE:
        default:               return;                             // 等下一批
        }

        if (consumed == 0)
        {
            return;
        }
        buf_drop(consumed);
    }
}
