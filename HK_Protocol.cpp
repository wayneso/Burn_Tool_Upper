#include "HK_Protocol.h"
#include "stdint.h"
#include <stdint.h>
#include <string.h>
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

// 初始化结构体函数
void init_bin_data(Bin_Data_t *bin_data, uint8_t order, const uint8_t addr[3], const uint8_t *data) {
    // 设置帧头和帧尾
    bin_data->header = Bin_Data_header;
    bin_data->end = Bin_Data_end;

    // 设置命令
    bin_data->order = order;

    // 设置地址
    memcpy(bin_data->addr, addr, 3);

    // 设置数据并计算校验和
    if (data != NULL) {
        memcpy(bin_data->data, data, 256);
        bin_data->checksum = 0;
        for (int i = 0; i < 256; i++) {
            bin_data->checksum ^= data[i];
        }
    } else {
        memset(bin_data->data, 0, 256);
        bin_data->checksum = 0;
    }
}
