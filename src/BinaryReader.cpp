//
// Created by ash on 4/11/26.
//

#include "BinaryReader.h"


void BinaryReader::setEndian(const Endian endian) {
    _bigEndian = endian == Endian::Big;
}

void BinaryReader::align(const int i) {
    const uint64_t pos = tell();
    if (pos % i == 0) return;
    seek((pos / i + 1) * i);
}

void BinaryReader::seek(const uint64_t pos) {
    seek((int64_t) pos, std::ios_base::beg);
}

void BinaryReader::advance(const int i) {
    seek(i, std::ios_base::cur);
}

char* BinaryReader::readDirect(const size_t length) {
    throw std::runtime_error("this class does not support direct reading");
}

std::string BinaryReader::readCString() {
    std::string buf;
    char b = 0;
    if (_direct) {
        b = *readDirect(1);
        while (b != 0) {
            buf.push_back(b);
            b = *readDirect(1);
        }
        return buf;
    }
    readInto(&b, 1);
    while (b != 0) {
        buf.push_back(b);
        readInto(&b, 1);
    }
    return buf;
}

int64_t BinaryReader::readVarInt() {
    int64_t result = 0;  // limit to 64 bit
    int64_t bits_read = 0;
    while (true) {
        const int64_t value = read<uint8_t>();
        result |= (value & 0x7f) << bits_read;
        bits_read += 7;
        if ((value & 0x80) != 0x80) {
            break;
        }
    }
    return result;
}
