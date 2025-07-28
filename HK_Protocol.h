#ifndef _HK_PROTOCOL_H
#define _HK_PROTOCOL_H
#include "stdint.h"


#define Bin_Data_header             0x11
#define Bin_Data_end                0x21

#define DATA_SIZE                   1024//8192//4096
#define FLASH_START_ADDR            0x000000

typedef struct {
    uint8_t header;
    uint8_t order;
    uint8_t addr[3];
    uint8_t data[DATA_SIZE];
    uint8_t checksum[4];
    uint8_t end;
} Bin_Data_t;


enum {
    ERASE_CHIP_ORDER,
    SENT_BIN_DATA_ORDER,
    FINISH_ORDER
};




uint32_t Calc_Checksum(const uint8_t* data, size_t length);
void init_bin_data(Bin_Data_t *bin_data, uint8_t order, const uint8_t addr[3], const uint8_t *data, uint8_t checksum[4]);



#endif
