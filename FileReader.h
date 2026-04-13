//
// Created by ash on 4/11/26.
//

#ifndef FILEREADER_H
#define FILEREADER_H


#include "BinaryReader.h"
#include <memory>
#include <mutex>

class FileReader final : public BinaryReader {
public:
    FileReader(std::istream *stream, Endian endian);

    void readInto(char *out, size_t length) override;
    size_t tell() override;
    void seek(int64_t pos, std::ios_base::seekdir dir) override;
    BinaryReader* clone() override;
    bool isEOF() override;

private:
    std::istream *_fp;
    std::shared_ptr<std::mutex> _mutex;
    std::shared_ptr<FileReader*> _sharedThis;
};


class FileReaderView final : public BinaryReader {
public:
    explicit FileReaderView(std::shared_ptr<std::mutex> mutex, std::shared_ptr<FileReader*> shared);

    void readInto(char* out, size_t length) override;
    size_t tell() override;
    void seek(int64_t pos, std::ios_base::seekdir dir) override;
    BinaryReader* clone() override;
    bool isEOF() override;

private:
    std::shared_ptr<std::mutex> _mutex;
    std::shared_ptr<FileReader*> _inner;
    size_t _pos;
};



#endif //FILEREADER_H
