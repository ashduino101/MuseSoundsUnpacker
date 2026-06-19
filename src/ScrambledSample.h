//
// Created by ash on 4/11/26.
//

#ifndef SCRAMBLEDSAMPLE_H
#define SCRAMBLEDSAMPLE_H

#include <cstdint>

constexpr uint16_t positionMul = 0x2408;
constexpr uint16_t baseUnscrambleXor = 0x199C;
constexpr uint16_t cycleMul = 0x2040;

void unscramble(int64_t filepos, uint16_t* ptr, uint64_t length);

#endif //SCRAMBLEDSAMPLE_H
