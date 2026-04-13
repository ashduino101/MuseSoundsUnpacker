//
// Created by ash on 2/11/26.
//

#ifndef MSCORE_SPX_H
#define MSCORE_SPX_H
#include <cstdint>
#include <istream>
#include <map>

#include "BinaryReader.h"

const uint8_t spx_aes_key_v1[32] = {
    0xc7, 0x57, 0x81, 0xc7, 0x2d, 0xf6, 0x14, 0xad,
    0x94, 0xa5, 0x32, 0xb3, 0x00, 0x87, 0x41, 0x9a,
    0xc6, 0xc9, 0x14, 0xbd, 0x83, 0x06, 0x6e, 0x40,
    0xaf, 0x6f, 0x2b, 0x0c, 0x04, 0x4d, 0x7c, 0x0f
};
const uint8_t spx_aes_key_v2[32] = {
    0x62, 0xd7, 0x3f, 0x8c, 0x43, 0x9d, 0x1a, 0x1b,
    0x03, 0x8d, 0x71, 0x91, 0xf5, 0x81, 0x46, 0xa9,
    0x6c, 0x95, 0xae, 0xef, 0xa7, 0x14, 0x83, 0x91,
    0x6d, 0xd5, 0x7a, 0xa3, 0x45, 0x85, 0x19, 0x23
};
const uint8_t spx_aes_key_v3[32] = {
    0x15, 0xf0, 0x3e, 0x98, 0x1a, 0x03, 0x80, 0x34,
    0xd6, 0x8d, 0x45, 0x01, 0x16, 0x7d, 0x15, 0x78,
    0x17, 0x90, 0x73, 0xb4, 0x79, 0x14, 0x26, 0x91,
    0xd6, 0x59, 0x64, 0xe1, 0xf3, 0x8f, 0x10, 0x93
};

constexpr char spx_toc_xor_table_v1[9] = "DINOSAUR";
constexpr char spx_toc_xor_table_v2[9] = "8%7#F^fa";
constexpr char spx_toc_xor_table_v3[9] = "15$#%$^&";

#define SPX_NUM_ENTRIES_XOR_V1 0x44
#define SPX_NUM_ENTRIES_XOR_V2 0x38
#define SPX_NUM_ENTRIES_XOR_V3 0x31

#define SPX_XML_SIZE_XOR_V1 0x200
#define SPX_XML_SIZE_XOR_V2 0x1fe
#define SPX_XML_SIZE_XOR_V3 0x1ff

#define SPX_IMAGE_SIZE_XOR_V1 0x3fc
#define SPX_IMAGE_SIZE_XOR_V2 0x3fa
#define SPX_IMAGE_SIZE_XOR_V3 0x17d

/* ----------------------- */

#define AES_IV_SIZE 16

#define SPX_VERSIONED_CONST(v, v1, v2, v3) (v <= 1 ? v1 : v == 2 ? v2 : v3)
#define SPX_ALIGN_16(v) ((v & 0xf) == 0 ? 0 : (0x10 - (v & 0xf)))

/* ----------------------- */

class SPXReader {
public:
    explicit SPXReader(std::istream *stream);
    ~SPXReader();

    std::string* getImage() const;
    std::string* getManifest() const;
    std::string* getDrumSet() const;
    const std::map<std::string, std::string*>& getEntries() const;

private:
    BinaryReader *_stream;
    uint8_t _version;
    uint8_t _numEntries;
    uint32_t _manifestSize;
    uint32_t _imageSize;

    std::string *_image;
    std::string *_manifest;
    std::string* _drumSet;
    std::map<std::string, std::string*> _entries;
};

#endif //MSCORE_SPX_H
