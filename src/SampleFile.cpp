//
// Created by ash on 4/13/26.
//

#include "SampleFile.h"

#include <iostream>

SampleFile::SampleFile(std::istream* fp) {
    _blockData = nullptr;
    _blockDataLen = 0;
    _blockDataStart = 0;
    _type = nullptr;

    fp->seekg(0, std::ios::end);
    auto endpos = fp->tellg();
    fp->seekg(0, std::ios::beg);

    _f = fp;
    char buf[1024] = {};
    fp->read(buf, 4);
    const int descLen = *(int*)buf;
    fp->read(buf, descLen);
    buf[descLen] = 0;
    _type = strdup(buf);

    if (strcmp(_type, "StaffPad Sample File") == 0) {
        fp->read(buf, 4);
        int nblocks = *(int*)buf;
        for (int i = 0; i < nblocks; i++) {
            int nameLen = 0;
            fp->read((char*)&nameLen, 4);

            const auto name = (char*) malloc(nameLen + 1);
            fp->read(name, nameLen);
            name[nameLen] = 0;

            uint64_t startPos;
            uint64_t endPos;

            fp->read((char*)&startPos, 8);
            fp->read((char*)&endPos, 8);

            _entries.push_back(SampleEntry {
                .name = name,
                .startPos = startPos,
                .endPos = endPos
            });
        }


        const auto sp = fp->tellg();

        _blockDataStart = sp;
        _blockDataLen = endpos - sp;
        _blockData = (uint8_t*)malloc(_blockDataLen);
        fp->read((char*) _blockData, _blockDataLen);
    } else if (strcmp(_type, "StaffPad Scrambled Sample File") == 0) {
        mbedtls_aes_context ctx;
        mbedtls_aes_init(&ctx);
        mbedtls_aes_setkey_dec(&ctx, scramble_key, 256);

        fp->read(buf, 4);
        int nblocks = *(int*)buf;
        for (int i = 0; i < nblocks; i++) {
            fp->read(buf, 16);  // iv
            fp->read(buf + 16, 4);
            int blockLen = *(int*)(buf + 16);
            auto enc = (char*) malloc(blockLen);
            fp->read(enc, blockLen);

            auto dec = (uint8_t*) malloc(blockLen + 16);

            mbedtls_aes_crypt_cbc(&ctx, MBEDTLS_AES_DECRYPT, blockLen, (uint8_t*) buf, (uint8_t*) enc, dec);

            const int nameLen = *(int*)dec;
            const auto name = (char*) malloc(nameLen + 1);
            memcpy(name, dec + 4, nameLen);
            name[nameLen] = 0;

            const uint64_t startPos = *(uint64_t*)(dec + 4 + nameLen);
            const uint64_t endPos = *(uint64_t*)(dec + 12 + nameLen);

            _entries.push_back(SampleEntry {
                .name = name,
                .startPos = startPos,
                .endPos = endPos
            });

            free(enc);
            free(dec);
        }


        const auto sp = fp->tellg();

        _blockDataStart = sp;
        _blockDataLen = endpos - sp;
        _blockData = (uint8_t*)malloc(_blockDataLen);

        long offset = 0;
        while (!fp->eof()) {
            fp->read((char*) (_blockData + offset), 2048);
            const auto cnt = fp->gcount();
            unscramble(sp + offset, (uint16_t*) (_blockData + offset), cnt);
            offset += cnt;
            if (cnt < 2048) break;
        }
    } else {
        char ebuf[1024];
        snprintf(ebuf, 1024, "unknown file type %s", _type);
        throw std::runtime_error(ebuf);
    }
}

SampleFile::~SampleFile() {
    if (_blockData != nullptr) {
        free(_blockData);
    }

    free(_type);

    for (auto entry : _entries) {
        free(entry.name);
    }
}

char* SampleFile::type() const {
    return _type;
}

const std::vector<SampleEntry>& SampleFile::entries() {
    return _entries;
}

const uint8_t* SampleFile::getEntry(const SampleEntry& e) const {
    return _blockData + (e.startPos - _blockDataStart);
}
