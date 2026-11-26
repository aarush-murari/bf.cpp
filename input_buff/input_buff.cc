#include "input_buff.h"
#include <filesystem>
#include <fstream>
#include <ios>
#include <stdexcept>

InputBuff::InputBuff(const std::string &fname) {
    std::ifstream in(fname, std::ios::binary);
    if (!in) {
        throw std::runtime_error("Failed to open file: " + fname);
    }
    ss << in.rdbuf();
    if (ss.bad()) {
        throw std::runtime_error("Failed to read file: " + fname);
    }
    ss.clear();   // empty file leaves failbit set after the slurp
    const auto written = static_cast<std::uintmax_t>(static_cast<std::streamoff>(ss.tellp()));
    if (written != std::filesystem::file_size(fname)) {
        throw std::runtime_error("Failed to open file: " + fname);
    }
}

// Clears only eof/fail; keeps badbit so real I/O errors stay visible.
void InputBuff::clearEofFail() {
    ss.clear(ss.rdstate() & ~(std::ios::eofbit | std::ios::failbit));
}

bool InputBuff::getChar(char &c) {
    return static_cast<bool>(ss.get(c));
}

bool InputBuff::getString(std::string &s, size_t n) {
    std::string tmp;
    char c;
    while (tmp.size() < n) {
        if (!ss.get(c)) {
            ungetString(tmp.size());   // restore position; s untouched
            return false;
        }
        tmp.push_back(c);
    }
    s += tmp;
    return true;
}

bool InputBuff::ungetChar() {
    return ungetString(1);
}

bool InputBuff::ungetString(size_t n) {
    clearEofFail();
    const std::streamoff pos = ss.tellg();          // -1 if stream is bad
    if (pos < 0 || static_cast<size_t>(pos) < n) {
        return false;                               // nothing moved, state clean
    }
    ss.seekg(pos - static_cast<std::streamoff>(n));
    return !ss.fail();
}
 bool InputBuff::isEOF() {
     return ss.eof();
 }