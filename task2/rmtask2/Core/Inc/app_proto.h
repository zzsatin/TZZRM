/**
 * @file    app_proto.h
 * @brief   业务层 · 协议解析（组帧 / CRC / 解 float）
 *
 * 协议帧（20 字节，小端）：
 *   0~1   AA 55        帧头
 *   2     01           命令码：电机反馈
 *   3     0C           负载长度 = 12
 *   4~7   float        speed    (rpm)
 *   8~11  float        position (°)
 *   12~15 float        current  (A)
 *   16~17 CRC_L CRC_H  CRC-16/MODBUS，覆盖 0~15
 *   18~19 0D 0A        帧尾
 */
#ifndef APP_PROTO_H
#define APP_PROTO_H

#include <stdint.h>

#define PROTO_FRAME_LEN   20u
#define PROTO_PAYLOAD_LEN 12u

#define PROTO_H1          0xAAu
#define PROTO_H2          0x55u
#define PROTO_CMD_MOTOR   0x01u
#define PROTO_TAIL0       0x0Du
#define PROTO_TAIL1       0x0Au

/* 解析结果 */
typedef struct
{
    float speed;
    float position;
    float current;
} motor_feedback;

/* 最近一帧有效数据 */
extern volatile motor_feedback g_motor;

/* 统计计数器 */
extern volatile uint32_t proto_bytes;    /* 收到的总字节数 */
extern volatile uint32_t proto_ok;       /* 成功解析的帧数 */
extern volatile uint32_t proto_crc_err;  /* CRC 校验失败次数 */
extern volatile uint32_t proto_fmt_err;  /* 帧头/长度/帧尾不合法次数 */

/**
 * @brief 喂入一批数据（在 uarttask 里调用）。
 *
 * 内部流程：追加到缓冲 → 循环找完整帧 → 校验 → 解析。
 * 半帧会留在缓冲里，等下一批到齐。
 */
void app_proto_feed(const uint8_t *data, uint16_t len);

#endif /* APP_PROTO_H */
