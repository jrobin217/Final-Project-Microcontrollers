#ifndef LOOKUP_H_
#define LOOKUP_H_

#include <stdint.h>

uint8_t lookup(uint32_t row, uint32_t column,
               uint32_t size, const uint8_t *data);

#define LOOKUP() lookup(row, column, SIZE, (const uint8_t *)(ADDR))

#endif
