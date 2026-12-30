#ifndef WORKBENCH_SHA256_H
#define WORKBENCH_SHA256_H
#include <stddef.h>
#include <stdint.h>
typedef struct {
    uint32_t state[8];
    uint64_t bit_count;
    uint8_t block[64];
    size_t block_length;
} WbSha256;
void wb_sha256_init(WbSha256 *ctx);
void wb_sha256_update(WbSha256 *ctx, const void *data, size_t length);
void wb_sha256_final(WbSha256 *ctx, uint8_t digest[32]);
void wb_sha256_hex(const uint8_t digest[32], char out[65]);
#endif
