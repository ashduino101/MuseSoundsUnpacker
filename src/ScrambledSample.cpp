//
// Created by ash on 4/11/26.
//

#include "ScrambledSample.h"

inline void unscrambleOddByte(uint8_t *ptr, const uint64_t endPos) {
    *ptr ^= endPos * 8 / 2 + (baseUnscrambleXor & 0xff);
}

inline void unscrambleBlock(uint16_t *ptr, const uint16_t wordPos, const int numCycles) {
    for (int i = 0; i < numCycles; i++) {
        for (int j = 0; j < 8; j++) {
            *(ptr + i * 8 + j) ^= baseUnscrambleXor + positionMul * (wordPos + j) + cycleMul * i;
        }
    }
}

void unscramble(const int64_t filepos, uint16_t* ptr, const uint64_t length) {
    if (length == 0) return; // don't bother processing if we have no data

    uint16_t wordOffset = 0;

    // align to even pos within file if necessary
    const bool isPosOdd = filepos & 1;
    // if we're starting on an odd byte, process that one separately
    if (isPosOdd) {
        *ptr ^= (uint8_t)((0x1ffff + filepos / 2) * (baseUnscrambleXor + positionMul) / 32);
        wordOffset++;
    }

    // is the ending position odd?
    // (if both length and position were odd, we would end up with an even end pos, so use xor here)
    const bool isEndOdd = length & 1 ^ isPosOdd;
    // if we only have a single byte, just process it here and return
    // FIXME: this is super ugly
    if ((isPosOdd && !isEndOdd && length <= 2) || ((isPosOdd || isEndOdd) && length == 1)) {
        if (isEndOdd)
            unscrambleOddByte((uint8_t*) ptr + length - 1, filepos + length - 1);
        return;
    }

    // file position in words (from the first word at an even position) -- masked for 16-bit xor
    const uint16_t fileWordPos = (filepos + isPosOdd) / 2;
    const uint64_t numWords = length > 1 ? (length - isEndOdd) / 2 : 0;
    if (numWords >= 16) {  // do we have at least one 16-word (32-byte) block?
        const uint64_t numHalfBlocks = numWords / 16;

        if (numHalfBlocks == 1) {  // we only have half of a full block (2 cycles)
            unscrambleBlock(ptr + wordOffset, fileWordPos + wordOffset & 0xffff, 2);
            wordOffset += 16;
        } else {  // at least 1 full block of 32 words (64 bytes, 4 cycles)
            for (uint64_t m = 0; m < numHalfBlocks; m += 2) {
                unscrambleBlock(ptr + wordOffset, fileWordPos + wordOffset & 0xffff, 4);
                wordOffset += 32;
            }

            // do we have an extra half block?
            if ((numHalfBlocks & 1) != 0) {
                unscrambleBlock(ptr + wordOffset, fileWordPos + wordOffset & 0xffff, 2);  // decode with 2 cycles
                wordOffset += 16;
            }
        }

        if (numWords == numHalfBlocks * 16 && isEndOdd)  // nice even number of words, but our end pos is still odd!
            unscrambleOddByte((uint8_t*) ptr + length - 1, filepos + length - 1);
    }

    // process tail
    for (uint64_t i = wordOffset; i < (length - isEndOdd) / 2; i++)
        *(ptr + i) ^= (uint16_t)(baseUnscrambleXor + ((fileWordPos + wordOffset & 0xffff) + i) * positionMul);

    // possible odd-offset byte at the end
    if (isEndOdd)
        unscrambleOddByte((uint8_t*) ptr + length - 1, filepos + length - 1);
}
