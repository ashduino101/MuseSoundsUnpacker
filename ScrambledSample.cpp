//
// Created by ash on 4/11/26.
//

#include "ScrambledSample.h"

void unscramble(int64_t filepos, char* input, const uint64_t length) {
    if (length == 0) return;
    const uint32_t alignCheck = filepos & 1;
    auto* nextEvenByte = (uint16_t*)(input + alignCheck);

    if (alignCheck != 0) {
        *input = *input ^ (uint8_t)(((filepos + 0x1ffff) >> 1) * (mul + add[0]) >> 8);
    }

    const uint64_t alignEnd = length & 1 ^ alignCheck;
    auto* alignedEnd = (uint16_t*)(input + (length - alignEnd));
    if (alignedEnd <= nextEvenByte) {
        if (alignEnd != 0) {
            *(uint8_t*)alignedEnd = (uint8_t) *alignedEnd ^ (uint8_t)((((size_t)alignedEnd + ((size_t)filepos - (size_t)input)) * 4 & 0xf8U) + 0x9c);
        }
        return;
    }

    filepos = (alignCheck + filepos) >> 1;
    uint16_t* endPos = nextEvenByte + 1;
    if (nextEvenByte + 1 < alignedEnd) {
        endPos = alignedEnd;
    }
    if (29 < ~(uint64_t)nextEvenByte + (int64_t)endPos) {
        uint64_t numWords = ((~(uint64_t)nextEvenByte + (int64_t)endPos) >> 1) + 1;
        uint64_t numFullBlockWords = numWords & 0xfffffffffffffff0;

        auto wordPos = (int16_t)(filepos & 0xffff);
        int64_t offset = 0;

        uint64_t bytesRemaining = ((numFullBlockWords - 16) >> 4) + 1;

        if (numFullBlockWords - 16 == 0) {
            for (int i = 0; i < 8; i++) {
                const uint16_t k = (wordPos + i) * mul;
                *(nextEvenByte + offset + i)     ^= k + add[0];
                *(nextEvenByte + offset + i + 8) ^= k + add[1];
            }
        } else {
            uint64_t minBytesRemaining = bytesRemaining & 0xfffffffffffffffe;
            do {
                for (int i = 0; i < 8; i++) {
                    const uint16_t k = (wordPos + i) * mul;
                    *(nextEvenByte + offset + i)      ^= k + add[0];
                    *(nextEvenByte + offset + i + 8)  ^= k + add[1];
                    *(nextEvenByte + offset + i + 16) ^= k + add[2];
                    *(nextEvenByte + offset + i + 24) ^= k + add[3];
                }

                offset += 32;
                wordPos += 32;
                minBytesRemaining -= 2;
            } while (minBytesRemaining != 0);

            if ((bytesRemaining & 1) != 0) {
                for (int i = 0; i < 8; i++) {
                    const uint32_t k = (wordPos + i) * mul;
                    *(nextEvenByte + offset + i)     ^= k + add[0];
                    *(nextEvenByte + offset + i + 8) ^= k + add[1];
                }
            }
        }
        if (numWords == numFullBlockWords) {
            if (alignEnd != 0) {
                *(uint8_t*)alignedEnd = (uint8_t)*alignedEnd ^ (uint8_t)((((uint64_t)alignedEnd + (filepos - (uint64_t)input)) * 4 & 0xf8U) + 0x9c);
            }
        }
        filepos += numFullBlockWords;
        nextEvenByte = nextEvenByte + numFullBlockWords;
    }

    int tailPosStart = filepos * mul + add[0];
    endPos = nextEvenByte;
    do {
        *nextEvenByte = *nextEvenByte ^ (uint16_t)tailPosStart;
        nextEvenByte++;
        endPos++;
        tailPosStart += mul;
    } while (endPos < alignedEnd);

    if (alignEnd != 0) {
        *(uint8_t*)alignedEnd = (uint8_t) *alignedEnd ^ (uint8_t)((((size_t)alignedEnd + ((size_t)filepos - (size_t)input)) * 4 & 0xf8U) + 0x9c);
    }
}
