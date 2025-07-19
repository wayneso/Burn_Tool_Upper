#ifndef _HK_PROTOCOL_H
#define _HK_PROTOCOL_H
#include "stdint.h"

typedef struct {
    uint8_t header;                 // 0x11
    uint8_t addr[3];                // 3字节地址
    uint8_t data[256];              // 数据
    uint8_t checksum;               // XOR校验
    uint8_t end;                    // 0x21
} Bin_Data_t;


uint32_t Calc_Checksum(const uint8_t* data, size_t length);



#endif
