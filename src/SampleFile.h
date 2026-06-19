//
// Created by ash on 2/11/26.
//

#ifndef SAMPLEFILE_H
#define SAMPLEFILE_H
#include <cstring>
#include <istream>
#include <vector>
#include <mbedtls/aes.h>

#include "ScrambledSample.h"

typedef struct {
    char *name;
    uint64_t startPos;
    uint64_t endPos;
} SampleEntry;

const unsigned char scramble_key[32] = {
    0xd1, 0x2f, 0x3f, 0x8c, 0x43, 0x71, 0xd8, 0xc1,
    0xa6, 0x15, 0x8e, 0xf7, 0xea, 0x6e, 0xa1, 0x46,
    0x51, 0x91, 0xd7, 0xf1, 0x3e, 0x8f, 0xa7, 0x18,
    0x81, 0x9a, 0xb6, 0xc1, 0x70, 0x0d, 0x1c, 0x0f
  };

class SampleFile {
public:
    explicit SampleFile(std::istream *fp);

    ~SampleFile();

    char* type() const;

    const std::vector<SampleEntry> &entries();

    const uint8_t *getEntry(const SampleEntry &e) const;

private:
    std::istream *_f;
    uint8_t *_blockData;
    uint64_t _blockDataStart;
    uint64_t _blockDataLen;
    std::vector<SampleEntry> _entries;
    char *_type;
};

#endif //SAMPLEFILE_H
