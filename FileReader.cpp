//
// Created by ash on 3/3/26.
//

#include "FileReader.h"


FileReader::FileReader(std::istream* stream, const Endian endian) {
    _fp = stream;
    _bigEndian = endian == Endian::Big;
    _direct = false;
    _mutex = std::make_shared<std::mutex>();
    _sharedThis = std::make_shared<FileReader*>(this);
}

void FileReader::readInto(char* out, const size_t length) {
    _fp->read(out, (std::streamsize) length);
}

size_t FileReader::tell() {
    return _fp->tellg();
}

void FileReader::seek(const int64_t pos, const std::ios_base::seekdir dir) {
    _fp->seekg(pos, dir);
}

BinaryReader* FileReader::clone() {
    return new FileReaderView(_mutex, _sharedThis);
}

bool FileReader::isEOF() {
    return _fp->eof();
}

FileReaderView::FileReaderView(std::shared_ptr<std::mutex> mutex, std::shared_ptr<FileReader*> shared) {
    _mutex = std::move(mutex);
    _inner = std::move(shared);
    _pos = (*_inner)->tell();
}

void FileReaderView::readInto(char* out, const size_t length) {
    std::lock_guard<std::mutex> guard(*_mutex);
    const size_t p = (*_inner)->tell();
    (*_inner)->seek(_pos, std::ios_base::beg);
    (*_inner)->readInto(out, length);
    (*_inner)->seek(p, std::ios_base::beg);
    _pos += length;
}

size_t FileReaderView::tell() {
    return _pos;
}

void FileReaderView::seek(const int64_t pos, const std::ios_base::seekdir dir) {
    switch (dir) {
    case std::ios_base::beg:
        _pos = pos;
        break;
    case std::ios_base::cur:
        _pos += pos;
        break;
    case std::ios_base::end:
        const size_t p = (*_inner)->tell();
        (*_inner)->seek(pos, dir);
        _pos = (*_inner)->tell();
        (*_inner)->seek(p, std::ios_base::beg);
        break;
    }

}

BinaryReader* FileReaderView::clone() {
    return (*_inner)->clone();
}

bool FileReaderView::isEOF() {
    const size_t p = (*_inner)->tell();
    (*_inner)->seek(_pos, std::ios_base::beg);
    const bool res = (*_inner)->isEOF();
    (*_inner)->seek(p, std::ios_base::beg);
    return res;
}
