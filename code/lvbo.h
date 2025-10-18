#ifndef __LUBO_H
#define __LUBO_H


#include "fun.h"

void applyFirstOrderFilter(uint16_t* input, uint16_t* output, uint32_t length);
uint16_t firstOrderFilter(uint16_t newSample, uint16_t prevFiltered);


#endif


