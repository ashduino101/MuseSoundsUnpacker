//
// Created by ash on 4/11/26.
//
#include "SPXReader.h"

#include <mbedtls/aes.h>

#include "FileReader.h"


SPXReader::SPXReader(std::istream* stream) {
    _stream = new FileReader(stream, Endian::Little);

    const auto v = _stream->read<uint8_t>();
    _version = v & 0xf;

    _stream->advance(2);  // unused (?)

    _numEntries = _stream->read<uint8_t>();
    _numEntries ^= SPX_VERSIONED_CONST(_version, SPX_NUM_ENTRIES_XOR_V1, SPX_NUM_ENTRIES_XOR_V2, SPX_NUM_ENTRIES_XOR_V3);

    _manifestSize = _stream->read<uint32_t>();
    _manifestSize ^= SPX_VERSIONED_CONST(_version, SPX_XML_SIZE_XOR_V1, SPX_XML_SIZE_XOR_V2, SPX_XML_SIZE_XOR_V3);

    _imageSize = _stream->read<uint32_t>();
    _imageSize ^= SPX_VERSIONED_CONST(_version, SPX_IMAGE_SIZE_XOR_V1, SPX_IMAGE_SIZE_XOR_V2, SPX_IMAGE_SIZE_XOR_V3);

    uint32_t relPos = 9;
    uint32_t drumSize = 0;
    if (_version >= 1) {
        relPos = 13;
        drumSize = _stream->read<uint32_t>();
        drumSize ^= SPX_VERSIONED_CONST(_version, SPX_XML_SIZE_XOR_V1, SPX_XML_SIZE_XOR_V2, SPX_XML_SIZE_XOR_V3);
    }

    uint32_t headerSize = _numEntries * 5 + 2;
    if (_version >= 1) {
        headerSize += 4;
    }

    uint32_t manifestAlign = SPX_ALIGN_16(_manifestSize);
    uint32_t imageAlign = SPX_ALIGN_16(_imageSize);

    uint32_t imageOffset = headerSize + AES_IV_SIZE + _manifestSize + manifestAlign;
    uint32_t zonesOffset = imageOffset + AES_IV_SIZE + _imageSize + imageAlign;

    uint32_t drumOffset = 0;
    uint32_t drumAlign = 0;
    if (_version >= 1) {
        drumAlign = SPX_ALIGN_16(drumSize);
        drumOffset = zonesOffset;
        zonesOffset += AES_IV_SIZE + drumSize + drumAlign;
    }

    const char* xorVals = SPX_VERSIONED_CONST(_version, spx_toc_xor_table_v1, spx_toc_xor_table_v2,
                                              spx_toc_xor_table_v3);

    uint32_t curOffset = zonesOffset;

    for (int i = 0; i < _numEntries - 2; i++) {
        auto nameSize = _stream->read<uint8_t>();
        nameSize ^= xorVals[relPos & 7];

        uint8_t namePad = SPX_ALIGN_16(nameSize);

        auto entrySize = _stream->read<uint32_t>();
        entrySize ^=
            (uint32_t) xorVals[relPos + 4 & 7] |
            (uint32_t) xorVals[relPos + 3 & 7] << 1U |
            (uint32_t) xorVals[relPos + 2 & 7] << 2U |
            (uint32_t) xorVals[relPos + 1 & 7] << 3U;

        uint32_t entryPad = SPX_ALIGN_16(entrySize);

        uint32_t pos = _stream->tell();
        _stream->seek(curOffset);

        char ivBuf[16];
        _stream->readInto(ivBuf, 16);

        auto nameBuf = (char*) malloc(nameSize + namePad);
        _stream->readInto(nameBuf, nameSize + namePad);


        void *entryBuf = malloc(entrySize + entryPad);
        _stream->readInto((char*) entryBuf, entrySize + entryPad);

        const auto nameDec = new std::string(nameSize + namePad, 0);
        auto entryDec = new std::string(entrySize + entryPad, 0);

        mbedtls_aes_context ctx;
        mbedtls_aes_init(&ctx);
        mbedtls_aes_setkey_dec(
            &ctx,
            SPX_VERSIONED_CONST(_version, spx_aes_key_v1, spx_aes_key_v2, spx_aes_key_v3),
            256
        );

        char ivCopy[16];
        memcpy(ivCopy, ivBuf, 16);
        mbedtls_aes_crypt_cbc(&ctx, MBEDTLS_AES_DECRYPT, nameSize + namePad, (uint8_t*) ivBuf, (uint8_t*) nameBuf, (uint8_t*) nameDec->data());
        mbedtls_aes_crypt_cbc(&ctx, MBEDTLS_AES_DECRYPT, entrySize + entryPad, (uint8_t*) ivCopy, (uint8_t*) entryBuf, (uint8_t*) entryDec->data());

        nameDec->resize(nameSize);
        entryDec->resize(entrySize);

        free(nameBuf);
        free(entryBuf);

        _entries.insert(std::make_pair(*nameDec, entryDec));

        delete nameDec;

        _stream->seek(pos);

        curOffset += nameSize + entrySize + namePad + entryPad + 16;

        relPos += 5;
    }

    char ivBuf[16];
    void *buf;

    if (_manifestSize != 0) {
        _stream->seek(headerSize);

        mbedtls_aes_context ctx;
        mbedtls_aes_init(&ctx);
        mbedtls_aes_setkey_dec(
            &ctx,
            SPX_VERSIONED_CONST(_version, spx_aes_key_v1, spx_aes_key_v2, spx_aes_key_v3),
            256
        );

        _stream->readInto(ivBuf, 16);

        buf = malloc(_manifestSize + manifestAlign);
        _stream->readInto((char*) buf, _manifestSize + manifestAlign);

        _manifest = new std::string(_manifestSize + manifestAlign, 0);

        mbedtls_aes_crypt_cbc(&ctx, MBEDTLS_AES_DECRYPT, _manifestSize + manifestAlign, (uint8_t*) ivBuf, (uint8_t*) buf, (uint8_t*) _manifest->data());

        _manifest->resize(_manifestSize);

        free(buf);
    } else {
        _manifest = nullptr;
    }

    if (_imageSize != 0) {
        _stream->seek(imageOffset);

        mbedtls_aes_context ctx;
        mbedtls_aes_init(&ctx);
        mbedtls_aes_setkey_dec(
            &ctx,
            SPX_VERSIONED_CONST(_version, spx_aes_key_v1, spx_aes_key_v2, spx_aes_key_v3),
            256
        );

        _stream->readInto(ivBuf, 16);


        buf = malloc(_imageSize + imageAlign);
        _stream->readInto((char*) buf, _imageSize + imageAlign);

        _image = new std::string(_imageSize + imageAlign, 0);

        mbedtls_aes_crypt_cbc(&ctx, MBEDTLS_AES_DECRYPT, _imageSize + imageAlign, (uint8_t*) ivBuf, (uint8_t*) buf, (uint8_t*) _image->data());

        _image->resize(_imageSize);

        free(buf);
    } else {
        _image = nullptr;
    }

    if (drumSize != 0) {
        _stream->seek(drumOffset);

        mbedtls_aes_context ctx;
        mbedtls_aes_init(&ctx);
        mbedtls_aes_setkey_dec(
            &ctx,
            SPX_VERSIONED_CONST(_version, spx_aes_key_v1, spx_aes_key_v2, spx_aes_key_v3),
            256
        );

        _stream->readInto(ivBuf, 16);


        buf = malloc(drumSize + drumAlign);
        _stream->readInto((char*) buf, drumSize + drumAlign);

        _drumSet = new std::string(drumSize + drumAlign, 0);

        mbedtls_aes_crypt_cbc(&ctx, MBEDTLS_AES_DECRYPT, drumSize + drumAlign, (uint8_t*) ivBuf, (uint8_t*) buf, (uint8_t*) _drumSet->data());

        _drumSet->resize(drumSize);

        free(buf);
    } else {
        _drumSet = nullptr;
    }
}

SPXReader::~SPXReader() {
    delete _image;
    delete _manifest;

    for (const auto & entry : _entries) {
        delete entry.second;
    }

    delete _stream;
}

std::string* SPXReader::getImage() const {
    return _image;
}

std::string* SPXReader::getManifest() const {
    return _manifest;
}

std::string* SPXReader::getDrumSet() const {
    return _drumSet;
}

const std::map<std::string, std::string*>& SPXReader::getEntries() const {
    return _entries;
}
