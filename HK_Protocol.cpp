#include "HK_Protocol.h"
#include "stdint.h"
// 计算32位无符号累加和
uint32_t Calc_Checksum(const uint8_t* data, size_t length)
{
    uint32_t checksum = 0;
    for (size_t i = 0; i < length; i++)
    {
        checksum += data[i];  // 累加每个字节
    }
    return checksum;          // 返回累加结果
}

