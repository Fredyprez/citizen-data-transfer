#pragma once
#include <Arduino.h>

struct BenchState {
    volatile bool active;
    uint8_t dev_addr;
    uint8_t stage;
    uint32_t block_size;
    uint32_t lba;
    uint32_t blocks_left;
    uint16_t blocks_per_read;
    uint32_t reads;
    uint32_t t_start_us;
};
extern BenchState s_bench;
extern volatile bool s_bench_pending;
void bench_begin(uint8_t dev_addr);