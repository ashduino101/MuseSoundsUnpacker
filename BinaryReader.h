//
// Created by ash on 4/11/26.
//

#ifndef BINARY_H
#define BINARY_H



#include <cstdint>
#include <fstream>
#include <iostream>
#include <cstring>

enum class Endian {
    Little,
    Big
};


class BinaryReader {
public:
    virtual ~BinaryReader() = default;
    virtual void readInto(char *out, size_t length) = 0;
    virtual char* readDirect(size_t length);

    // FIXME: something causes 64-bit ints to drop their highest 8 (?) bits
    //  for some reason, and I don't think it's the byte swapping for once
    template<typename T>
    T read() {
        if (_direct) {
            char *d = readDirect(sizeof(T));
            return _bigEndian ? byteSwap(*(T*) d) : *(T*) d;
        }
        char d[sizeof(T)] = {};
        readInto(d, sizeof(T));
        return _bigEndian ? byteSwap(*(T*) d) : *(T*) d;
    }

    virtual std::string readCString();
    virtual int64_t readVarInt();
    virtual size_t tell() = 0;
    virtual void seek(uint64_t pos);
    virtual void seek(int64_t pos, std::ios_base::seekdir dir) = 0;

    virtual BinaryReader *clone() = 0;

    virtual void setEndian(Endian endian);
    virtual void align(int i);
    virtual void advance(int i);
    virtual bool isEOF() = 0;

protected:
    template<typename T>
    T byteSwap(T v);

    bool _bigEndian = false;
    bool _direct = false;
};

// ugly but whatever
template <typename T>
T BinaryReader::byteSwap(T v) {
    if (std::is_integral<T>::value) {
        if (sizeof(T) == 1) {
            return v;
        }
        if (sizeof(T) == 2) {
            const auto u = (uint16_t) v;
            return (T) ((u & 0xff) << 8 | (u & 0xff00) >> 8);
        }
        if (sizeof(T) == 4) {
            const auto u = (uint32_t) v;
            return (T) ((u & 0xff) << 24 | (u & 0xff00) << 8 | (u & 0xff0000) >> 8 | (u & 0xff000000) >> 24);
        }
        if (sizeof(T) == 8) {
            const auto u = (uint64_t) v;
            return (T) ((u & 0xffULL) << 56 | (u & 0xff00ULL) << 40 | (u & 0xff0000ULL) << 24 | (u & 0xff000000ULL) << 8 |
                (u & 0xff00000000ULL) >> 8 | (u & 0xff0000000000ULL) >> 24 | (u & 0xff000000000000ULL) >> 40 | (u & 0xff00000000000000ULL) >> 56);
        }
        throw std::length_error("unsupported integral type size for byte swap");
    }
    return v;
}


#endif //BINARY_H
