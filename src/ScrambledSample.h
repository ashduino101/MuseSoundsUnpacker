//
// Created by ash on 4/11/26.
//

#ifndef SCRAMBLEDSAMPLE_H
#define SCRAMBLEDSAMPLE_H

#include <cstddef>
#include <cstdint>


constexpr uint16_t mul = 0x2408;
// a ^ b ^ c ^ d = 0 (not sure why?)
constexpr uint16_t add[4] = {
    0b0001100110011100U, // 0x199C
    0b0011100111011100U, // 0x39DC
    0b0101101000011100U, // 0x5A1C
    0b0111101001011100U  // 0x7A5C
};

void unscramble(int64_t filepos, char* input, uint64_t length);

#endif //SCRAMBLEDSAMPLE_H
